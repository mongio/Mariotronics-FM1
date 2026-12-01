# Licensing

Mario Texture's VIRGO is free software under the GNU General Public License, version 3 only (`GPL-3.0-only`, full text
in `LICENSE`). You may use, study, change and share it. If you give someone a firmware built from it, give them its
complete source under the same licence too.

## Who made what

| | |
| --- | --- |
| VIRGO: `firmware/src/virgo.c`, `virgo_dsp.c`, `virgo_ui.c`, `virgo_panel.c`, `virgo_bt.c`, `virgo_smc.c`, `vgfx.c`, `midi_uart.c` changes, the editor `web/`, `tools/gen_virgo_tables.py`, `tools/gen_aafont.py`, `README.md`, `LEGGIMI.md` | Copyright (C) 2026 Mario Texture, written with the help of Claude (Anthropic) |
| The platform: `firmware/hal/`, `firmware/loader/`, `crt0.S`, `app.ld`, `firmware/src/` (`usb.c`, `ota.c`, `recovery.c`, `lcd.c`, `gfx.c`, `libc.c`, `bootguard.h`, `uac_fir.h`), `tools/` (the build) | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| The starting point: [Dinghy](https://github.com/zvenson/dinghy) — the wiring `platform.c`, the host mode `tests/host.c` | zvenson |
| The sister firmware VIRGO grew out of: [GRANA](https://github.com/mongio/grana-fm1) (user bank, sample editor, Bluetooth glue) | Mario Texture |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Inter (Rasmus Andersson and the Inter Project Authors), rasterised into `firmware/gen/virgo_font.h` | SIL OFL 1.1 | `assets/fonts/Inter-LICENSE.txt` |
| Roboto (Google, the Roboto Project Authors), condensed width, rasterised into `firmware/gen/eno_panel.h` by `tools/eno_panel.py` for the Mariotronics panel | SIL OFL 1.1 | `assets/fonts/Roboto-LICENSE.txt` |
| Terminus font 8x16 (ter-u16n), rendered into `firmware/gen/felucca_font.h` | SIL OFL 1.1 | `assets/fonts/Terminus-LICENSE.txt` |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package (and inside the built editor `virgo-editor.html`, which carries the packages); no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Science

Quasi-normal mode fits: E. Berti, V. Cardoso, C. M. Will, *Phys. Rev. D* 73, 064030 (2006). Catalogue values rounded
from the GWTC catalogues of LIGO, Virgo and KAGRA. VIRGO is not affiliated with the Virgo Collaboration, EGO, LIGO or
KAGRA; the name is a tribute.

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments; "M-VAVE" and "FM-1" belong to their
owners. VIRGO is not made or endorsed by them.

## VIRGO + Bluetooth

- `firmware/src/ble/`, `firmware/hal/fm1_ble.h`, `fm1_ble_rf.h`, `ble_rf_tables_v15.h` (copied to `firmware/gen/ble_rf_tables.h`):
  Optimist's BLE stack and WL82 driver (w0ts/optimist, commit 4b05f23, GPL-3.0-only OR MPL-2.0), unchanged.
- `firmware/src/virgo_bt.c`: the glue, after fm1-dock's `src/ble/hx.c` (Joakim Eriksson, GPL-3.0-only) and Optimist's
  `io/midi/midi_ble.c`, by way of GRANA.
- `firmware/src/virgo_smc.c`: the SMC-Mixer's DAW mode, after Hortator's `smc.c` (DeadActive, GPL-3.0-only).


AIR Lab uses fm1_wifi.h from hugelton/felucca-bsp (fdd709fd0066b878b03c144776404d63811db13e), dual GPL-3.0-only or MPL-2.0, and fm1_wifi_wlc.h from charlesvestal/fm1-base (30397702339c2ecb8fe20aa89e4cda0b4975f0d8), Apache-2.0. See the notices in both headers and APACHE-2.0.txt.

## Mariotronics 1.21: EXT. SIGNAL (USB audio in)

These files stay under the **Mozilla Public License 2.0** (`MPL-2.0`, full text in `MPL-2.0.txt`). MPL-2.0 lets them
be combined with this GPL-3.0 firmware; they keep their own notices, and their source (with any changes) is in this
tree and in the sources zip.

| File | From |
| --- | --- |
| `firmware/src/usb_ext.h` | the USB audio output (`FELUCCA_UAC_OUT`, plain variant) of `chip/usb.c` and the USB host of `chip/usb_host.c` in [felucca-bsp](https://github.com/hugelton/felucca-bsp) (fdd709fd0066b878b03c144776404d63811db13e): Leo Kuroshita (Hügelton Instruments), Adrien Tibi (Recursive Field Instruments), Kerem Kilic (Ellic Studio); with the MARIO MIC LAB patch; adapted for Mariotronics (one mono ring, the render at the I2S rate, the mode changes) |
| `firmware/hal/fm1_usb_host.h` | the host additions of felucca-bsp `chip/fm1_usb.h` (Adrien Tibi, Leo Kuroshita), written against the public JieLi AC79 SDK (Apache-2.0) |
| `firmware/src/miclab/` (`mic.h`, `mic_profile.c`, `mic_host.h`, `mic_hub.h`) | MARIO MIC LAB for M-VAVE FM-1 0.3.0 (Mario Texture), MPL-2.0 |
| `tests/usb-ext-model.c` | MARIO MIC LAB 0.3.0 `tests/usb_model.c` (the SIE and bus model), extended |

The rest of `usb.c` (the descriptors with the output, the hooks) stays GPL-3.0 as before.
