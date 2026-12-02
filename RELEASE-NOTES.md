# Mariotronics release notes

## 1.22 beta 5 (FM-1_888, local hardware test)

* **Pedal holds every ENO voice** (NOTE FX Pedal or CC 64): SAMPLED, glass, choir, bowed glass and the pads too, not only the piano. The other engines use HOME's hold.
* **One place per modulation**, in every engine but FRIPP:
  * **Vibrato** only on LFO. PHRASING no longer repeats it: K3 is **Bend** (MIDI pitch bend range, off to 12 semitones; pitch bend is new), K4 **Glide** (LEGATO slides only between joined notes, ALWAYS also from the last note).
  * **Tremolo** only on TOUCH. MOTION stays where it is not a tremolo: body for the piano and SAMPLED, shimmer for glass and bowed glass, chorus for the choir; organs, pads, RILEY and RADIGUE no longer have it.
  * **MATRIX takes in LFO 2 and ROUTING:** six slots, amounts -63..63, new targets Bend (±7 semitones), Arp density, Gate (plays the scale root; the Wi-Fi with radio traffic, an LFO above its middle) and Scale note; MATRIX LFO A from 0.005 to 20 Hz. The LFO button: LFO, MATRIX, MATRIX LFO, SOURCE.
  * Earlier programs move theirs: LFO 2 and the two Wi-Fi routes into free MATRIX slots, MOTION's tremolo into a MATRIX Level slot, PHRASING to Bend 2 / LEGATO. No factory program loses a routing. FRIPP keeps LFO 2 and ROUTING and sounds as before.
* **Editor, Samples:** Read from FM-1 now reads the recordings too (it gave "Cannot read properties of null"); **Save bank…** and **Load bank…** keep the whole bank (recordings, notes, layout, file names) in a .mtsamples file.

## 1.22 beta 4 (FM-1_887, local hardware test)

* **SAMPLED replaces the FM Rhodes** (ENO, K1, where the Rhodes was): it plays the sample bank loaded from the editor (a Rhodes, for instance), while PIANO always keeps the firmware's own piano. With no bank loaded SAMPLED plays the firmware piano. Programs that used the Rhodes now play SAMPLED.
* **Editor, Samples:** each slot takes its sampled note from the file name (A2, C#3, Db4, 60…) and it can be changed; layout 6 notes × 2 velocities or 12 notes × 1 velocity.
* **TOUCH, the second ENV page, in every engine** (press ENV again): Velocity → tone, Velocity → level, Tremolo and Tremolo rate (1–10 Hz). The tremolo has left the ENO voice pages; programs that used it get the same depth on TOUCH. FRIPP's sound is unchanged with TOUCH at its defaults.
* **NOTE FX K4 is Pedal** (ENO): holds the notes like the sustain pedal, without a pedal.
* **EQ removed** from the FX cycle (Compressor, Fuzz, Wah, Amp/Cab, Filter, Ensemble, Plate). The factory programs all had it flat.
* **Phaser:** six stages instead of four (three notches), a sweep of about three octaves and more feedback; Mix 50 already gives the full effect.
* **Lighter audio rendering:** the audio code no longer uses the hardware divider for constant divisions in the sample loop (the sine table, the plate, the piano strings and soundboard, tape, effects): 331 divisions became 98, replaced by a multiply and a shift that give exactly the same numbers. The sound is identical sample for sample; the gain is to be measured on the FM-1 (MIDI page, CPU).

## 1.22 beta 3 (FM-1_886, local hardware test)

* **Less CPU per note:** the Rhodes skips its strike operators once they have died away (most of each note) and the bark operator when its index is zero; every ENO voice skips the tremolo sine when Tremolo is off.

## 1.22 beta 2 (FM-1_885, local hardware test)

* **No more crackle from the fourth note** in ENO, RILEY, RADIGUE and STOCKHAUSEN: when the CPU passes 90 % the load governor now fades the oldest voice out in about 3 ms instead of stopping it dead, and a stolen voice fades over about 1.5 ms under the new note. FRIPP behaves as before.
* The FM Rhodes computes its envelopes once every 16 samples: the same sound, less CPU.

## 1.22 beta 1 (FM-1_884, local hardware test)

* **Rhodes in FM, after the DX7's classic electric piano:** three two-operator stacks. A 14:1 pair gives the metallic strike, its index falling within tenths of a second; two 1:1 pairs a few cents apart give the round, chorused body, one with a bark that grows with velocity, one with self-feedback for warmth. Tine sets the strike, Pickup the bark; up the keyboard the notes decay faster and the bark thins out.
* **PLAY's green LED** (the second LED under PLAY, as other FM-1 firmwares use it): green while the tape moves, yellow (green and red) when stopped. REC stays red.

## 1.21 (FM-1_883)

Three test builds (1.21 beta 1–3) lead to this release. FRIPP sounds as before.

* **EXT. SIGNAL: sound from the USB port** (GLO, after OFF-TAPE), into the instrument before the tape, so the looper, the effects and the modulations work on it. K1 Source: OFF, PHONE (the FM-1 reconnects as a USB audio output: a phone or computer plays into it, 44.1 kHz) or USB MIC (the FM-1 becomes a USB host for a class compliant microphone or recorder such as the Zoom H2n, 44.1/48 kHz, 16/24 bit, directly or behind one powered hub; the FM-1 does not power its port, and the editor and USB MIDI are away meanwhile). K2 Gain, K3 Path (FX and DIRECT are recorded; FX ONLY passes the POST effects and the plate, THRU is heard clean, neither is recorded), K4 Gate. The page shows what the port does and the input level. Source always starts OFF. The USB code comes from MARIO MIC LAB 0.3.0 and Felucca-BSP (MPL-2.0, see LICENSING.md).
* **SELECT follows the buttons:** clockwise HOME, SAVE, ARP, then FX, SEL, ENV, LFO, EDIT, GLO; anticlockwise the other way; within a button its pages in press order.
* **Rhodes rebuilt.** 1.20 made the octave partial seven times louder than the fundamental (it sounded an octave up, like an organ) and read every note at the softest touch. Now the fundamental leads; Pickup sets the bark, which grows with velocity, fades faster than the tone and thins out up the keyboard; Tine sets the bell partial and the hammer tick.
* **Choir rebuilt:** five vowels on Wave, a second voice a few cents flat, breath on Air. Glass Strike and Alloy, Bowed Glass Bow and Glass, and the ENO tone control all reach further.
* **MATRIX in every engine but FRIPP** (LFO, after LFO 2), with Timbre, Ensemble depth and rate, Off-Tape level and Arp rate as new targets; Pitch, Level and Color act on ENO, RILEY and STOCKHAUSEN voices too.
* **Wi-Fi as a note source:** ROUTING targets Gate (radio traffic plays notes) and Scale Note (up to an octave, quantized to the scale).
* **Lighter audio rendering:** constant calculations out of the sample loop, fewer divisions, silent piano resonances skipped; the load governor sheds the oldest voice above 90 %.
* **Display:** PLAY green, STOP yellow, REC and DUB red; the startup animation is a second shorter. To make room the instrument illustrations use 16 colours, dithered.
* **Editor:** POWER ON inside the display, texts brought up to date, piano samples and installation expect the new identity.

## 1.20 (FM-1_879)

Seven test builds (1.20 beta 1–7) lead to this release. FRIPP sounds as before.

* **Stability.** Turning on Wi-Fi starts the radio's Bluetooth side; its interrupts now stay off while Bluetooth is off. They could corrupt the stack and restart the FM-1 with a red screen. Global settings (wow, flutter, speed, keys…) are appended to flash instead of erasing a sector on every save: no more crackle, dimmed key lights or freezes while turning global controls.
* **CPU meter and load governor.** The MIDI page shows the version and the audio load. Above 85 % the oldest voice is released; above 95 % the ensemble pauses. Heavy patches click instead of freezing.
* **Crash report.** If the FM-1 ever faults, the report (registers, stack trail, page, engine, voice, Wi-Fi) stays on screen after the restart until a key is pressed.
* **ENO:** Bright Piano removed (programs that used it play the Piano); a new Rhodes (exponential tine decay, inharmonic attack, pickup bark that grows with velocity); three dark pads, ABYSS, NOCTURNE and UMBRA. Voice order on K1: Piano, Rhodes, Glass, Choir, Bowed Glass, Evening Glass, Dusk Choir, Tidal Haze, Abyss, Nocturne, Umbra.
* **RADIGUE modulation matrix** (LFO, after LFO 2): four routings from LFO A, LFO B (smooth random), Wi-Fi or note age to Beat, Color, Sub, Drift, Pitch, Level, Filter, Plate or Tape; MATRIX LFO sets both rates (0.005–2 Hz), Spread across the four voices and shape. Saved in programs.
* **PRE/POST.** ENSEMBLE Type: ensemble, chorus, phaser, flanger before or after the tape. FILTER Type: LP, HP or off, PRE or POST; EQ and filter move together. POST effects are heard but not recorded.
* **Engine changes keep the post-loop chain:** plate, tape delay, feedback and return, the second head, and ensemble, EQ and filter when set to POST.
* **OFF-TAPE** is now a global tape setting, in the GLO cycle after ERASE.
* **Factory bank across the engines:** P01–P16 FRIPP, P17–P32 ENO, P33–P40 RILEY, P41–P52 RADIGUE with the matrix, P53–P60 STOCKHAUSEN, P61–P64 studies. Programs you saved are unchanged.
* **Piano samples:** the FM-1 shows RECEIVING SAMPLES with progress and the result; keys and saves wait during the transfer, and the editor resends a piece whose answer is lost.
* **Display:** a Revox A77 style TAPE SPEED knob drawn on the panel; the version at start-up.

## 1.19 (FM-1_878)

The test builds ENO Studio Lab 5–7 lead to this release; the name is no longer used.

* **Four knobs on every page.** SCALES: Transpose, Tune. BLE MIDI: Keys Out, Thru (USB/TRS and Bluetooth forwarded both ways). OFF-TAPE: Tone, Pan, Time (20–180 ms). KEYS (was LIGHTS): Hold Key, Velocity, Hold time. HEAD 2: Level, Length, Reverse. ERASE: Depth, Soft. SPEED: Glide, Fine. TIMBRE: four controls for every voice. MOTION: Shape, Delay.
* **Engines** (FRIPP unchanged; every new control starts off, so existing programs sound as before). ENO Glass, Choir, Rhodes and Bowed Glass: Octave and Sympathetic. RILEY: Percussion (third harmonic and key click) and Leslie (slow chorale 1–4, fast tremolo 5–8). RADIGUE: Sub (an octave below) and Drift (the beating wanders). STOCKHAUSEN: a RING MOD page (EDIT from TIMBRE) with Ring, Ratio, Excite (strike, bow, scrape) and Drift.
* **LFO 2** (LFO, second press): 0.02–20 Hz, seven shapes, eleven targets, signed depth. It adds to the vibrato and to the Wi-Fi routes.
* **ENSEMBLE** (in the FX cycle after FILTER): string ensemble, chorus, phaser and flanger in stereo, before the tape. Wi-Fi and LFO 2 can move its rate and depth.
* **Keyboard HOLD** as in GRANA: a held note pressed again restarts (RESTART, default) or ends (RELEASE). The long press is set on KEYS (0.5–2.0 s, 1.0 s default).
* **Arpeggio** down to one step every 20 seconds (twelve slower rates below 3 Hz).
* **Piano samples** in the editor: twelve slots (six notes, soft and hard), each Factory, Sustain or your own audio file. Clear messages; another firmware's samples are erased only after confirmation. The earlier sustain bank keeps working.
* **Display:** new MIDI and KEYS icons drawn on the screen itself, and views for LFO 2, ENSEMBLE and RING MOD.
* Preset backups are staged in the tape memory while restoring (the loop is erased); backups from Lab 6 and Lab 7 are converted by the editor.

## Earlier test builds (ENO Studio Lab)

### Lab 7 (1.18-eno7, FM-1_877)

* **Display.** Roboto Condensed throughout. Labels are never squeezed: the status row places page, engine, preset and transport by measured width and moves to the small face when needed. The battery sits on a dark tab at the top right of the screen. FIELD RECEIVER has a moving-needle meter with ballistics and a bar for each Wi-Fi channel; the ARP view lights the playing step and lets it fade.
* **ARP FEEL** (ENO, RILEY, RADIGUE: press ARP a second time). Swing from straight (default) to 75 % on the first of each pair; Accent OFF, 3+3+2, 4 or 2; Human loosens timing and touch; Repeat plays each step up to four times. ENO no longer forces the swing of PHASE and ORBIT. FRIPP is unchanged.
* **Wi-Fi modulation.** ROUTING has two routes, each with a target and a signed amount. Targets: the engine's own timbre, Color, Level (down to silence), Pitch (up to a fifth), Filter (opens a low-pass even with FILTER off), Tape (wow and flutter), Plate (send and decay), Arp Rate (up to four times faster or slower) and Density (negative: rests; positive: repeats).
* ARP FEEL and both routes are stored with each program and in preset backups. Programs and backups from earlier versions load with the defaults; the editor pads older backup files.
* The startup artwork is stored with PackBits: 25 KB of flash freed, same picture.

### Lab 6 (1.18-eno6, FM-1_876)

* **Audio from RAM.** The per-sample audio path (voices, effects, tape, plate) and its tables now run from RAM, as in VIRGO. From the flash it shared the XIP cache with the piano recordings, and dense piano polyphony could overrun the audio deadline. At the extremes of the velocity range the piano decodes only the layer it plays. The sound is bit-identical to Lab 5 in FRIPP, ENO, RILEY and RADIGUE.
* **STOCKHAUSEN in fixed point.** The modal resonator used float arithmetic, which the FM-1 build performs in software (about 60 library calls per voice per sample), and four held notes overran the audio deadline, heard as crackle and distortion. It now uses Q30 integer rotations. Excitation is limited by the energy already in the body, so dense Wi-Fi traffic or a long Ring no longer drives the modes into the output stage. The old instantaneous compressor that intermodulated the modes is removed.
* **Keyboard HOLD.** Hold HOME for 1 second. The keys held at that moment and every note played afterwards keep sounding until HOME is held again for 1 second. A key still held at release keeps its note until lifted. Notes are latched by pitch, so octave changes are safe.
* **Arpeggio.** In ENO, RILEY and RADIGUE, adding or lifting a note no longer restarts the pattern. FRIPP is unchanged.

Install the firmware from the offline editor. ENO Piano and Bright play recorded hammer attacks in six registers and two velocity layers. The optional **Install ENO piano sustain bank** button extends those recordings from 1.78 to 4.44 seconds at their original key. Both versions support reverse, the sustain pedal and the existing envelope, soundboard and damper controls. The simulator loads the extended version automatically.

The extension occupies 279,316 bytes of the shared 276 KiB sample area. Installation runs separately after the firmware update. An existing GRANA or VIRGO bank is preserved and ENO uses the internal recordings. An interrupted transfer can be repeated. The complete bank is checked before playback.

Piano audio adapted from **Salamander Grand Piano v3** by Alexander Holm, CC BY 3.0. Source: https://github.com/sfzinstruments/SalamanderGrandPiano/tree/3382bf9496bba2486f5ab0de55a264d1dfc38404 . Twelve recordings were trimmed, mixed to mono, resampled to 16 kHz and block-encoded for the FM-1. The license is included in assets/eno/LICENSE in the source archive.
