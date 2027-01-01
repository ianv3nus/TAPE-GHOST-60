PROJECT TAPE GHOST 60

Stereo Multi-Head Tape Echo effect for Windows VST3.

Overview
- Original stereo tape echo inspired by early valve-era British tape delay machines.
- Continuous circular stereo tape transport.
- One record head and three fixed playback heads.
- Valve-style input/output coloration.
- Tape saturation, compression, hiss, wow, flutter, drift, and feedback degradation.
- Click-free bypass with state preservation.
- Vintage late-1950s panel UI with meters and transport visualization.

Plugin format
- VST3 effect
- Stereo input / stereo output
- Real-time safe processing

Installation
1. Build or install the supplied Windows VST3 package.
2. If using a ready-made installer, run the included installer for your operating system.
3. If copying manually, place the VST3 bundle in the standard Windows VST3 folder:
   - C:\Program Files\Common Files\VST3
4. Rescan plugins in your DAW.

Engine (Mk I oriented)
- Linked stereo tape paths with separate left/right record buffers and subtle cross-channel feedback.
- Valve stages with unity small-signal gain and 10 Hz AC coupling to prevent DC build-up.
- Band-limited replay inside the feedback loop, so each repeat gets darker.
- Enabled playback heads combine in parallel; their sum is normalized by the number of enabled heads to avoid sudden level jumps.
- Treble saturates first (record pre-emphasis and exact inverse), low head bump, loop-joint dip.
  VALVE 6BR8 drives the record valve harder.
- Low-level playback/electronics noise is added after the heads; wow, flutter and drift scale with head distance.
- SUSTAIN self-oscillates near the top of its travel.

Interface
- Open carrying case with triangular tape path, erase magnet on the tension arm, four heads.
- COLOUR menu: Auto, 1958 gold, 1959 blue, 1959 worn gold, 1960 petrol blue (piano keys),
  1960 blue with pointer knobs (toggles), late copper. Saved with the session.
- Auto follows VALVE 6BR8: off = 1958 gold, on = 1959 blue. This pairing is a design choice,
  not history: the original units carried 2x ECC83 and 1x 6BR8 together.
- Rotary EFFECTS selector picks one head; the key and toggle schemes allow combinations.
- Lower strip: controls the original unit did not have.
- Own name and emblem; no third-party brand names or logos.

Open items
- The current code uses provisional 66.67 / 133.33 / 200 ms head positions (1 / 2 / 3 inches at
  an assumed 15 ips). These are engineering estimates, not verified factory measurements.
- Treble loss and saturation have not been calibrated against a verified reference recording.
- The layout follows user-supplied photos; dimensions are approximate.

Parameter reference
| Name | ID | Type | Range | Default | Unit | Label |
|---|---|---:|---|---:|---|---|
| INPUT | INPUT | knob | -24..24 | 0 | dB | Input drive |
| ECHO | ECHO | knob | 0..100 | 35 | % | Echo return |
| SUSTAIN | SUSTAIN | knob | 0..100 | 28 | % | Regeneration |
| HEAD 1 | HEAD 1 | toggle | 0..1 | 1 | bool | Playback head 1 |
| HEAD 2 | HEAD 2 | toggle | 0..1 | 0 | bool | Playback head 2 |
| HEAD 3 | HEAD 3 | toggle | 0..1 | 0 | bool | Playback head 3 |
| TAPE AGE | TAPE AGE | knob | 0..100 | 18 | % | Tape wear |
| WOW | WOW | knob | 0..100 | 12 | % | Slow modulation |
| FLUTTER | FLUTTER | knob | 0..100 | 8 | % | Fast modulation |
| HEAD 1 TIME | HEAD 1 TIME | knob | 25..1200 | 66.67 | ms | Head 1 delay |
| HEAD 2 TIME | HEAD 2 TIME | knob | 25..1200 | 133.33 | ms | Head 2 delay |
| HEAD 3 TIME | HEAD 3 TIME | knob | 25..1200 | 200 | ms | Head 3 delay |
| TAPE SPEED | TAPE SPEED | knob | 0.5..2.0 | 1.0 | × | Tape transport speed |
| TEMPO SYNC | TEMPO SYNC | toggle | 0..1 | 0 | bool | Sync head times to DAW tempo |
| VALVE 6BR8 | VALVE 6BR8 | toggle | 0..1 | 0 | bool | 6BR8 voicing (off = ECC83/12AX7) |
| OUTPUT | OUTPUT | knob | -24..24 | 0 | dB | Output trim |
| BYPASS | BYPASS | toggle | 0..1 | 0 | bool | Bypass |

Factory presets
- Dry Studio Echo
- Classic Two-Head Pattern
- Valve Warm Repeat
- Worn Machine
- Three-Head Texture

Notes
- Head timing is adjustable; TEMPO SYNC optionally scales all three times from the host BPM.
- Tape speed changes the effective head delay and creates a smoothed pitch glide while the transport control moves.
- The feedback path is injected once at the record head; zero SUSTAIN means zero regeneration.
- The output stage uses a soft analogue-style ceiling to prevent uncontrolled digital overs while retaining saturation inside the tape/feedback path.
- Gain conversion is performed outside the per-sample loop; the circular delay buffer uses power-of-two indexing.
- All continuous parameters are smoothed to avoid zipper noise.
