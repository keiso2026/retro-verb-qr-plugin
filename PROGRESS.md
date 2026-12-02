# Retro Verb QR - progress notes

- 2026-12-03: Build started immediately at the user's request (the
  scheduled 2026-12-03 11:00 JST start was cancelled by the user).
  - Vendor keiso, manufacturer Keis, plugin code RVQR, bundle ID
    com.keiso.retroverbqr, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb QR" only - no "Quantec", no "QRS", no vendor name in
    the GUI (those words appear only in internal comments, this file,
    the SPEC and the README's descriptive trademark note).
  - Spec v1.0 confirmed 2026-12-02 in SPEC.md. Mix default is 100 %
    (user rule 2026-12-02, send use; the current SPEC.md section 5
    already carries 100 %).
  - DSP (Source/QrReverb.h, original implementation, adapted from the
    proven Retro Verb RM tank topology): unmodulated feedback tank
    (NO modulation anywhere - no LFO, no modulated allpasses; that is
    the QRS differentiator from Retro Verb 224) + tapped early
    reflections whose spacing scales with Room Size. Room Size also
    scales the effective tank decay (cube-root volume factor, x1.0 at
    the 1,000 m3 default). 4 programs (Room / Small Room / Hall /
    Space) via decay-scale / ER-level / density-boost multipliers.
    Freeze: closes the reverb input and blends the loop gains to a
    60 s-equivalent hold (smoothed over ~10 ms); OFF resumes the
    normal decay. ON/OFF ~40 ms crossfade, DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project())
    and in the workflow configure step; runner macos-15-intel from the
    start; workflow .github/workflows/build-mac.yml with the strict
    vtool minos check (FAILS if a value is empty/unparseable; limits
    Intel 10.13 / arm64 11.0), artifact name RetroVerbQR-macOS.
  - LICENSE: AGPL-3.0 full text, copied from vst-retro-verb-rm and
    verified identical to vst-simple-plate (md5
    eb1e647870add0502f8f010b19de32af). README licence section states
    Copyright (C) 2026 keiso and JUCE 8 used under AGPLv3.
  - GitHub connector status at build start: not_connected, and the
    gh CLI is not logged in either. Repo creation / upload will need
    the signed-in browser route (as used for previous plugins); a
    generic build agent cannot operate the live browser, so if that
    route is unavailable in this run it will be reported as the one
    remaining step, with the exact upload file set listed below.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's _deps/juce-src,
    JUCE 8.0.10); the shipped CMakeLists still fetches JUCE 8.0.10
    itself on GitHub Actions.
  - First parallel build was OOM-killed by the VM (cc1plus "Killed
    signal", not a code error) and one retry hit a transient missing
    Xrandr.h view (the header exists and compiles standalone);
    rebuilding with -j2 then succeeded with no errors: VST3
    ("Retro Verb QR.vst3", .so 4.9 MB), Standalone ("Retro Verb QR",
    5.6 MB) and the RetroVerbQRTest harness all built. This is a code
    check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0):
    ALL 18 checks PASSED (final run; measured values below).
    - Room: Decay 0.5 s -> -60 dB tail 1.33 s; Decay 2.0 s -> 2.23 s
      (monotonic with Decay; the 0.5 s value measures long because the
      window-RMS method counts the density build-up - same behaviour
      as Simple Plate / Retro Verb RM). Peaks 0.081, finite.
    - Stereo decorrelation: diff RMS / output RMS = 1.41 (the value
      for uncorrelated equal-power channels).
    - Room Size at Decay 2.0 s: 100 m3 -> tail 1.83 s;
      10,000 m3 -> 3.08 s (tail follows Room Size).
    - Freeze (Decay 2.0 s, ON at +1.0 s): hold window 1.3-1.8 s RMS
      0.00012, hold window 3.3-3.8 s RMS 0.00008 (0.67 x - holds,
      finite, no divergence); OFF at +4.0 s -> window 6.3-6.8 s RMS
      0.000000 (normal decay resumed).
    - No modulation: steady 440 Hz sine, zero-crossing rate measured
      440.0 Hz in both the 1.5-2.0 s and 2.5-3.0 s windows.
    - Frozen Space preset: program=Space, decay=12.0, freeze stays 0
      (does not latch Freeze, per SPEC).
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at unity,
      no reverb tail). All renders finite (no NaN/inf).
  - One test-harness calibration error was found and fixed during
    testing (not a DSP bug, no DSP code or thresholds changed): the
    first sine run reported zc2 = 0.0 Hz because the 3.0 s render was
    281 blocks = 2.997 s, so the 2.5-3.0 s measurement window ran past
    the end of the buffer and the helper returned 0. The render was
    lengthened to 3.5 s; both windows then measured exactly 440.0 Hz.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6 +
    row B 98 = 328, y 16..344. Selector row: 64+6+150+10+50+6+170
    (Program/Preset) + Freeze 100 + ON 76 + slack 16 = 648. Row A:
    Decay 156 + gap 12 + Room Size 156 + gap 12 + 3 x 104 = 648.
    Row B: 6 x 108 = 648 exactly. Text boxes (90 / 84 / 78 wide) fit
    their columns (156 / 104 / 108). Version label sits at y 364..378,
    below the content area (ends 344). No overflow found.
- GitHub upload set for the new repo keiso2026/retro-verb-qr-plugin
  (repo path = local path below; everything else, including build/,
  configure.log, build.log, build2.log, build3.log, build-test.log
  and build-test-build.log, is excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/QrReverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: NOT DONE in this run - BLOCKED.
  The GitHub connector reports not_connected and `gh auth status`
  reports no login, and this build agent has no live-browser access,
  so the signed-in browser route used for the previous plugins must
  be run by the parent agent: create keiso2026/retro-verb-qr-plugin
  (Public), upload the 13 files above, the workflow (macos-15-intel,
  strict vtool step) then runs automatically on push; verify the
  RetroVerbQR-macOS artifact contains VST3 + AU and record the
  vtool minos per architecture (Intel / arm64) from the run log.
- DAW check by user: not yet.
