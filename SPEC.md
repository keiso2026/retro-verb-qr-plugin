# Retro Verb QR - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-02 ("recommended plan", with the
product name changed from "Retro Verb QRS" to "Retro Verb QR" at the
user's request, because using "QRS" verbatim in the title was judged
too close to the original product name). Not yet built.
Date: 2026-12-02

## 1. Basic Information
- Name: Retro Verb QR
- Series: Retro Verb (reverb series, separate from the Simple series)
  - Other members: Retro Verb 224 (code RV24, confirmed 2026-12-02,
    build scheduled 2026-12-03), Retro Verb RM (code RVRM, confirmed
    2026-12-02), Retro Verb 480 (code RV48, planned)
- Type: Digital room simulator reverb effect (Quantec QRS type). The
  product name and GUI do not use "Quantec" or "QRS" (trademark);
  Quantec QRS is the sonic model only, mentioned only in this
  internal specification.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RVQR
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.retroverbqr
- Repository (proposed): keiso2026/retro-verb-qr-plugin
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 (LICENSE file and README licence section, same as all
  other keiso plugins)

## 2. What is modelled from the Quantec QRS
- The goal is not to "add reverb" but to simulate a room that could
  actually exist. The tail does not spread showily; it adds only the
  air of a room around the source. That transparency is the signature.
- Modulation is intentionally absent. This is the opposite philosophy
  to Retro Verb 224's chorusing tank: with no pitch movement, piano
  and vocals take on no colour from the tail.
- The other signature is Freeze: the tail can be held indefinitely,
  known for ambient / drone use.

Difference from Retro Verb 224: the 224 is darker, its tail moves with
exposed chorus modulation, and it colours the sound with its era.
This plugin is neutral in brightness, has no movement, and adds no
colour on purpose.

Difference from Retro Verb RM: the RM's identity is envelope-shaped
tails (NonLin / Reverse / Ambience). This plugin uses natural decay
only in every program; its identity is the realism of the space and
Freeze, not the shape of the tail.

Difference from Simple Plate: the plate is dense from the very start
and sits forward; this plugin aims for an unobtrusive room that is
hard to notice as an effect until it is bypassed.

## 3. DSP
- Algorithm: unmodulated Feedback Delay Network (FDN) plus early
  reflections linked to Room Size (reflection spacing and density
  scale with the room volume).
- Modulation: none (fixed at zero). No user knob. This is the main
  differentiator from Retro Verb 224, kept separate on purpose.
- Freeze: when ON, the tank input is closed and the feedback is
  switched to hold, so the tail is maintained indefinitely without
  diverging. When OFF, normal decay resumes. Freeze is included in
  v1.0 for this plugin only (it was excluded from Retro Verb 224 /
  RM v1.0), because it is a signature of the QRS.
- Internal bandwidth is tuned neutral inside the tank, separately
  from the user-facing High Cut control.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay
  (while Freeze is ON, report a long tail).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Programs (v1.0: 4 programs)
Program changes switch a starting set of room tuning (sizes, density
and diffusion scaling). User parameter values are kept as set, except
where a preset (section 6) is selected.
- Room (default): a standard room
- Small Room: smaller, higher density
- Hall: larger, longer tail
- Space: a very large space; pairs well with Freeze

Not in v1.0: the full modes of the hardware, Echo / Delay programs,
NonLin / Reverse envelope shaping (that is Retro Verb RM's role),
Vintage degradation (bit reduction / noise), MIDI Learn.

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | 4 programs         | Room    | See section 4 |
| Room Size    | 30-30,000 m3 (log) | 1,000 m3 | Main control alongside Decay; larger rooms space the reflections further apart |
| Decay        | 0.3-20.0 s (log)   | 2.0 s   | No effect while Freeze is ON |
| Pre-Delay    | 0-250 ms           | 10 ms   | |
| Bass Decay   | 0.5-2.0 x          | 1.0 x   | Low-frequency decay multiplier |
| Damping      | 2-16 kHz equiv.    | 9 kHz   | High-frequency decay; more neutral than the 224 |
| Density      | 0-100 %            | 85 %    | High by default, as on the QRS; lower values sound grainier |
| Low Cut      | 20-500 Hz          | 60 Hz   | Input side |
| High Cut     | 4-20 kHz           | 15 kHz  | Brighter / more neutral than 224 (12 kHz) and RM (14 kHz) by design |
| Width        | 0-100 %            | 100 %   | |
| Mix          | 0-100 %            | 100 %   | Default 100 %: user uses sends, not inserts (preference set 2026-12-02) |
| Output       | -24 to +12 dB      | 0 dB    | |
| Freeze       | ON/OFF             | OFF     | Holds the tail indefinitely; lamp-style indicator in GUI |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

## 6. Presets (applied only on selection, program included)
- Init: Room, the defaults above
- Natural Vocal: Room / Room Size 500 m3 / Decay 1.4 s
- Piano Room: Room / Room Size 2,000 m3 / Decay 2.8 s / Density 90 %
- Large Hall: Hall / Decay 6.0 s / Bass Decay 1.3 x
- Frozen Space: Space / Decay 12.0 s (Freeze is switched ON manually
  by the user; the preset itself does not latch Freeze)

## 7. GUI
- Title: "Retro Verb QR" only (no developer name, no "Quantec", no "QRS")
- Layout (series-consistent with Retro Verb 224 / RM): Program selector
  and a large Decay knob on the upper row, with a large Room Size knob
  beside it; Bass Decay / Damping / Density / Pre-Delay on the lower
  row; Mix / Output / Width and ON/OFF on the right; a prominent
  Freeze button with an indicator
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 680 x 380 px (same as Retro Verb 224 / RM).
  Verify before delivery that no knob row or label overflows the window.

## 8. Confirmed decisions (2026-12-02)
1. Name is Retro Verb QR, code RVQR. The user changed the name from
   "Retro Verb QRS" because using "QRS" verbatim in the title was
   judged too close; "Quantec" is also not used in the product name / GUI.
2. Programs are the 4 listed in section 4.
3. Freeze is included in v1.0 (exception to the 224 / RM rule, because
   it is a signature of the QRS).
4. No modulation at all; no Chorus knob.
5. No Vintage degradation in v1.0.

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks with impulse input, including: tail length follows
  Decay and Room Size, Freeze holds the tail without divergence / NaN
  and releases back to normal decay when switched OFF, no pitch
  modulation in the tail, bypass is dry-only with no tail.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Room Size / Decay behaviour,
  Freeze hold and release, ON/OFF click check) is still required after
  delivery; do not call the plugin finished before that confirmation.
