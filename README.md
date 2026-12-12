# Mariotronics for M-VAVE FM-1

Mariotronics turns the FM-1 into a playable guitar and tape-delay instrument inspired by Frippertronics. On power-up, the MTXT logo sits inside the left reel while a yellow cursor makes two passes around the feedback loop. The lowercase italic *mariotronics* title fades in beneath it. Two animated Revox A77s show the tape moving between the record and playback heads.

**1.24.** Three more FRIPP voices (Reverse, Dry, Bite); SEQ opens the tape pages (hold it to reverse the tape); LEVELS on HOME (instrument, plate, USB input, off-tape echo); ERASE ALL on a stopped tape leaves it stopped and empty. FRIPP's Sing and Hollow are unchanged.

**1.23.** Five STOCKHAUSEN voices (Field, Tam-tam, Bells, Studie II, Wood); a GUITAR page for FRIPP (drift, settle, pitch bend, modulation wheel); Tape Character 2 (bass loss, head bump, hiss, dropouts); a band-pass filter; balanced engine levels; ERASE ALL keeps recording. FRIPP is unchanged.

**1.22.** SAMPLED, an ENO voice that plays your own samples (a Rhodes, for instance), with the sample bank saved and loaded from the editor; TOUCH (velocity to tone and level, tremolo) in every engine; a six-slot modulation matrix that takes in LFO 2 and the Wi-Fi routes; MIDI pitch bend; the sustain pedal on every ENO voice; a stronger phaser; lighter audio rendering; PLAY's green LED. FRIPP is unchanged. See the [release notes](RELEASE-NOTES.md).

## Try it

[Download the standalone editor and emulator (ZIP)](https://raw.githubusercontent.com/mongio/Mariotronics-FM1/main/downloads/Mariotronics_FM1_1_24.zip). Extract the ZIP, open **Mariotronics_1_24.html** in desktop Chrome or Edge and click **POWER ON** in the display. The emulator works offline. Hold REC for 1.2 seconds to erase the tape (a moving tape keeps recording; a stopped one stays stopped). Powering off clears the tape in RAM.

## Install on FM-1

Connect one powered FM-1 with a USB data cable. Open the downloaded editor, select **Install Mariotronics**, and grant MIDI SysEx access. Installation replaces the existing firmware. Back up your presets first with **Export preset bank**. Leave power and USB connected until the editor reports **FM-1_894**.

[Download the firmware package](https://github.com/mongio/Mariotronics-FM1/raw/refs/heads/main/downloads/mariotronics-1.24.fwsc).

## Play

- **EDIT** opens Instrument and selects the voice for the current algorithm.
- **LFO** sets vibrato rate, depth, delay and rise. Press again for the modulation MATRIX (six routings), MATRIX LFO and the Wi-Fi source; in FRIPP for LFO 2, the Wi-Fi source and its two routes. **ENV** twice opens TOUCH: velocity to tone and level, tremolo and its rate. **ARP** alternates two held notes with a 3+3+2 accent; in ENO, RILEY and RADIGUE press ARP again for ARP FEEL (swing, accent, human, repeat).
- Hold **HOME** for one second for keyboard HOLD. On KEYS, Hold Key chooses RESTART or RELEASE for a held note pressed again.
- **REC** records and overdubs. **SEQ** toggles reverse on a recorded loop. **REC** holds or resumes overdubbing on a recorded loop. HOME K1 sets Tape Delay. ALGORITHM selects FRIPP, ENO, RILEY, RADIGUE or STOCKHAUSEN. RILEY layers sustained Organ or Reed voices through the shared tape feedback loop and displays the vintage decks. ENO shows a moving signal diagram.
- **FX** opens compression, fuzz, wah, amplifier, filter (low-, high- or band-pass), ENSEMBLE (ensemble, chorus, phaser, flanger) and stereo plate. Ensemble and filter can run before (PRE) or after (POST) the tape. The plate follows the tape return, so its tail stays out of the recording.
- **SEQ** opens the tape: Tape Speed, Tape Character, Tape Character 2 (bass loss, head bump, hiss, dropouts), Off-Tape monitor and Erase Head. Hold SEQ to reverse the tape.
- **GLO** opens EXT. SIGNAL (sound from USB), then MIDI (version and CPU load), BLE MIDI and Keys. **HOME** twice opens LEVELS: instrument, plate, USB input and off-tape echo. **SELECT** walks every page in the order of the buttons. The editor includes the CC assignments and transport instructions.

[Build instructions](MARIOTRONICS.md) · [License](LICENSE) · [Third-party credits](LICENSING.md)

**Off-Tape Monitor.** Press GLO until OFF-TAPE appears. K1 sets the level (0–100%, default 25%); Time sets how late the first head reads the newly written tape (20–180 ms) in REC and DUB. Its level affects the monitor mix feeding the final plate.

**Panel lights.** GLO cycles through TAPE CHARACTER, TAPE SPEED, ERASE HEAD, OFF-TAPE, EXT. SIGNAL, MIDI, BLE MIDI and KEYS. On KEYS, K1 selects OFF, HALF or FULL idle key backlight (default FULL). A held key lights at peak brightness. REC flashes while recording or overdubbing. PLAY stays lit while the tape moves.

**Presets.** Turn PRESETS to recall P01–P64. Each group of eight combines Singing, Hollow, Velvet, Glass, Fuzz, Reed, Copper and Wire with a different tape and articulation setup: Tape, Swell, Dusk, Echo, Bloom, Pulse, Mist or Drift. Press SAVE to open SAVE. K1 moves the cursor, K2 edits the character, K3 generates a tape-inspired name, and K4 left erases a character. K4 right selects Delete Preset. Turn PRESETS to choose the destination. Press SAVE to commit or HOME to cancel. Tap SEQ to toggle forward/reverse playback and show the decks. Tap REC during overdub for HOLD. MIDI Program Change 0–63 recalls the same slots. Presets store instrument voice, articulation, scale, effects, tape controls and arpeggiator settings. Recorded audio and global controls are separate. The FM-1 stores edits in flash and the editor stores its own bank in the browser. Startup recalls P01.

**Tape Character.** From HOME, press GLO once. K1 HF LOSS darkens each feedback pass, K2 SAT softens record peaks, K3 WOW and K4 FLUTTER modulate long-head playback (including HOLD and reverse). Global settings are saved after adjustment. The defaults 32/0/0/0 reproduce the previous tape response.

Press SEL twice for a six-string fretboard in standard tuning. K1 selects the scale and K2 its root. Gold dots mark the tonic at every octave. Press EDIT repeatedly to move from the voice scope (INSTRUMENT) to the active voice controls. In FRIPP, EDIT then opens GUITAR: Drift (every note slightly off pitch, a little differently each time), Settle, pitch bend range and modulation wheel depth. STOCKHAUSEN's INSTRUMENT chooses Field, Tam-tam, Bells, Studie II or Wood, then TIMBRE and RING MOD. In ENO, EDIT then opens MOTION (body response for the piano and SAMPLED, shimmer for the glass voices, chorus for the choir), Note FX (note direction, tone, damping and Pedal) and Second Head. Outside FRIPP, SEL's PHRASING page sets glissando, glide time, pitch bend range and Glide (LEGATO or ALWAYS). ENO and RILEY ARP K1 selects Off, Climb, Fold, Phase or Orbit. Play a single note for a generated figure or hold a chord to sequence its notes. ENO uses wide intervals and adds alternating step lengths in Phase and Orbit. RILEY uses shorter modal intervals and an even pulse. RADIGUE layers slowly beating oscillators over the same tape. Its four drone voices are Beating, Sub, Veil and Fifth. EDIT controls Beat and Color.

**Pre-tape tone controls.** FX cycles through Comp, Fuzz, Wah, Amp, Filter, Ensemble and Plate. Filter offers Off, LP and HP, cutoff 40 Hz to 16 kHz, resonance and mix. Neutral by default, recalled per preset and per live engine.

In FRIPP, press ARP twice to reach ARP PICK. Wait delays the first pick and Rise fades in the phrase (0–1000 ms each). Legato connects each pair with one pick. Semi sets the second note 0–24 semitones above a single held key, snapped to the selected scale. Hold two keys for your own interval. SEL TOUCH shapes manual playing with glide, glide time, pick attack and slide curve. Press SEL again for scales.

EDIT shows a triggered pre-effects voice scope. TAPE CHARACTER shows output VU and peak after plate and master. HOME keeps the tape display. FRIPP ARP opens the interval view; press ARP again for ARP PICK. K1 on the ARP rate page switches picking on or off. The startup animation shows the mariotronics wordmark.

In 1.5, EDIT adds Rhodes and Bowed Glass to ENO, and Reed Organ and Harmonium Drone to RILEY. ENO acoustic and bright pianos use two velocity layers rendered from coupled stiff strings and hammer contact. GLO has cream vintage meter faces. Moving HOME K1 during internal tape playback bends the return. From HOME turn SELECT left once to reach ERASE. K1 ALL keeps the 1.2-second whole-tape erase. For RANGE arm K2, then hold REC over the moving tape and release to disarm.

**Tape Speed.** On the second GLOBAL page, K1 changes the transport speed. K2 selects STEP (4.75, 9.5, 19 and 38 cm/s) or VAR for fine adjustment. At 9.5 cm/s a loop recorded at 19 cm/s plays an octave lower and lasts twice as long. The live instrument keeps its tuning.

## Version 1.24

FRIPP gets Reverse, Dry and Bite; SEQ holds the tape pages (hold it to reverse); HOME twice opens LEVELS; ERASE ALL on a stopped tape leaves it stopped, with the PLAY light dark. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.23

STOCKHAUSEN has five voices; FRIPP gets GUITAR (drift, settle, pitch bend and modulation wheel); Tape Character 2; a band-pass filter; ENO, RILEY, RADIGUE and STOCKHAUSEN brought near FRIPP's level; ERASE ALL keeps recording and RANGE stays armed; the PLAY light is dark on an empty tape; EDIT starts on INSTRUMENT in every engine. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.22

SAMPLED plays the sample bank you load from the editor (Save bank / Load bank keep it in a file), while PIANO keeps the firmware's piano; TOUCH on ENV; a six-slot MATRIX in every engine but FRIPP with LFO 2 and the Wi-Fi routes inside; MIDI pitch bend and Glide on PHRASING; the Pedal holds every ENO voice; no EQ; a stronger phaser; the audio code avoids the hardware divider. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.21

EXT. SIGNAL brings a phone, a computer or a USB microphone into the tape loop and the effects; SELECT follows the buttons; the Rhodes and the Choir are rebuilt; MATRIX works in every engine but FRIPP; Wi-Fi can play notes on the scale. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.20

Stability fixes (Wi-Fi, global saves), a CPU meter on the MIDI page, a new Rhodes and the dark pads Abyss, Nocturne and Umbra, the RADIGUE MATRIX, PRE/POST for ensemble, EQ and filter, OFF-TAPE in GLO, and factory programs for every engine. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.19

Every page has four controls. ENO Glass, Choir, Sampled and Bowed Glass add Octave and Sympathetic; RILEY adds Percussion and Leslie; RADIGUE adds Sub and Drift; STOCKHAUSEN adds a RING MOD page. LFO 2 and the ENSEMBLE page animate pads. The editor's Piano samples page sets each of the twelve piano recordings to Factory, Sustain or your own file. Details in [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Version 1.18

ENO Acoustic and Bright Piano combine a velocity-layered hammer strike with two coupled fractional-delay strings and a shared resonant soundboard. MIDI CC64 operates the sustain pedal. In EDIT, adjust Hammer, Body, Damper and Resonance. The three new ENO pads follow Bowed Glass in the voice menu. Each has four live controls in EDIT. GLO now includes Erase Head after Tape Speed.
