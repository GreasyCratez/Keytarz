# Keytarz 0.1.0: accuracy

"Original" is what the sources say about the instrument this one is modelled on (m manual, p photo, k widely known, o our reading).
Measured by `tests/probe.cpp` (test name) through `tools/probe.py`. No original hardware was available for comparison. "EX" = the rack version's manual, "P8" = the keyboard version's
manual. "match" is used only where a figure or a behaviour was measured here against what a source states.

| Control / behaviour | Source | Original | Ours | How measured | Verdict |
|---|---|---|---|---|---|
| Parameter numbers 11-84 and ranges | EX p.39, p | 47 sound parameters | same numbers, order, ranges | panel.py table read against the page, no test | near (checked by eye) |
| MIDI parameters 86-88 | m, p | channel, program change, clock | MPC does it; clock is on SEQ | - | left out |
| Octave LOW/MID/HIGH | m | three octaves | A: 220.00 / 440.00 / 880.00 Hz | probe measure | match |
| Wave square: footage levels | m p.14 | equal | 1.000 / 1.000 / 1.000 / 0.999 | footage | match |
| Wave saw: footage levels | m p.13-15 | 16' loudest, 2' softest, 16' about 3 x 4' | 1, 0.52, 0.30, 0.16 (16' = 3.3 x 4') | footage | near |
| Footage phase | k (one divider chain) | locked, staircase | difference 0.000000, 15 of 15 steps down | footage | match |
| Footages on/off | m | switches | switches | footage | match |
| Aliasing | - | hardware has none | -85 dB below the strongest partial at C7 (under 16 kHz) | aliasing | near |
| DCO level | m | 0-31, sets envelope peak | 0-31, linear | programs | near (law is o) |
| Whole / Double | m p.15 | 8 / 4 voices, DCO2 only in Double | same | voices | match |
| DCO2 interval | m | 0-12 semitones | 0-12 (7 = 659.25 Hz) | detune | match |
| DCO2 detune | m | 0-3, up to -20 cents | 0, -7, -13, -20 cents | detune | near (steps are o) |
| Noise level | m | 0-15, shaped by DEG3 | same | stress, programs | near |
| Cutoff 0-99 | m | one filter for all | one filter, 30 Hz to about 19 kHz, 24 dB/oct | filter (4k to 8k: -26 dB) | near |
| Resonance 0-15 | m p.17 | "wah", no oscillation stated | peak -1 / +7 / +24 dB at 0 / 8 / 15, silent input stays silent | filter | near (o) |
| Keyboard track | m p.17 | Off / Half / Full, follows the highest note | 0.00 / 1.01 / 2.00 octaves over 2 octaves of keys | probe measure (resonant peak of noise) | near (Half = half is our reading) |
| EG intensity / polarity | m p.18 | 0 = polarity no effect; inverted sweeps down | 1.40 octaves at 3, 3.29 at 7 (7 octaves at 15 by design, past what could be measured); polarity by code | probe measure | near (depth is o) |
| Trigger Single / Multi | m p.18 | single restarts only after all keys up | same, in Poly and in Chord Memory | triggers, R4 | match |
| DEG shape | m p.19 | attack, decay, break point, slope, sustain, release | same six stages, straight lines | envelopes | near (curve shape is o) |
| DEG times | EX p.18: DECAY 31, break point 30 / 29 / 25 / 20 takes about 0.5 / 1.2 / 3 / 5 s | those four | 0.49 / 0.98 / 2.95 / 5.40 s | probe measure | near (29 is 18 % short) |
| DEG speeds below 31 | none | unknown | full swing 2 ms (0), 0.02 (8), 0.2 (16), 2.0 (24), 15.1 s (31) | envelopes | unknown: our curve |
| Slope up and down | m | BP above or below sustain | both, same rate | envelopes | match |
| DEG in Whole mode | m p.19 | DEG1 only | DEG1 only | not measured (read in the code); voices counts 8 | near |
| MG frequency | m p.21 | 0-15 | 0.20 Hz (0), 2.37 Hz (8), 20.00 Hz (15) | probe measure | near (values are o) |
| MG delay | EX p.19 | delays vibrato and wah, also what the joystick adds; not restarted while keys are held | 0-4 s; holds back the MG, wheel and pressure; 0 = at once | R4, R5 (regressions) | near (seconds are o) |
| MG to DCO / VCF | m | 0-15 | DCO 15 = -2.01 / +2.01 semitones; VCF up to 2.5 octaves (by code, not measured) | probe measure | near (depth is o) |
| Chorus on/off | m, k | analog stereo chorus | 0.6 Hz, 7.2 +-2.4 ms, opposite sides | chorus (period 1.67 s) | near (rate, depth are o) |
| Joystick | m, p | bend, up DCO mod, down VCF mod | MPC bend, mod wheel, pressure/CC2; picture only | - | differs |
| Bend range | m | 0-12 | 12 = 12.00 semitones, 2 = 2.00; default 2 | probe measure | match |
| Tune | m | +-50 cents | -50.0 / +50.0 cents | probe measure | match |
| Voice stealing | m p.28 | oldest cancelled | oldest, 3 ms fade; no note left hanging when the keys go up during the fade | voices (step x0.89), R1, R2 | match |
| Poly / Chord Memory / Hold | P8 p.28-29 | hold chord, press Chord Memory; Hold belongs to Poly | same: Chord Memory switches Hold off, Hold switches to Poly; pedal works in both | chordMemory, R3 | match |
| Sequencer | P8 p.29-31 | step time, 16ths, 256 events, tie, rest | same | sequencer (5 steps / 6 events, 256 capacity) | match |
| Correcting a step | P8 p.30 | START/STOP while writing steps back one | same | R9 | match |
| Sequencer Write on a full sequence | m unclear | ? | appends; CLEAR erases | sequencer | near (o) |
| Clock | m p.22 | internal (Speed) or external | Speed (40-240 BPM) or MPC transport | sequencer (2401/2401 steps; 0 of 4000 blocks off) | near |
| Number keys | P8, p | 8 teal keys; program or parameter by the PROG/PARA key | 8 teal keys in one row, PROG/PARA beside them; two presses | R10 | near (one row, not the block; no Bank Hold) |
| PROG/PARA on the MPC | - | - | the plugin changes the program and reports each value (48 a block), as the house preset report does | R10 in the probe only | unknown on hardware: the MPC's preset menu name may not follow |
| Tune slider | p | on the front panel | on the SEQ page only (page 1's 16 Q-Links are full) | - | differs |
| Down / Up, display | m, p | edit the selected number | same; value also shown in the table | not measured (read in the code) | near |
| Write (program memory) | m | stores a program | MPC saves projects and presets; WRITE records the sequence | - | differs |
| Programs 11-88 | m | 64 | 64, own names, own sounds | programs | differs (not factory sounds) |
| DCO2 in Whole mode | P8 | does nothing | does nothing; marked "off" on page 1, DCO II and DEG 2 | voices (8 voices with 10 keys), previews | near |
| Keyboard, strap, batteries | p | built in | MPC pads and keys | - | left out |
| Delay, mod knobs, drift, velocity, spread, drive, hiss, smooth | - | not on the original | added on FX, neutral by default | programs | differs |
