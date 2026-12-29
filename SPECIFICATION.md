# PROJECT TAPE GHOST 60 — Specification

_An original stereo multi-head tape echo inspired by the earliest valve-era British tape delay machines._

**Type:** Stereo Multi-Head Tape Echo (effect)

## Original Requirement
# PROJECT: TAPE GHOST 60
## AI Audio Plugin Development — First Generation Tape Echo

Create a completely original stereo VST3 tape echo plugin inspired by the architecture and sonic behavior of the earliest Watkins Copicat valve tape echo units (circa 1958–1961).

This is a new independent project. Do not reuse code from other existing projects.

### 1. HISTORICAL ARCHITECTURE

Model the original tape echo architecture:

- Continuous magnetic tape loop.
- One recording head.
- Three independent playback heads.
- Physically spaced playback heads.
- Original-style rotary head selection.
- Two-input architecture as historical reference.
- Tape erasure using a permanent magnet on the tape tension mechanism.
- Valve-based recording and playback electronics.

Do not copy the Watkins brand name, logo, or original commercial product graphics.

### 2. AUDIO ENGINE

Build a genuine tape echo simulation, not a conventional digital delay with added noise.

Implement:

- Continuous circular tape buffer.
- Three playback positions based on physical head spacing.
- Tape-speed-dependent delay times.
- Magnetic recording saturation.
- Progressive tape compression.
- Frequency response degradation on repeated recordings.
- Analog-style feedback.
- Tape hiss.
- Wow and flutter.
- Slight mechanical instability.
- Independent recording and playback coloration.

The feedback path must pass through the simulated tape recording and playback stages on every repetition.

### 3. CONTROLS

Provide the following parameters:

- INPUT
- ECHO
- SUSTAIN
- HEAD 1
- HEAD 2
- HEAD 3
- TAPE AGE
- WOW
- FLUTTER
- OUTPUT
- BYPASS

Head selection must reproduce the original multi-head architecture. Support individual heads and combinations where technically appropriate.

Do not invent historical specifications or delay times. Use documented physical geometry and calibrated tape speed where available. Mark estimated parameters clearly.

### 4. SOUND CHARACTER

The target is an early British valve tape echo:

- Warm valve coloration.
- Organic magnetic saturation.
- Soft high-frequency degradation.
- Slightly unstable tape movement.
- Naturally decaying repetitions.
- Distinctive multi-head rhythmic patterns.

Avoid modern pristine digital delay characteristics.

### 5. GRAPHICAL INTERFACE

Design an original vintage hardware-inspired interface.

Use:

- Warm cream and aged gold colors.
- Dark brown or black control panel.
- Vintage rotary knobs.
- Three clearly identified playback head selectors.
- Tape transport visualization.
- Input and output level meters.

The interface should feel like a physical late-1950s studio device.

### 6. TECHNICAL REQUIREMENTS

- Native VST3 plugin.
- Windows 64-bit.
- Stereo audio input and output.
- Real-time DSP.
- No memory allocation in the audio processing callback.
- No blocking operations in the audio thread.
- Proper parameter automation.
- Preset saving and restoration.
- Stable bypass.
- Support 44.1 kHz and 48 kHz initially.

### 7. DEVELOPMENT PHASES

Work incrementally.

PHASE 1: Generate the plugin project and verify successful compilation.

PHASE 2: Implement the tape buffer and three physical playback heads.

PHASE 3: Implement magnetic saturation, tape degradation and feedback.

PHASE 4: Implement wow, flutter and tape noise.

PHASE 5: Build the graphical interface.

PHASE 6: Validate audio behavior, automation, CPU usage and stability.

Do not implement all phases simultaneously.

After each phase, report:
- Files created or modified.
- Features implemented.
- Compilation results.
- Tests performed.
- Known limitations.
- Next recommended step.

Do not claim that a feature is implemented unless it has been tested.

The priority is authentic tape echo behavior, stable real-time processing and sound quality.

## Overview
TAPE GHOST 60 is a true-stereo, original tape echo effect built to model the behavior of a first-generation valve tape echo machine using a continuous tape loop, one record head, and three physically spaced playback heads. The design emphasizes authentic tape mechanics: repeat generation passes through record/playback coloration, saturation, compression, head-dependent frequency loss, hiss, wow, flutter, and slight transport instability on every regeneration. Head selection supports single-head and multi-head combinations to recreate the characteristic rhythmic patterns of early multi-head tape echoes. The sound is intentionally subtle and historically grounded by default, with fixed calibrated head geometry rather than a modern delay-time range.

## I/O
- Audio: 2 in / 2 out
- MIDI in: No · MIDI out: No · Sidechain: No

## Signal Flow
1. Stereo input stage and gain trim
2. Valve-style input coloration / pre-emphasis
3. Record path saturation and progressive tape compression
4. Continuous circular tape write into stereo tape buffer
5. Mechanical modulation generation: wow, flutter, slow drift, and micro-instability
6. Three fixed physical playback heads with head-specific EQ and timing
7. Head selection and combination mix routing
8. Feedback send through simulated tape record/playback stages
9. Tape age-dependent loss, hiss, and repeated-record degradation
10. Output coloration / de-emphasis
11. Output level trim
12. Stereo output

## DSP Modules
### Stereo tape transport buffer
**Algorithm:** Circular delay-line tape transport with fixed physical head positions

Implement a continuous stereo circular buffer large enough to cover the longest fixed historical head spacing at 48 kHz with safety margin; no runtime allocation. Use write pointer advance one sample per frame and read pointers offset by calibrated head distances derived from fixed tape speed and physical spacing. Use separate but linked stereo tape state to support true stereo path emulation. Denormals must be prevented with flush-to-zero / tiny DC bias. Buffer size must be compile-time configured or allocated in prepareToPlay only.

### Historical head geometry
**Algorithm:** Fixed multi-head time geometry; provisional offsets are estimated until primary-source dimensions are found

Use three fixed playback positions for the early Watkins Copicat Mk I reference. Public historical material confirms the endless tape loop, one record head, three playback heads and selectable delay lengths, but does not provide verified Mk I motor speed or measured head-to-head distances. A technical article in *Electronics & Music Maker* (May 1983, p.33) describes the WEM Copicat as using a 15-inch tape loop and three replay heads at approximately 1-inch intervals. The available public evidence does not specify the original first-generation motor speed or the exact record-to-first-playback-head offset. The current source-informed reconstruction therefore uses 1-inch, 2-inch and 3-inch nominal offsets and a 15 ips nominal transport reference, yielding 66.67, 133.33 and 200.00 ms. The 1-inch spacing is source-reported; 15 ips and the first-head origin are engineering assumptions, not factory-verified specifications. Do not expose delay-time controls. Replace the estimates only if a primary-source service drawing or physical measurement becomes available. All head times remain fixed apart from wow/flutter modulation; no user range control. Head selection must allow head 1, head 2, head 3, and sensible combinations (e.g. 1+2, 1+3, 2+3, 1+2+3).

### Valve input/output coloration
**Algorithm:** Soft-clip nonlinearity with asymmetrical transfer and gentle harmonic enrichment

Model valve-era electronics with a smooth asymmetrical waveshaper: y = a*x + b*x^2 + c*x^3, or tanh-based approximation with asymmetric bias, applied separately to input and output stages. Include level-dependent saturation, gentle low-order harmonic generation, and a mild high-frequency rolloff. Smooth all gain-related parameter changes with one-pole or TPT smoothing over 10-50 ms.

### Tape record saturation and compression
**Algorithm:** Level-dependent magnetic saturation with soft knee and dynamic compression

Apply nonlinear tape record compression before writing into the tape buffer. Use a soft-knee curve such as y = x / (1 + k*|x|) combined with mild program-dependent gain reduction to emulate magnetic headroom limitations. Compression must increase with SUSTAIN/feedback level and be subtle by default. Include separate pre-emphasis and saturation for the record path to preserve authentic brightening before rolloff.

### Playback head EQ and degradation
**Algorithm:** Fixed head-specific bandlimiting and loss filters

Each playback head receives its own fixed coloration: head-dependent low-pass attenuation, mild head bump / resonant low-mid contour if appropriate, and progressive high-frequency loss as tape age and repeat count increase. Use stable IIR filters or biquad shelving/low-pass sections with coefficient smoothing. Repeated passes should dull the repeats without sounding like a modern digital low-pass sweep.

### Feedback regeneration loop
**Algorithm:** Closed-loop feedback through record and playback simulation

Feedback must re-enter the tape path and be re-recorded through saturation, compression, degradation, and playback coloration on every repeat. Do not implement feedback as a plain digital delay feedback gain into a dry buffer. The ECHO control sets echo return level; SUSTAIN governs regeneration level and long-term decay structure. Clamp feedback to prevent runaway oscillation and provide stable decay at maximum historical settings.

### Wow and flutter generator
**Algorithm:** Composite LFO-based transport perturbation with low-frequency drift and high-frequency modulation

Generate tape-speed modulation by summing a very slow random-walk drift, a wow LFO in the sub-1 Hz region, and a flutter component in the 4-12 Hz region. Apply to read positions using smooth fractional-delay interpolation. WOW and FLUTTER controls should independently scale their respective modulation depths. Modulation depth must be subtle by default, historically plausible, and free of zipper noise. Use Hermite or 4-point interpolation for fractional delay reads.

### Tape hiss and noise floor
**Algorithm:** Shaped noise generator with level-dependent contribution

Add low-level analog tape hiss and electronics noise after the playback heads and/or in the feedback path as appropriate. Use a filtered white-noise or pinkish-noise source with no RNG allocation in audio thread. Noise should be subtle and authentic by default, increasing slightly with tape age and repeated regeneration. Noise generation must be deterministic or thread-safe and not block.

### True stereo tape path
**Algorithm:** Dual-channel coupled transport with subtle cross-channel interaction

Process left and right channels through separate but time-linked tape read/write paths to preserve stereo image while maintaining a believable shared transport. Include mild cross-feed/bleed between channels to emulate a physical stereo tape machine without collapsing to mono. Preserve stereo width in direct signal, but make echoes feel mechanically tied to the same tape loop.

### Stable bypass and dry/wet routing
**Algorithm:** Click-free bypass crossfade with state preservation

Implement bypass using ramped crossfades and internal state freezing/transport continuity so enabling/disabling does not click or reset the echo tail abruptly. Maintain parameter state and feedback history through bypass. Ensure bypass is stable under automation and does not block the audio thread.

## Parameters
| Name | ID | Type | Range | Default | Description |
|---|---|---|---|---|---|
| INPUT | `INPUT` | knob | -24 – 24 dB | 0 | Input drive into the valve-style record path; raises or lowers saturation into the tape stage. |
| ECHO | `ECHO` | knob | 0 – 100 % | 35 | Sets the level of the echo return relative to the dry signal and influences audible repeat prominence. |
| SUSTAIN | `SUSTAIN` | knob | 0 – 100 % | 28 | Controls regeneration amount and the strength of the feedback loop through the tape simulation. |
| HEAD 1 | `HEAD 1` | toggle | 0 – 1  | 1 | Enables the first fixed playback head. |
| HEAD 2 | `HEAD 2` | toggle | 0 – 1  | 0 | Enables the second fixed playback head. |
| HEAD 3 | `HEAD 3` | toggle | 0 – 1  | 0 | Enables the third fixed playback head. |
| TAPE AGE | `TAPE AGE` | knob | 0 – 100 % | 18 | Increases tape wear, high-frequency loss, compression, hiss, and degradation on repeated passes. |
| WOW | `WOW` | knob | 0 – 100 % | 12 | Controls slow tape-speed modulation and low-frequency transport drift. |
| FLUTTER | `FLUTTER` | knob | 0 – 100 % | 8 | Controls faster capstan irregularity and high-rate tape speed variation. |
| TAPE SPEED | `TAPE SPEED` | knob | 0.5× – 2.0× | 1.0× | Variable playback transport speed; smoothly changes read-head rate and produces continuous Doppler pitch movement, with corresponding repeat-time change. |
| OUTPUT | `OUTPUT` | knob | -24 – 24 dB | 0 | Final output trim after tape coloration and echo summing. |
| BYPASS | `BYPASS` | toggle | 0 – 1  | 0 | Click-free effect bypass with stable state preservation. |
| VALVE 6BR8 | `VALVE 6BR8` | toggle | 0 – 1 | 0 | Selects the later 6BR8 record/oscillator-stage voicing; off selects early ECC83/12AX7 voicing. |

## UI Layout
First-series late-1950s hardware panel: dark cloth-covered case, gold faceplate, white legends, dark control details, and rotary knob hardware styling

- **Input / Output:** `INPUT`, `OUTPUT`, `BYPASS`, `VALVE 6BR8` (ECC83/12AX7 ↔ 6BR8 revision switch)
- **Echo / Feedback:** `ECHO`, `SUSTAIN`
- **Playback Heads:** `HEAD 1`, `HEAD 2`, `HEAD 3`
- **Tape Character:** `TAPE AGE`, `WOW`, `FLUTTER`

Include input and output level meters, a tape transport visualization with moving loop/head indicators, and three clearly identified head selector positions. The design should feel like a physical studio device from the late 1950s, with no modern glossy styling. Layout should accommodate stereo metering and distinct left/right visual indicators while keeping the vintage aesthetic.

## Presets
- **Dry Studio Echo:** Subtle, cleanest historical echo with low regeneration and minimal modulation.
- **Classic Two-Head Pattern:** Rhythmic multi-head setting favoring a two-head combination for distinctive early tape echo patterns.
- **Valve Warm Repeat:** More pronounced valve coloration and moderate tape saturation with smooth decay.
- **Worn Machine:** Aged tape character with more hiss, compression, and softened top end.
- **Three-Head Texture:** All heads engaged for layered, historically inspired rhythmic repeats.

## Performance
- Native VST3 effect with stereo input and stereo output, real-time processing only.
- No memory allocation in the audio callback; all buffers, tables, and noise resources must be prepared in prepareToPlay or static storage.
- No blocking operations, file I/O, locks, or GUI dependencies in the audio thread.
- Parameter automation must be sample-accurate or smoothly interpolated where appropriate; all continuous parameters require smoothing to avoid zipper noise.
- Stable bypass must preserve state and avoid clicks or tail discontinuities.
- Designed for 44.1 kHz and 48 kHz initially, with sample-rate-aware fixed head timing and buffer sizing.
- CPU usage should remain modest via efficient circular buffering, compact filters, and lightweight modulation.

## Acceptance Criteria
- [ ] The plugin is delivered as an original independent project and does not reuse code from other existing projects.
- [ ] The simulated architecture includes a continuous magnetic tape loop, one record head, and three independent playback heads.
- [ ] The playback heads are physically spaced and use original-style rotary head selection behavior.
- [ ] The historical two-input architecture is represented as a reference in the design and signal model.
- [ ] Tape erasure behavior is represented via a permanent magnet on the tape tension mechanism in the historical model description and user-facing documentation.
- [ ] Valve-based recording and playback electronics are modeled through input/output coloration and nonlinear saturation stages.
- [ ] The plugin does not copy the Watkins brand name, logo, or original commercial product graphics.
- [ ] The audio engine uses a genuine tape echo simulation rather than a conventional digital delay with added noise.
- [ ] A continuous circular tape buffer is implemented.
- [ ] Three playback positions are derived from physical head spacing.
- [ ] Delay times depend on tape speed and fixed geometry rather than a user delay control.
- [ ] Magnetic recording saturation is implemented.
- [ ] Progressive tape compression is implemented.
- [ ] Frequency response degradation on repeated recordings is implemented.
- [ ] Analog-style feedback is implemented.
- [ ] Tape hiss is implemented.
- [ ] Wow is implemented.
- [ ] Flutter is implemented.
- [ ] Slight mechanical instability is implemented.
- [ ] Independent recording coloration and playback coloration are implemented.
- [ ] The feedback path passes through the simulated tape recording and playback stages on every repetition.
- [ ] The control set includes INPUT, ECHO, SUSTAIN, HEAD 1, HEAD 2, HEAD 3, independent HEAD TIME controls, TEMPO SYNC, TAPE AGE, WOW, FLUTTER, TAPE SPEED, OUTPUT, and BYPASS.
- [ ] Head selection supports individual heads and combinations where technically appropriate.
- [ ] No undocumented or invented delay-time range control is exposed to the user.
- [ ] Historical specifications are fixed rather than adjustable, and any estimated parameters are clearly marked as estimated in the implementation documentation.
- [ ] The target sound is an early British valve tape echo with warm valve coloration, organic magnetic saturation, soft high-frequency degradation, slight tape instability, naturally decaying repetitions, and distinctive multi-head rhythmic patterns.
- [ ] The sound avoids modern pristine digital delay characteristics.
- [ ] The interface uses the earliest 1958 first-series visual reference: dark cloth-covered case, gold faceplate, white lettering, and vintage rotary controls. Later blue-faced and cream/turquoise variants are not used as the primary visual target. It must not resemble a modern glossy plugin skin.
- [ ] The interface uses vintage rotary knobs.
- [ ] The interface clearly identifies three playback head selectors.
- [ ] The interface includes a tape transport visualization.
- [ ] The interface includes input and output level meters.
- [ ] The interface feels like a physical late-1950s studio device.
- [ ] The plugin is a native VST3 effect.
- [ ] The plugin supports Windows 64-bit.
- [ ] The plugin provides stereo audio input and stereo audio output.
- [ ] The DSP runs in real time.
- [ ] No memory allocation occurs in the audio processing callback.
- [ ] No blocking operations occur in the audio thread.
- [ ] Parameter automation is supported correctly.
- [ ] Preset saving and restoration work correctly.
- [ ] Bypass is stable and click-free.
- [ ] The initial target sample rates of 44.1 kHz and 48 kHz are supported.
- [ ] Development proceeds incrementally in phases rather than implementing all phases simultaneously.
- [ ] Phase 1 produces a compilable plugin project and compilation is verified before later audio features are claimed complete.
- [ ] Phase 2 implements the tape buffer and three physical playback heads and is tested before being declared complete.
- [ ] Phase 3 implements magnetic saturation, tape degradation, and feedback and is tested before being declared complete.
- [ ] Phase 4 implements wow, flutter, and tape noise and is tested before being declared complete.
- [ ] Phase 5 builds the graphical interface and is tested before being declared complete.
- [ ] Phase 6 validates audio behavior, automation, CPU usage, and stability and is tested before being declared complete.
- [ ] After each phase, the implementation report includes files created or modified, features implemented, compilation results, tests performed, known limitations, and the next recommended step.
- [ ] No feature is claimed as implemented unless it has been tested.

## Assumptions
- Because the user requested strict historical accuracy and fixed behavior, the plugin exposes fixed calibrated head positions and tape-speed-derived timings without a user-adjustable delay-time parameter.
- Where exact historical geometry is not fully specified in the source requirement, the implementation should use documented measurements where available and clearly label any remaining values as estimated.
- True stereo behavior is implemented as a coupled stereo tape path rather than dual-mono with independent unrelated delays.
- The plugin should support full wet/dry mixing via the INPUT/ECHO/SUSTAIN/output structure rather than adding a separate mix control not requested by the user.
- The UI can include additional non-parameter visual elements such as transport graphics and meters as long as the required control set remains intact.