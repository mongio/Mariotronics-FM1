/* SPDX-License-Identifier: MPL-2.0
 * From MARIO MIC LAB for M-VAVE FM-1 0.3.0 (tests/usb_model.c): direct and hub-attached full-speed UAC1
 * peripherals and an AC79 SIE model. Mariotronics 1.21: it drives firmware/src/usb_ext.h (EXT. SIGNAL), the
 * mono ring and the render at the I2S rate, and adds the PHONE / PC output (EP4 OUT) and the mode changes.
 *   cc -std=gnu11 -O1 -Wall -fsanitize=address,undefined -Itests/usbstub -Ifirmware/src tests/usb-ext-model.c -o /tmp/ue && /tmp/ue */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "miclab/mic.h"

#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
/* Register numbers from the partition shared by device and host in BSP/chip/usb.c. */
enum { S_FADDR=0, S_POWER=1, S_INTRTX1E=7, S_INTRTX2E=8, S_INTRRX1E=9, S_INTRRX2E=10,
       S_INTRUSBE=11, S_INDEX=14, S_CSR0=17, S_RXMAXP=19, S_RXCSR1=20, S_RXCSR2=21,
       S_COUNT0=22, S_RXCOUNT1=22, S_RXCOUNT2=23 };
static struct { unsigned up, detached, config, suspended, sx_on, timeouts; } usb;
static uint32_t fm1_ms, mo_r, mo_w, so_r, so_w, sx_collect, sx_busy, usb_starts;
static uint8_t usb_out_on;
static void uac_stream(uint32_t alt) { (void)alt; }
static void usb_start(void) { ++usb_starts; usb.up = 1; }
static void fm1_usb_ep4_rxbuf(void *p) { (void)p; }
static uint8_t ep0buf[68], regs[5][32], bank, address_on_bus, address_in_device, *dma;
static uint8_t setup[8], payload[512], cfg[512], product_class, endpoint0_mps;
static uint32_t cfg_size, pending_bytes, cursor, ep0_count, resets, set_rate_count, wire_hz;
static uint8_t line, low_speed, no_reply, reject_alt, reject_set_rate, reject_get_rate, malformed_cfg;
static uint8_t active_config, active_alt, no_profile, hub;
static uint32_t setups, iso_requests;

/* A hub and its children have independent USB addresses. Power and reset changes
 * obey timers. Port status is sticky until the matching class request ACKs it. */
enum PortKind { EMPTY, AUDIO, OTHER, NESTED };
typedef struct {
    enum PortKind kind;
    uint16_t status, change;
    uint8_t address;
    uint32_t reset_end, resets, disables;
} ModelPort;
static ModelPort ports[32];
static uint8_t hub_count, hub_config, hub_power_mode, hub_bad_desc, hub_reset_stuck;
static uint8_t hub_fail_status, fail_zero_port, control_port, control_mps, stall_power_port;
static uint32_t port_status_reads, hub_resets, power_commands, first_power, min_power_delay, online_ep0;
static const uint8_t hub_cfg[] = {9,2,25,0,1,7,0,0xe0,1,9,4,0,0,1,9,0,0,0,7,5,0x81,3,2,0,12};
static const uint8_t other_cfg[] = {9,2,18,0,1,1,0,0x80,1,9,4,0,0,0,0xff,0,0,0};
static void port_plug(unsigned p, enum PortKind kind, unsigned extra)
{
    ModelPort *v = &ports[p];
    v->kind = kind; v->address = 0; v->reset_end = 0;
    v->status = (v->status & 0x100) | (kind == EMPTY ? 0 : 1) | (uint16_t)extra;
    v->change |= 1;
}


/* Synthetic USB configuration. Endpoint/rate/channel facts reproduce the published
 * H5 stereo-family capture profile, not a descriptor dump from the user's H2n. */
static const uint8_t profile[] = {
    9,2,0,0,3,1,0,0x80,250,
    9,4,0,0,0,1,1,0,0,
    9,4,1,1,1,1,2,0,0, 7,0x24,1,4,0,1,0, 14,0x24,2,1,2,2,16,2,0x44,0xac,0,0x80,0xbb,0,
    9,5,1,13,0,1,1,0,0, 7,0x25,1,1,0,0,0,
    9,4,2,0,0,1,2,0,0,
    9,4,2,1,1,1,2,0,0, 7,0x24,1,3,0,1,0, 14,0x24,2,1,2,2,16,2,0x44,0xac,0,0x80,0xbb,0,
    9,5,0x82,13,0,1,1,0,0, 7,0x25,1,1,0,0,0
};
static void set_profile(void)
{
    memcpy(cfg, profile, sizeof profile); cfg_size = sizeof profile;
    cfg[2] = (uint8_t)cfg_size; cfg[3] = (uint8_t)(cfg_size >> 8);
}
static void fm1_usb_reset(void) { memset(regs, 0, sizeof regs); }
static void fm1_usb_off(void) { dma = NULL; }
static void fm1_usb_host_attach(void *p) { assert(p == ep0buf); }
static unsigned fm1_usb_line(void) { return line; }
static void fm1_usb_ep_enable(unsigned bits) { (void)bits; }
static uint32_t mic_le16_(const uint8_t *p) { return (uint32_t)(p[0] | p[1] << 8); }
static void fm1_usb_rx_sync(void) {}
static void fm1_wdt_feed(void) { ++fm1_ms; }
static void fm1_usb_ep0_send(void *p, uint32_t n) { assert(p == ep0buf && n <= 64); ep0_count = n; }
static void fm1_usb_ep_rxbuf(unsigned ep, void *p) { assert(ep == 3); dma = p; }
static uint32_t sie_rd(unsigned reg) { return reg == 15 ? (low_speed ? 0x20 : 0x44) : regs[bank][reg]; }

static int response(const uint8_t *bytes, unsigned len, unsigned requested)
{
    pending_bytes = len < requested ? len : requested;
    memcpy(payload, bytes, pending_bytes);
    return 1;
}

static int route(void)
{
    if (!line || no_reply) return -1;
    if (address_on_bus == address_in_device) return 0;
    int found = -1;
    if (hub && hub_config == 7) {
        for (uint8_t p = 1; p <= hub_count; ++p) {
            if ((ports[p].status & 3u) == 3u && ports[p].address == address_on_bus) {
                assert(found == -1); /* two children enabled at address zero would collide */
                found = p;
            }
        }
    }
    return found;
}

static int hub_request(uint8_t type, uint8_t req, uint16_t value, uint16_t port, unsigned n)
{
    assert(hub_config == 7);
    if (type == 0xa0 && req == 6 && value == 0x2900 && port == 0) {
        const uint8_t b[] = {(uint8_t)(7+2*((hub_count+8)/8)), (uint8_t)(hub_bad_desc ? 0x28 : 0x29),
                             hub_count,hub_power_mode,0,75,0,0,255};
        return response(b,sizeof b,n);
    }
    if (!port || port > hub_count) return 0;
    ModelPort *v = &ports[port];
    if (type == 0xa3 && req == 0 && n == 4) {
        if (hub_fail_status) return 0;
        ++port_status_reads;
        if (first_power && !min_power_delay) min_power_delay = fm1_ms - first_power;
        if (v->reset_end && (int32_t)(fm1_ms-v->reset_end) >= 0 && !hub_reset_stuck) {
            v->status &= (uint16_t)~16u; v->reset_end = 0;
            if (v->status & 1u) { v->status |= 2; v->change |= 16; }
        }
        const uint8_t b[] = {(uint8_t)v->status,(uint8_t)(v->status>>8),(uint8_t)v->change,(uint8_t)(v->change>>8)};
        return response(b,sizeof b,n);
    }
    if (type != 0x23 || n) return 0;
    if (req == 3 && value == 8) return hub_power_mode < 2 && port != stall_power_port;
    if (req == 3 && value == 4) return (v->status & 0x109u) == 0x101u;
    return req == 1 && (value == 1 || (value >= 16 && value <= 20));
}

static void finish_hub_command(uint16_t value, unsigned p)
{
    ModelPort *v = &ports[p];
    if (setup[1] == 3 && value == 8) {
        v->status |= 0x100; ++power_commands;
        if (!first_power) first_power = fm1_ms;
    } else if (setup[1] == 3 && value == 4) {
        ++hub_resets; ++v->resets; v->status = (v->status | 16u) & ~2u;
        v->address = 0; v->reset_end = fm1_ms+30;
    } else if (setup[1] == 1 && value == 1) {
        ++v->disables; v->status &= (uint16_t)~2u; v->reset_end = 0;
    } else if (setup[1] == 1 && value >= 16 && value <= 20) {
        v->change &= (uint16_t)~(1u << (value-16u));
    } else assert(0);
}

static int answer_setup(void)
{
    uint8_t type = setup[0], req = setup[1];
    uint16_t value = mic_le16_(setup+2), index = mic_le16_(setup+4), n = mic_le16_(setup+6);
    cursor = pending_bytes = 0; ++setups;
    int target = route();
    if (target < 0) return 0;
    control_port = (uint8_t)target;
    int root_hub = hub && target == 0;
    int is_hub = root_hub || (target && ports[target].kind == NESTED);
    int other = target && ports[target].kind == OTHER;
    control_mps = is_hub ? 64 : endpoint0_mps;
    if (root_hub && dma && (regs[3][S_RXCSR1] & 0x20u)) ++online_ep0;
    if (type == 0x80 && req == 6) {
        const uint8_t d[] = {18,1,0x10,1,(uint8_t)(is_hub && hub != 2 ? 9 : product_class),0,0,control_mps,
            (uint8_t)(root_hub?0x6b:0x34),(uint8_t)(root_hub?0x1d:0x12),
            (uint8_t)(root_hub?1:0x78),(uint8_t)(root_hub?0:0x56),0,1,1,2,0,1};
        const uint8_t lang[] = {4,3,9,4}, name[] = {12,3,'M',0,'o',0,'d',0,'e',0,'l',0};
        const uint8_t hub_name[] = {8,3,'H',0,'u',0,'b',0};
        switch (value) {
        case 0x0100: return response(d,sizeof d,n);
        case 0x0200:
            if (is_hub) return response(hub_cfg,sizeof hub_cfg,n);
            if (other) return response(other_cfg,sizeof other_cfg,n);
            response(cfg,cfg_size,n);
            if (malformed_cfg && n>=4) { payload[2]=1; payload[3]=0x10; }
            if (no_profile && n>=sizeof profile) payload[sizeof profile - 16 + 2] = 2;
            return 1;
        case 0x0300: return response(lang,sizeof lang,n);
        case 0x0302: assert(index == 0x0409);
            return is_hub ? response(hub_name,sizeof hub_name,n) : response(name,sizeof name,n);
        default: return 0;
        }
    }
    if (type == 0 && req == 5) return address_on_bus == 0 && value == (unsigned)target+1 &&
        (!target || fail_zero_port != target);
    if (type == 0 && req == 9) return value == (unsigned)(is_hub ? 7 : 1) && address_on_bus != 0;
    if (root_hub) return hub_request(type,req,value,index,n);
    if (other || is_hub) return 0;
    if (type == 1 && req == 11) return !reject_alt && active_config == 1 && value == 1 && index == 2;
    if (type == 0x22 && req == 1) return !reject_set_rate && active_alt == 1 && index == 0x82 && value == 0x0100 && n == 3;
    if (type == 0xa2 && req == 0x81 && !reject_get_rate) {
        assert(active_alt == 1 && index == 0x82 && value == 0x0100 && n == 3);
        pending_bytes = 3; payload[0]=(uint8_t)wire_hz; payload[1]=(uint8_t)(wire_hz >> 8); payload[2]=0; return 1;
    }
    return 0;
}
static void sie_wr(unsigned reg, unsigned value)
{
    if (reg == S_INDEX) { assert(value < 5); bank = (uint8_t)value; return; }
    if (reg == S_POWER && value == 8) {
        ++resets; address_in_device = hub_config = active_config = active_alt = 0;
        for (uint8_t p=1; p<=hub_count; ++p) {
            ports[p].address=0; ports[p].status &= (uint16_t)~0x12u;
        }
        return;
    }
    if (reg == S_FADDR) { address_on_bus = (uint8_t)value; return; }
    if (reg < 16) return;
    if (bank == 0 && reg == S_CSR0) {
        uint8_t status = 0;
        switch (value) {
        case 0x0a: assert(ep0_count == 8); memcpy(setup,ep0buf,8); status = answer_setup() ? 0 : (no_reply ? 0x10 : 4); break;
        case 0x20: {
            uint32_t n = pending_bytes - cursor; if (n > control_mps) n = control_mps;
            memcpy(ep0buf,payload+cursor,n); cursor += n; regs[0][S_COUNT0]=(uint8_t)n; status=1; break;
        }
        case 0x02: assert(setup[0] == 0x22 && ep0_count == 3); wire_hz = (mic_le16_(ep0buf) | (uint32_t)ep0buf[2] << 16); ++set_rate_count; break;
        case 0x60:
            if (setup[0] == 0 && setup[1] == 5) {
                if (control_port) ports[control_port].address = setup[2];
                else address_in_device = setup[2];
            }
            if (setup[0] == 0 && setup[1] == 9) {
                if (hub && !control_port) hub_config = setup[2];
                else active_config = setup[2];
            }
            if (hub && !control_port && setup[0] == 0x23)
                finish_hub_command(mic_le16_(setup+2),mic_le16_(setup+4));
            if (setup[0] == 1 && setup[1] == 11) active_alt = setup[2];
            status=1; break;
        case 0x42: assert(setup[0] & 0x80); break;
        case 0: break;
        default: assert(0);
        }
        regs[0][S_CSR0]=status; return;
    }
    if (bank == 3 && reg == S_RXCSR1 && value == 0x20) {
        assert(address_on_bus > (hub ? 1 : 0));
        ++iso_requests;
    }
    regs[bank][reg] = (uint8_t)value;
}
#include "usb_ext.h"
static void usb_host_switch(int on) { ext_mode(on ? EXT_MIC : EXT_OFF); }

static void pump(unsigned ms)
{
    for (unsigned i=0; i<ms; ++i) {
        ++fm1_ms; ext_task(fm1_ms);
        if (uh.run) uh_poll();
        if (uh.run) uh_poll();
    }
}
static void reset_lab(void)
{
    uh = (__typeof__(uh)){0}; mic_info=(MicInfo){0}; usb=(__typeof__(usb)){.up=1};
    ext_stop(); ext_down=0; ext=(__typeof__(ext)){0}; fm1_ms=1; bank=0; address_in_device=address_on_bus=0;
    line=low_speed=no_reply=reject_alt=reject_set_rate=reject_get_rate=malformed_cfg=no_profile=hub=0;
    memset(ports,0,sizeof ports); hub_count=4; hub_config=hub_power_mode=hub_bad_desc=0;
    stall_power_port=hub_fail_status=hub_reset_stuck=fail_zero_port=0; port_status_reads=power_commands=hub_resets=0;
    first_power=min_power_delay=online_ep0=0;
    active_config=active_alt=0; endpoint0_mps=8; dma=NULL; setups=resets=set_rate_count=iso_requests=0;
    wire_hz=44100; mic_preferred=44100; set_profile();
    usb_host_switch(1); pump(200); assert(uh.on && !uh.run && !setups && !usb.up && mic_info.stage==MIC_WAIT);
}
static void plug(void) { line=2; pump(220); }
static void send_in(unsigned n, uint8_t csr)
{
    assert(dma && uh.run && regs[3][S_RXCSR1]==0x20 && n<=MIC_FS_PACKET);
    if (hub) {
        int target = route(); assert(target > 0 && ports[target].kind == AUDIO && active_alt == 1);
    }
    memset(dma,0,n);
    for (unsigned i=0; i+3<n; i+=4) { dma[i+1]=0x40; dma[i+3]=0xe0; }
    regs[3][S_RXCOUNT1]=(uint8_t)n; regs[3][S_RXCOUNT2]=(uint8_t)(n>>8); regs[3][S_RXCSR1]=csr;
    uh_poll();
}
static void run_audio(uint32_t hz, int through_hub)
{
    reset_lab(); mic_preferred=hz;
    if (through_hub) {
        hub=1;
        port_plug(1,OTHER,0); port_plug(4,AUDIO,0);
    }
    plug();
    if (through_hub) {
        pump(700);
        assert(uh.hub_addr==1 && address_on_bus==5 && mic_hub.port==4 && !strcmp(mic_hub.product,"Hub"));
        assert(ports[1].disables==1 && !(ports[1].status & 2) && ports[4].address==5);
        assert(mic_hub.connected==9 && power_commands==4 && min_power_delay>=150);
    }
    assert(uh.run && mic_info.stage==MIC_READY && mic_info.vid==0x1234 && mic_info.pid==0x5678);
    assert(!strcmp(mic_info.product,"Model") && set_rate_count==1 && wire_hz==hz);
    assert(mic_info.clock_mode==MIC_CLOCK_READ && regs[3][26]==0x12 && regs[3][27]==1 && iso_requests==1);
    assert(mic_info.fmt.mps==256 && mic_info.fmt.slot==2 && mic_info.fmt.bits==16);
    unsigned src=0, dac=0, blocks=0; int16_t out[256]; int ok=0;
    uint32_t initial_setups = setups;
    for (unsigned ms=0;ms<60000; ++ms) {
        ++fm1_ms; ext_task(fm1_ms); src+=hz; unsigned n=src/1000u; src%=1000u; send_in(n*4u,1); uh_poll();
        dac+=441176;                                  /* the I2S: 44,117.6 Hz, 256-frame renders */
        while (dac>=2560000) { dac-=2560000; ok=ext_render(out,256); ++blocks; }
        if (ms>1000 && ms%101==0) { assert(ok && out[0]==4096 && out[255]==4096); }   /* (16384 - 8192) / 2 */
    }
    assert(initial_setups == setups && !online_ep0);
    assert(blocks>10000 && mic_info.frames==hz*60 && mic_info.packets==60000 && mic_info.stage==MIC_STREAM);
    assert(ext.underruns<=1 && !ext.overruns);       /* (one at the start: the render begins mid-packet) */
    assert(mic_info.observed_hz>hz-50 && mic_info.observed_hz<hz+50);
    send_in(0,1); send_in(3,1); send_in(300,1); assert(mic_info.zero_packets==1 && mic_info.bad_packets==2);
    send_in(0,8); assert(mic_info.errors==1 && uh.run);
    if (through_hub) {
        port_plug(4,EMPTY,0); pump(1100);
        assert(mic_info.stage==MIC_HUB_WAIT && uh.hub_addr==1 && hub_config==7 && resets==1 && mic_hub.connected==1);
    } else { line=0; pump(700); assert(mic_info.stage==MIC_LOST); }
    assert(!uh.run && !ext.live);
    assert(!ext_render(out,256)); for (unsigned i=0;i<256;i++) assert(!out[i]);
    if (through_hub) { port_plug(4,AUDIO,0); pump(600); } else plug();
    assert(uh.run && mic_info.frames==0 && set_rate_count==2 && !online_ep0);
    unsigned s0=usb_starts;
    usb_host_switch(0); pump(5); assert(!uh.run && !uh.on && !ext.live && ext_down && !usb.up && usb_starts==s0);
    pump(500); assert(!ext_down && usb.up && usb_starts==s0+1);    /* a device again, for the computer */
    printf("PASS %s %u Hz: %u PCM frames, %u DAC blocks, 60 s, zero drift losses, stereo/mute/replug.\n",
            through_hub ? "hub port 4" : "direct",hz,hz*60,blocks);
}
static void hub_cases(void)
{
    reset_lab(); hub=2; hub_power_mode=2; /* class in interface, always powered */
    for (unsigned p=1; p<=hub_count; ++p) ports[p].status=0x100;
    plug(); pump(1100);
    assert(hub_config==7 && !power_commands && mic_hub.present && mic_hub.reported==4 &&
           mic_info.stage==MIC_HUB_WAIT && !mic_info.vid && !hub_resets);
    port_plug(2,AUDIO,0); pump(750);
    assert(uh.run && mic_hub.port==2 && address_on_bus==3 && mic_info.vid==0x1234 && mic_hub.vid==0x1d6b);
    /* Child comes and goes between polls, while the root line stays asserted. */
    port_plug(2,EMPTY,0); port_plug(2,AUDIO,0); pump(2400);
    assert(uh.run && set_rate_count==2 && uh.hub_addr==1 && !online_ep0 && resets==1);

    reset_lab(); hub=1; port_plug(1,NESTED,0); plug(); pump(800);
    assert(uh.hub_addr==1 && !uh.run && mic_info.stage==MIC_HUB_NESTED && ports[1].disables==1);
    port_plug(3,AUDIO,0); pump(650); assert(uh.run && address_on_bus==4);
    line=0; pump(1100); assert(!mic_hub.present && !uh.run && mic_info.stage==MIC_LOST);
    line=2; pump(700); assert(uh.run && mic_hub.port==3);

    reset_lab(); hub=1; fail_zero_port=1; port_plug(1,AUDIO,0); plug(); pump(2200);
    assert(!uh.run && ports[1].resets==3 && ports[1].disables==3 && !ports[1].address &&
           mic_info.stage==MIC_USB_ERROR && mic_info.failed_at==MIC_ADDRESS);
    pump(2000); assert(ports[1].resets==3 && resets==1);
    port_plug(4,AUDIO,0); pump(680); assert(uh.run && address_on_bus==5);

    reset_lab(); hub=1; hub_reset_stuck=1; port_plug(2,AUDIO,0); plug(); pump(900);
    assert(!uh.run && mic_info.stage==MIC_HUB_PORT_FAIL && ports[2].disables==1 && !ports[2].address);
    reset_lab(); hub=1; port_plug(1,AUDIO,0x200); plug(); pump(900);
    assert(mic_info.stage==MIC_HUB_SPEED && !hub_resets);
    port_plug(2,AUDIO,8); pump(400);
    assert(mic_info.stage==MIC_HUB_OVERCURRENT && !ports[2].resets);
    port_plug(2,AUDIO,0); pump(650); assert(uh.run && address_on_bus==3);

    reset_lab(); hub=1; hub_count=17; port_plug(15,AUDIO,0); plug(); pump(1800);
    assert(mic_hub.reported==17 && mic_hub.limit==15 && mic_hub.connected==0x4000 && address_on_bus==16 && uh.run);
    reset_lab(); hub=1; hub_bad_desc=1; plug(); pump(400);
    assert(!uh.hub_addr && mic_hub.present && mic_info.stage==MIC_BAD_DESC);
    reset_lab(); hub=1; hub_fail_status=1; plug(); pump(400);
    assert(!uh.hub_addr && mic_info.stage==MIC_USB_ERROR && mic_info.failed_at==MIC_HUB_STATUS);
    uint32_t stopped=setups; pump(2000); assert(setups==stopped);
    reset_lab(); hub=1; stall_power_port=2; plug(); pump(400);
    assert(!uh.hub_addr && mic_info.stage==MIC_USB_ERROR && mic_info.failed_at==MIC_HUB_POWER && mic_hub.port==2);
    reset_lab(); hub=1; stall_power_port=2; ports[2].status=0x100; port_plug(2,AUDIO,0); plug(); pump(800);
    assert(uh.run && address_on_bus==3 && power_commands==3);

    reset_lab(); hub=1; plug(); pump(600); usb_host_switch(0); pump(200);
    stopped=setups; pump(700); assert(!uh.on && !uh.run && setups==stopped && usb.up);
    puts("PASS hub: empty/late attach, per-port addressing, isolation/retry, reconnect, independent IDs, root removal, no EP0 during ISO.");
    puts("PASS hub: port 15, power-good, always powered, switch STALL, class in interface, reset timeout, speed, overcurrent, nested and PC mode.");
}
/* PHONE / PC: the descriptors change (a detach, then a start with the output), the host opens alt 1 and sends
   44.1 kHz stereo packets on EP4 OUT; the render hears their mono sum. A computer clock 0.1 % fast stays locked. */
static void phone_case(void)
{
    reset_lab(); usb_host_switch(0); pump(600);      /* back to a plain device */
    unsigned starts=usb_starts; usb.config=1;
    ext_mode(EXT_PHONE); pump(1); assert(ext_down && !usb.up && !usb_out_on);
    pump(450); assert(!ext_down && usb_out_on && usb.up && usb_starts==starts+1);
    usb.config=1; uo_config(); assert(!uo.alt && !ext.live);
    uo_stream(1); assert(ext.live && ext.hz==44100);
    unsigned src=0, dac=0, blocks=0, bad=0; int16_t out[256];
    for (unsigned ms=0; ms<30000; ++ms) {
        src+=44144; unsigned n=src/1000u; src%=1000u;    /* 44.1 kHz + 0.1 % */
        uint32_t *rx=ext_dma;
        for (unsigned i=0;i<n;i++) rx[i]=(uint32_t)(uint16_t)12000u | (uint32_t)(uint16_t)(-4000) << 16;
        regs[4][S_RXCOUNT1]=(uint8_t)(n*4u); regs[4][S_RXCOUNT2]=(uint8_t)((n*4u)>>8); regs[4][S_RXCSR1]=1;
        uo_service(); assert(regs[4][S_RXCSR1]&0x10);   /* FlushFIFO: the packet is taken */
        dac+=441176;
        while (dac>=2560000) { dac-=2560000; if(!ext_render(out,256) && ms>100) bad++; ++blocks;
            if(ms>100) assert(out[0]==4000 && out[128]==4000); }
    }
    assert(!bad && ext.underruns<=1 && !ext.overruns && uo.pkts==30000);
    uo_stream(0); assert(!ext.live);
    ext_mode(EXT_OFF); pump(1); assert(ext_down); pump(450); assert(!usb_out_on && usb.up);
    printf("PASS phone / PC: descriptors swapped, %u packets at 44.1 kHz + 0.1 %%, %u renders, mono sum, no glitch.\n",
           uo.pkts,blocks);
}
/* the H2n may offer 24-bit: packed (3 bytes) and in 4-byte slots, stereo and mono, all reach the ring as Q15 */
static void format_case(void)
{
    static const uint8_t p24[] = {0x11,0x00,0x20, 0x22,0x00,0xF0};        /* L 0x2000xx, R 0xF000xx */
    static const uint8_t p32[] = {0,0x11,0x00,0x20, 0,0x22,0x00,0xF0};
    static const uint8_t m16[] = {0x00,0x30, 0x00,0xD0};
    MicFormat f = {.channels=2,.slot=3,.bits=24,.mps=96};
    ext_start(48000);
    assert(ext_ingest(&f,p24,6)==1 && ext_ring[0]==(0x2000+(int16_t)0xF000)/2);
    f.slot=4; assert(ext_ingest(&f,p32,8)==1 && ext_ring[1]==ext_ring[0]);
    f=(MicFormat){.channels=1,.slot=2,.bits=16,.mps=96};
    assert(ext_ingest(&f,m16,4)==2 && ext_ring[2]==0x3000 && ext_ring[3]==(int16_t)0xD000 && ext_w==4);
    assert(!ext_ingest(&f,m16,3));
    ext_stop(); assert(!ext_ingest(&f,m16,4));
    puts("PASS formats: 24-bit packed and in 32-bit slots, 16-bit mono, malformed and stopped packets.");
}
int main(void)
{
    format_case();
    setvbuf(stdout,NULL,_IONBF,0);
    run_audio(44100,0); run_audio(48000,0);
    run_audio(44100,1); run_audio(48000,1);
    hub_cases();
    reset_lab(); reject_alt=1; plug(); assert(!uh.run && mic_info.stage==MIC_USB_ERROR && mic_info.failed_at==MIC_SET_ALT && mic_info.control_result==-2);
    reset_lab(); reject_set_rate=1; plug(); assert(!uh.run && mic_info.failed_at==MIC_SET_RATE && mic_info.control_result==-2);
    reset_lab(); cfg[sizeof profile-4]=0; plug();
    assert(uh.run && !set_rate_count && mic_info.clock_mode==MIC_CLOCK_OBS);
    for (unsigned ms=0;ms<2100;++ms) { ++fm1_ms; send_in(192,1); }
    assert(ext.hz==48000 && mic_info.observed_hz==48000);
    reset_lab(); reject_get_rate=1; plug(); assert(uh.run && mic_info.clock_mode==MIC_CLOCK_ACK);
    reset_lab(); malformed_cfg=1; plug(); assert(!uh.run && mic_info.stage==MIC_TOO_LONG);
    reset_lab(); no_profile=1; plug(); assert(!uh.run && mic_info.stage==MIC_NO_FORMAT && mic_info.vid);
    reset_lab(); no_reply=1; plug(); assert(!uh.run && mic_info.failed_at==MIC_DEVICE && resets==UH_ROOT_TRIES);
    reset_lab(); low_speed=1; plug(); assert(!uh.run && mic_info.stage==MIC_LOW_SPEED);
    reset_lab(); assert(!mic_root.resets && !(mic_root.levels & 4u)); line=2; pump(45); line=0; pump(150);
    assert(!mic_root.resets && mic_root.levels & 4u && mic_info.stage == MIC_WAIT);
    reset_lab(); plug(); pump(1600); assert(!uh.run && mic_info.stage==MIC_NO_PACKETS && resets==1);
    reset_lab(); plug(); send_in(0,0x40); pump(10); assert(mic_info.stage==MIC_RX_ERROR && !uh.run);
    puts("PASS control transfer stages, unsupported profiles, timeout, stall and role handover.");
    phone_case();
}
