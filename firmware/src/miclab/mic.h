/* SPDX-License-Identifier: MPL-2.0
 * From MARIO MIC LAB for M-VAVE FM-1 0.3.0 (app/mic.h). Mariotronics 1.21: the audio ring is the EXT. SIGNAL ring
 * (usb_ext.h, mono 16-bit), the configuration buffer shares it, and the packet limit fits a 48 kHz stereo 32-bit
 * stream. See NOTICE and LICENSING.md. */
#pragma once
#include <stdint.h>

#define MIC_FS_PACKET 576u   /* 48 frames x 2 ch x 4 bytes + the 49th: larger alternates are passed over */
#define MIC_CFG_LIMIT 2048u  /* the configuration is read into the (idle) audio ring */
#define MIC_RATE_44 1u
#define MIC_RATE_48 2u
#define MIC_HUB_PORTS 15u

typedef struct {
    uint8_t config, iface, alt, ep, interval, channels, slot, bits;
    uint8_t rates, rate_control, self_powered, max_power;
    uint16_t mps;
    uint32_t hz;
} MicFormat;

typedef enum {
    MIC_WAIT, MIC_RESET, MIC_DEVICE, MIC_ADDRESS, MIC_CONFIG, MIC_SELECT,
    MIC_SET_CONFIG, MIC_SET_ALT, MIC_SET_RATE, MIC_READY, MIC_STREAM,
    MIC_LOST, MIC_NO_PACKETS, MIC_LOW_SPEED, MIC_BAD_DESC, MIC_TOO_LONG,
    MIC_NO_AUDIO, MIC_UAC2, MIC_NO_FORMAT, MIC_USB_ERROR, MIC_RATE_ERROR,
    MIC_RX_ERROR, MIC_HUB_WAIT, MIC_HUB_DESC, MIC_HUB_POWER, MIC_HUB_STATUS,
    MIC_HUB_RESET, MIC_HUB_DISABLE, MIC_HUB_PORT_FAIL, MIC_HUB_SPEED,
    MIC_HUB_NESTED, MIC_HUB_OVERCURRENT
} MicStage;

typedef struct {
    uint16_t vid, pid, connected, port_status, port_change;
    uint8_t present, reported, limit, port;
    char product[32];
} MicHubInfo;

typedef struct {
    uint8_t levels;
    uint32_t resets;
} MicRootTrace;

typedef struct {
    volatile MicStage stage;
    MicStage failed_at;
    int control_result;
    uint16_t vid, pid, config_len;
    uint8_t config_count, clock_mode;
    volatile uint8_t rx_csr;
    volatile uint32_t packets, frames, errors, bad_packets, zero_packets, observed_hz;
    uint16_t last_size;
    char product[32];
    MicFormat fmt;
} MicInfo;

enum { MIC_CLOCK_FIXED, MIC_CLOCK_ACK, MIC_CLOCK_READ, MIC_CLOCK_OBS };

static uint16_t mic_le16(const uint8_t *p);
static uint32_t mic_le24(const uint8_t *p);
static MicStage mic_select(const uint8_t *cfg, uint32_t len, uint32_t preferred, MicFormat *chosen);
