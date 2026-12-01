/* SPDX-License-Identifier: MPL-2.0
 * Mariotronics 1.21, EXT. SIGNAL: sound from the USB port into the instrument (the looper, the effects).
 *
 *   PHONE / PC   the FM-1 stays a USB device and also offers an audio OUTPUT (UAC1, 44.1 kHz 16-bit stereo,
 *                EP4 OUT isochronous adaptive): a phone or a computer plays into it. The descriptors change, so
 *                choosing it detaches the FM-1 for a moment and it comes back as "MIDI + audio in/out".
 *                After Felucca-BSP usb.c (FELUCCA_UAC_OUT, plain variant), MPL-2.0.
 *   USB MIC      the port becomes a USB HOST and records a class compliant UAC1 microphone or recorder
 *                (Zoom H2n), directly or behind one hub tier; the FM-1 does not power the bus (a powered hub).
 *                After Felucca-BSP usb_host.c (Adrien Tibi, Kerem Kilic, Leo Kuroshita) with the MARIO MIC LAB
 *                0.3.0 patch and app files (miclab/), MPL-2.0. USB MIDI and the editor are away meanwhile.
 *
 * Both write one mono 16-bit ring (EXT_N frames, stereo summed); the render reads it at the I2S rate
 * (44,117.6 Hz) by linear interpolation, the rate steered by the fill at each render's start. The modes are
 * exclusive, so the ring also holds a configuration descriptor while a host enumerates, and one DMA buffer
 * serves EP4 OUT (device) and host EP3 IN.
 *
 * Included by usb.c after the SIE helpers. See NOTICE and LICENSING.md. */
#include "fm1_usb_host.h"
#include "miclab/mic.h"

/* ---------------------------------------------------------------- the ring --- */
#define EXT_N 1024u                                     /* frames, a power of two (2 KB) */
#define EXT_TGT 384u                                    /* fill at a render's start: a render (256) and packets */
static int16_t ext_ring[EXT_N] __attribute__((aligned(4)));
static uint32_t ext_dma[(MIC_FS_PACKET + 68u) / 4u] __attribute__((aligned(4)));
static volatile uint32_t ext_w, ext_r;
static struct {
    volatile uint8_t live;                              /* a stream is open: the render may prime and read */
    uint8_t primed;
    volatile uint32_t hz;                               /* the source's rate, 44100 or 48000 */
    uint32_t phase;
    uint32_t underruns, overruns, frames, starts;
} ext;

static void ext_stop(void)
{
    ext.live = 0;
    RING_PUBLISH();
}
static void ext_start(uint32_t hz)                      /* before the writer runs (SET_INTERFACE, host arm) */
{
    ext_stop();
    ext_w = ext_r = 0;
    ext.primed = 0;
    ext.phase = 0;
    ext.hz = hz;
    ext.starts++;
    RING_PUBLISH();
    ext.live = 1;
}

/* audio ISR: n mono Q15 frames into out; 1 = they are the source's, 0 = silence (none, priming, ran dry) */
static int ext_render(int16_t *out, uint32_t n)
{
    uint32_t i = 0, w = ext_w, r = ext_r, fill = w - r, step, phase;
    int32_t trim;
    if (!ext.live) {
        ext.primed = 0;
    } else {
        if (!ext.primed && fill >= EXT_TGT) {
            r = w - EXT_TGT;                            /* start at the target: the excess is old */
            fill = EXT_TGT;
            ext.phase = 0;
            ext.primed = 1;
        }
        if (ext.primed) {
            trim = (int32_t)fill - (int32_t)EXT_TGT;    /* a slow servo for the two clocks (as MARIO MIC LAB) */
            trim = trim > 196 ? 196 : trim < -196 ? -196 : trim;
            step = (uint32_t)((ext.hz == 48000u ? 71303 : 65510) + trim);   /* 65536 x rate / 44117.6 */
            phase = ext.phase;
            RING_PUBLISH();
            for (; i < n && w - r >= 2u; i++) {
                int32_t a = ext_ring[r & (EXT_N - 1u)], b = ext_ring[(r + 1u) & (EXT_N - 1u)];
                out[i] = (int16_t)(a + (((b - a) * (int32_t)(phase >> 2)) >> 14));
                phase += step;
                r += phase >> 16;
                phase &= 0xFFFFu;
            }
            ext.phase = phase;
            if (i < n) {
                ext.underruns++;                        /* ran dry: prime again */
                ext.primed = 0;
            }
            RING_PUBLISH();
            ext_r = r;
        }
    }
    for (uint32_t k = i; k < n; k++)
        out[k] = 0;
    return i == n;
}

/* host EP3: one UAC1 Type I packet into the ring (stereo summed). Frames in the packet, 0 = malformed */
static uint32_t ext_ingest(const MicFormat *f, const uint8_t *p, uint32_t bytes)
{
    unsigned slot = f->slot, stride = slot * f->channels;
    uint32_t count, w, room, take, i;
    if (!ext.live || !stride || !bytes || bytes > f->mps || bytes % stride)
        return 0;
    count = bytes / stride;
    w = ext_w;
    room = EXT_N - (w - ext_r);
    take = count < room ? count : room;
    for (i = 0; i < take; i++, p += stride) {            /* left justified: the top 16 bits end the slot */
        int32_t v = (int16_t)(p[slot - 2u] | p[slot - 1u] << 8);
        if (f->channels == 2u)
            v = (v + (int16_t)(p[2u * slot - 2u] | p[2u * slot - 1u] << 8)) >> 1;
        ext_ring[(w + i) & (EXT_N - 1u)] = (int16_t)v;
    }
    ext.overruns += count - take;
    ext.frames += take;
    RING_PUBLISH();
    ext_w = w + take;
    return count;
}

/* --------------------------------------------- PHONE / PC: the audio output --- */
#define UAC_ASO_IF 3u
#define UO_MAXF 45u                                     /* 44.1 kHz: 44 or 45 frames a packet */
#define UO_MAXP (UO_MAXF * 4u)
#define ep4rx ext_dma
static struct {
    volatile uint8_t alt;                               /* the output's setting: 1 = the phone / computer plays */
    uint32_t pkts, starts;
} uo;

static void uo_ep4_reset(void)                          /* EP4 OUT: isochronous, nothing pending */
{
    sie_wr(S_INDEX, 4);
    sie_wr(S_RXCSR1, 0x90);                             /* ClrDataTog + FlushFIFO */
    sie_wr(S_RXCSR2, 0x40);                             /* ISO */
}
static void uo_stream(uint32_t alt)                     /* SET_INTERFACE, configuration, bus reset */
{
    uo.alt = (uint8_t)alt;
    if (alt) {
        uo.starts++;
        ext_start(44100u);
    } else if (usb_out_on) {
        ext_stop();
    }
}
static void uo_config(void)                             /* SET_CONFIGURATION 1 */
{
    fm1_usb_ep4_rxbuf(ep4rx);
    sie_wr(S_INDEX, 4);
    sie_wr(S_RXMAXP, 0xFF);
    uo_ep4_reset();
    uo_stream(0);
}
/* TIMER5 (nested in the render too): an EP4 OUT packet into the ring */
static void uo_service(void)
{
    uint32_t csr, n, i, w;
    sie_wr(S_INDEX, 4);
    csr = sie_rd(S_RXCSR1) | (sie_rd(S_RXCSR2) << 8);
    if (!(csr & 1u))
        return;
    n = (sie_rd(S_RXCOUNT1) | (sie_rd(S_RXCOUNT2) << 8)) / 4u;
    if (n > UO_MAXF)
        n = UO_MAXF;
    fm1_usb_rx_sync();
    w = ext_w;
    if (EXT_N - (w - ext_r) < n) {
        ext.overruns++;                                 /* nobody plays it: drop */
    } else {
        for (i = 0; i < n; i++) {
            uint32_t f = ep4rx[i];
            ext_ring[(w + i) & (EXT_N - 1u)] = (int16_t)(((int32_t)(int16_t)f + (int32_t)(int16_t)(f >> 16)) >> 1);
        }
        ext.frames += n;
        RING_PUBLISH();
        ext_w = w + n;
    }
    uo.pkts++;
    csr = (csr & ~0x164u) | 0x10u;
    sie_wr(S_RXCSR1, csr & 0xFFu);
    sie_wr(S_RXCSR2, csr >> 8);
}

/* ------------------------------------------------- USB MIC: the host side --- */
enum { S_DEVCTL = 15, S_TXTYPE = 24, S_TXINTERVAL = 25, S_RXTYPE = 26, S_RXINTERVAL = 27 };
#define UH_FIRST_ADDR 1u
#define UH_ROOT_TRIES 5u                                /* resets of a device that does not answer at all */
#define uh_cfg ((uint8_t *)ext_ring)                    /* MIC_CFG_LIMIT bytes, while nothing streams */
static struct {
    uint8_t want;                                       /* requested mode (main loop) */
    uint8_t on;                                         /* the port is a host */
    volatile uint8_t run;                               /* TIMER5 owns the active endpoint */
    volatile uint8_t fault;                             /* TIMER5 -> main loop: reset the bus and look again */
    uint8_t seen, tried, line_idle;
    uint8_t hub_addr, hub_mps, hub_ports, hub_poll_port;
    uint32_t t_ms, retry_ms;
} uh;
#define UH_NAME_MAX 31u
static char uh_name[UH_NAME_MAX + 1u];

static void uh_wait(uint32_t ms)                        /* main loop only */
{
    uint32_t t = fm1_ms;
    while (fm1_ms - t < ms)
        fm1_wdt_feed();
}

/* CSR0 (host) until want_set bits are all set and want_clr are all clear: >= 0 the CSR0, < 0 a stall / error / timeout */
static int uh_csr0(uint32_t want_set, uint32_t want_clr)
{
    uint32_t t = fm1_ms, v;
    for (;;) {
        v = sie_rd(S_CSR0);
        if (v & 0x04u) {                                /* RxStall */
            sie_wr(S_CSR0, 0);
            return -2;
        }
        if (v & 0x10u) {                                /* Error: no answer */
            sie_wr(S_CSR0, 0);
            return -1;
        }
        if ((v & want_set) == want_set && !(v & want_clr))
            return (int)v;
        if (fm1_ms - t > 500u)
            return -3;
        fm1_wdt_feed();
    }
}

/* One control transfer to addr: SETUP, the data stage if any, the status stage. Bytes moved, or < 0 */
static int uh_ctl(uint8_t addr, uint8_t rt, uint8_t rq, uint16_t val, uint16_t idx, uint16_t len, uint8_t *out,
                  uint8_t mps)
{
    uint32_t got = 0, n, i;
    int r;
    sie_wr(S_FADDR, addr);
    sie_wr(S_INDEX, 0);
    ep0buf[0] = rt;
    ep0buf[1] = rq;
    ep0buf[2] = (uint8_t)val;
    ep0buf[3] = (uint8_t)(val >> 8);
    ep0buf[4] = (uint8_t)idx;
    ep0buf[5] = (uint8_t)(idx >> 8);
    ep0buf[6] = (uint8_t)len;
    ep0buf[7] = (uint8_t)(len >> 8);
    fm1_usb_ep0_send(ep0buf, 8);
    sie_wr(S_CSR0, 0x0Au);                              /* SetupPkt | TxPktRdy */
    r = uh_csr0(0, 0x02u);
    if (r < 0)
        return r;
    if (len && (rt & 0x80u)) {
        while (got < len) {
            sie_wr(S_CSR0, 0x20u);                      /* ReqPkt */
            r = uh_csr0(0x01u, 0);
            if (r < 0)
                return r;
            n = sie_rd(S_COUNT0);
            if (n > 64u)
                n = 64u;
            fm1_usb_rx_sync();
            for (i = 0; i < n && got + i < len; i++)
                out[got + i] = ep0buf[i];
            sie_wr(S_CSR0, 0);                          /* RxPktRdy done */
            got += n;
            if (n < mps)
                break;
        }
        if (got > len)
            got = len;
        sie_wr(S_CSR0, 0x42u);                          /* status: StatusPkt | TxPktRdy (zero-length OUT) */
        r = uh_csr0(0, 0x02u);
    } else {
        while (got < len) {                             /* UAC1 SET_CUR: an OUT data stage (MARIO MIC LAB) */
            n = len - got < mps ? len - got : mps;
            for (i = 0; i < n; ++i)
                ep0buf[i] = out[got + i];
            fm1_usb_ep0_send(ep0buf, n);
            sie_wr(S_CSR0, 0x02u);
            r = uh_csr0(0, 0x02u);
            if (r < 0)
                return r;
            got += n;
        }
        sie_wr(S_CSR0, 0x60u);                          /* status: StatusPkt | ReqPkt (zero-length IN) */
        r = uh_csr0(0x01u, 0);
        if (r >= 0)
            sie_wr(S_CSR0, 0);
    }
    return r < 0 ? r : (int)got;
}

static void uh_name_read(uint8_t addr, uint8_t mps)     /* the product string, ASCII (main loop) */
{
    uint8_t b[2u + 2u * UH_NAME_MAX], dd[18];
    uint16_t lang = 0x0409u;
    uint32_t i, n = 0;
    int r;
    uh_name[0] = 0;
    if (uh_ctl(addr, 0x80, 6, 0x0100, 0, 18, dd, mps) < 16 || !dd[15])
        return;
    if (uh_ctl(addr, 0x80, 6, 0x0300, 0, 4, b, mps) >= 4 && b[1] == 3u)
        lang = (uint16_t)(b[2] | b[3] << 8);
    r = uh_ctl(addr, 0x80, 6, (uint16_t)(0x0300u | dd[15]), lang, (uint16_t)sizeof b, b, mps);
    if (r < 2 || b[1] != 3u)
        return;
    if ((uint32_t)r > b[0])
        r = b[0];
    for (i = 2; i + 1u < (uint32_t)r && n < UH_NAME_MAX; i += 2) {
        uint32_t c = (uint32_t)(b[i] | b[i + 1u] << 8);
        if (c >= 0x20u)
            uh_name[n++] = c < 0x7Fu ? (char)c : '?';
    }
    while (n && uh_name[n - 1u] == ' ')
        n--;
    uh_name[n] = 0;
}

#include "miclab/mic_profile.c"
#include "miclab/mic_host.h"                            /* uh_connect, uh_poll, mic_hub_* */

static void uh_session_end(void)
{
    uh.run = 0;
    ext_stop();
    RING_PUBLISH();
}

static void uh_host_up(void)                            /* the port as a host with nothing attached yet */
{
    usb.timeouts = 0;
    fm1_usb_reset();
    uh_wait(25);
    fm1_usb_host_attach(ep0buf);
    uh_wait(25);
    sie_wr(S_INTRUSBE, 0);
    sie_wr(S_INTRTX1E, 0);
    sie_wr(S_INTRTX2E, 0);
    sie_wr(S_INTRRX1E, 0);
    sie_wr(S_INTRRX2E, 0);
    fm1_usb_ep_enable(0x1Fu);
    sie_wr(S_FADDR, 0);
    sie_wr(S_DEVCTL, 0x03u);                            /* session + host request */
    uh.seen = 0;
    uh.line_idle = 0;
    uh.hub_addr = 0;
}

static void usb_start(void);
static uint8_t ext_down;                                /* detached, to come back with other descriptors */
static uint32_t ext_down_ms;

static void usb_host_task(uint32_t now)                 /* main loop: finds and keeps a microphone */
{
    if (uh.want != uh.on) {
        usb.up = 0;                                     /* TIMER5 leaves the SIE to this context */
        RING_PUBLISH();
        usb.config = 0;
        usb.suspended = 0;
        uh_session_end();
        uh.fault = 0;
        uh.tried = 0;
        if (uh.want) {
            mic_info = (MicInfo){0};
            mic_hub = (MicHubInfo){0};
            mic_root = (MicRootTrace){0};
            uac_stream(0);
            uo.alt = 0;
            so_r = so_w;
            sx_collect = sx_busy = 0;
            mo_r = mo_w;
            usb.sx_on = 0;
            fm1_usb_off();
            uh.on = 1;
            RING_PUBLISH();
            uh_host_up();
            uh.retry_ms = now;
        } else {
            uh.on = 0;
            RING_PUBLISH();
            fm1_usb_off();
            ext_down = 1;                               /* ext_task makes the port a device again */
            ext_down_ms = now;
        }
        return;
    }
    if (!uh.on)
        return;
    if (uh.fault) {                                     /* stall, or the device stopped answering (TIMER5 cleared run) */
        uh_session_end();
        uh.fault = 0;
        if (uh.hub_addr && mic_info.stage != MIC_LOST && fm1_usb_line()) {
            mic_hub_resume();
            return;
        }
        uh_host_up();
        uh.retry_ms = now + 500u;
        return;
    }
    if (uh.run)
        return;
    if ((int32_t)(now - uh.t_ms) < 20 || (int32_t)(now - uh.retry_ms) < 0)
        return;
    uh.t_ms = now;
    {
        uint32_t levels = fm1_usb_line() & 3u;
        if (!uh.tried)
            mic_root.levels |= (uint8_t)(1u << levels);
        if (!levels || levels == 3u) {
            uh.seen = 0;
            if (uh.line_idle < 5u)
                uh.line_idle++;
            if (uh.line_idle >= 5u) {                   /* debounce a root disconnect while idle too */
                uh.tried = 0;
                uh.hub_addr = 0;
                if (mic_hub.present) {
                    mic_hub = (MicHubInfo){0};
                    mic_info = (MicInfo){.stage = MIC_LOST};
                }
            }
            return;
        }
    }
    uh.line_idle = 0;
    if (uh.tried) {
        mic_hub_poll(now);
        return;                                         /* direct failures wait for root unplug / replug */
    }
    if (uh.seen < 5u) {                                 /* 100 ms of a steady line before the bus reset */
        uh.seen++;
        return;
    }
    uh.seen = 0;
    uh_connect();
}

/* ------------------------------------------------ the app's side (main loop) --- */
enum { EXT_OFF, EXT_PHONE, EXT_MIC };
static volatile uint8_t ext_want;

static void ext_mode(uint32_t mode) { ext_want = (uint8_t)mode; }

static void ext_task(uint32_t now)
{
    uint8_t out = ext_want == EXT_PHONE;
    if (usb.detached)
        return;
    uh.want = ext_want == EXT_MIC && !ext_down;
    if (uh.want || uh.on) {
        usb_host_task(now);
        return;
    }
    if (!ext_down && usb_out_on != out) {               /* other descriptors: the host must see a new device */
        usb.up = 0;
        RING_PUBLISH();
        usb.config = 0;
        uac_stream(0);
        uo.alt = 0;
        ext_stop();
        fm1_usb_off();
        ext_down = 1;
        ext_down_ms = now;
    }
    if (ext_down && now - ext_down_ms >= 400u) {
        ext_down = 0;
        usb_out_on = out;
        usb_start();
    }
}

static const char *const ext_stage_name[] = {
    "WAITING", "BUS RESET", "DEVICE DESC", "SET ADDRESS", "CONFIG DESC", "SELECT PCM",
    "SET CONFIG", "SET ALT", "SET RATE", "WAIT AUDIO", "STREAMING", "UNPLUGGED", "NO AUDIO DATA",
    "LOW SPEED", "BAD DESCRIPTOR", "CONFIG TOO LONG", "NO AUDIO INPUT", "UAC2 ONLY", "NO PCM FORMAT",
    "USB ERROR", "CLOCK ERROR", "RX ERROR", "HUB: PLUG MIC", "HUB DESCRIPTOR",
    "HUB PORT POWER", "HUB PORT STATUS", "HUB PORT RESET", "HUB DISABLE",
    "PORT RESET FAIL", "PORT SPEED", "HUB IN HUB", "OVERCURRENT"
};

/* the page's two status lines: what the port does, and the device / the stream */
static void ext_status(const char **what, const char **detail, uint32_t *hz, int *live)
{
    *hz = ext.hz;
    *live = ext.live && ext.primed;
    *detail = "";
    if (ext_want == EXT_MIC) {
        if (!uh.on) {
            *what = "HOST STARTING";
            return;
        }
        *what = ext_stage_name[(unsigned)mic_info.stage < sizeof ext_stage_name / sizeof *ext_stage_name ? mic_info.stage : 0];
        if (mic_info.stage == MIC_WAIT && !uh.hub_addr)
            *what = "PLUG HUB + MIC";
        *detail = mic_info.product[0] ? mic_info.product : mic_hub.present ? mic_hub.product : "";
        return;
    }
    if (ext_want == EXT_PHONE) {
        *what = ext_down || !usb_out_on ? "RECONNECTING" : !usb.up || !usb.config || usb.suspended ? "PLUG PHONE / PC"
                : uo.alt ? (*live ? "PLAYING" : "BUFFERING") : "READY: PLAY AUDIO";
        *detail = usb.config ? "FM-1 audio output" : "";
        return;
    }
    *what = ext_down ? "RECONNECTING" : "OFF";
}
