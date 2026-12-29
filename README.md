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

Features
- Stereo input stage with trim
- Valve-style input and output coloration
- Tape record saturation and compression
- Continuous circular tape buffer
- Fixed historical head geometry
- Head 1 / Head 2 / Head 3 selectors and combinations
- Wow and flutter transport modulation
- Tape age degradation and hiss
- Analog-style feedback re-recording through the tape path
- Stable bypass with tail continuity
- Input/output meters
- Tape transport visualization

Historical model notes
- The plugin uses fixed calibrated head positions derived from early multi-head tape echo geometry.
- Exact historical spacing is not fully specified in the request, so the head timings are implemented as estimated values and clearly marked in code as estimated.
- The architecture references the historical two-input era design in the modeling approach and documentation, while remaining a modern stereo plugin.
- Tape erasure behavior is represented in the historical model description as occurring via a permanent magnet on the tape tension mechanism.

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
| OUTPUT | OUTPUT | knob | -24..24 | 0 | dB | Output trim |
| BYPASS | BYPASS | toggle | 0..1 | 0 | bool | Bypass |

Factory presets
- Dry Studio Echo
- Classic Two-Head Pattern
- Valve Warm Repeat
- Worn Machine
- Three-Head Texture

Notes
- No delay-time control is exposed.
- Head timing is fixed by tape geometry and sample rate.
- All continuous parameters are smoothed to avoid zipper noise.
