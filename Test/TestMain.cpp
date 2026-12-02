// Headless DSP sanity test for Retro Verb QR.
// Renders an impulse through the processor at 48 kHz and checks, from
// window RMS values measured relative to the impulse:
//  - Room: -60 dB tail time follows Decay.
//  - Room Size: larger room -> longer tail (Decay fixed).
//  - Freeze: tail holds while ON (no divergence / NaN), and decays
//    again once switched OFF.
//  - No modulation: a steady 440 Hz sine keeps the same zero-crossing
//    rate in two later windows (an LTI tail cannot move in pitch).
//  - Bypass is dry-only with no tail; stereo decorrelated; all renders
//    finite and bounded.
//  - Frozen Space preset does not latch Freeze.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int impulseSample = 5120; // block 10, as in the sibling tests

void setParam (RetroVerbQrAudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    std::vector<float> left, right; // whole render
    double peak = 0.0;
    bool finite = true;
    double diffRms = 0.0, outRms = 0.0;

    // RMS of the stereo-mean energy between t0 and t1 seconds AFTER the impulse.
    double rmsBetween (double t0, double t1) const
    {
        const int start = impulseSample + (int) (t0 * sampleRate);
        const int end   = impulseSample + (int) (t1 * sampleRate);
        if (start < 0 || end <= start || start >= (int) left.size()) return 0.0;
        double sum = 0.0;
        int count = 0;
        for (int i = start; i < end && i < (int) left.size(); ++i)
        {
            sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                        + (double) right[(size_t) i] * right[(size_t) i]);
            ++count;
        }
        return count > 0 ? std::sqrt (sum / count) : 0.0;
    }
    // -60 dB tail time (seconds after impulse) from 25 ms window RMS.
    double tailMinus60dB() const
    {
        const int win = 1200; // 25 ms
        std::vector<double> wins;
        for (int s = impulseSample; s + win <= (int) left.size(); s += win)
        {
            double sum = 0.0;
            for (int i = s; i < s + win; ++i)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                            + (double) right[(size_t) i] * right[(size_t) i]);
            wins.push_back (std::sqrt (sum / win));
        }
        double peakRms = 0.0; int peakIdx = 0;
        for (int i = 0; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] > peakRms) { peakRms = wins[(size_t) i]; peakIdx = i; }
        const double thr = peakRms * 0.001;
        for (int i = peakIdx + 1; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] < thr) return (i - peakIdx) * 0.025;
        return -1.0;
    }
};

RenderResult renderImpulse (int program, float decaySeconds, float roomSizeM3, bool bypass, double seconds)
{
    RetroVerbQrAudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerbQrAudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerbQrAudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerbQrAudioProcessor::programParameterID, (float) program);
    setParam (proc, RetroVerbQrAudioProcessor::roomSizeParameterID, roomSizeM3);
    setParam (proc, RetroVerbQrAudioProcessor::decayParameterID, decaySeconds);
    if (bypass)
        setParam (proc, RetroVerbQrAudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const int numBlocks = (int) (seconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    result.left.reserve ((size_t) numBlocks * blockSize);
    result.right.reserve ((size_t) numBlocks * blockSize);
    double diffSum = 0.0, outSum = 0.0;
    long long total = 0;
    bool impulseDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
            diffSum += (double) (l - r) * (l - r);
            outSum += 0.5 * ((double) l * l + (double) r * r);
            ++total;
        }
    }
    result.diffRms = std::sqrt (diffSum / (double) std::max<long long> (1, total));
    result.outRms  = std::sqrt (outSum  / (double) std::max<long long> (1, total));
    proc.releaseResources();
    return result;
}

// Freeze scenario: impulse, Freeze ON at +1.0 s, OFF at +4.0 s,
// render to +7.0 s (times relative to the impulse).
RenderResult renderFreeze()
{
    RetroVerbQrAudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerbQrAudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerbQrAudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerbQrAudioProcessor::programParameterID, (float) QrReverb::Room);
    setParam (proc, RetroVerbQrAudioProcessor::decayParameterID, 2.0f);

    const int blockSize = 512;
    const double totalSeconds = 7.5;
    const int numBlocks = (int) (totalSeconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    bool impulseDone = false, freezeOnDone = false, freezeOffDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        const double blockStartAfterImpulse = (double) (b * blockSize - impulseSample) / sampleRate;
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        if (impulseDone && ! freezeOnDone && blockStartAfterImpulse >= 1.0)
        {
            setParam (proc, RetroVerbQrAudioProcessor::freezeParameterID, 1.0f);
            freezeOnDone = true;
        }
        if (impulseDone && ! freezeOffDone && blockStartAfterImpulse >= 4.0)
        {
            setParam (proc, RetroVerbQrAudioProcessor::freezeParameterID, 0.0f);
            freezeOffDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
        }
    }
    proc.releaseResources();
    return result;
}

// Zero-crossing rate (Hz) of the left channel between t0 and t1 seconds
// from the START of the render.
double zeroCrossingHz (const std::vector<float>& x, double t0, double t1)
{
    const int start = (int) (t0 * sampleRate);
    const int end   = (int) (t1 * sampleRate);
    if (start < 0 || end <= start || end > (int) x.size()) return 0.0;
    int crossings = 0;
    for (int i = start + 1; i < end; ++i)
        if ((x[(size_t) i - 1] < 0.0f && x[(size_t) i] >= 0.0f)
            || (x[(size_t) i - 1] >= 0.0f && x[(size_t) i] < 0.0f))
            ++crossings;
    return crossings / 2.0 / (t1 - t0);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    // --- Room: tail follows Decay ---
    auto roomShort = renderImpulse (QrReverb::Room, 0.5f, 1000.0f, false, 4.0);
    auto roomLong  = renderImpulse (QrReverb::Room, 2.0f, 1000.0f, false, 8.0);
    const double roomShortTail = roomShort.tailMinus60dB();
    const double roomLongTail  = roomLong.tailMinus60dB();
    std::printf ("Room 0.5s: peak=%.3f tail-60dB=%.2fs finite=%d\n", roomShort.peak, roomShortTail, (int) roomShort.finite);
    std::printf ("Room 2.0s: peak=%.3f tail-60dB=%.2fs diff/out=%.2f finite=%d\n",
                 roomLong.peak, roomLongTail,
                 roomLong.outRms > 0.0 ? roomLong.diffRms / roomLong.outRms : 0.0, (int) roomLong.finite);
    check (roomShort.finite && roomLong.finite, "Room renders finite (no NaN/inf)");
    check (roomShort.peak > 0.01 && roomShort.peak < 4.0 && roomLong.peak > 0.01 && roomLong.peak < 4.0,
           "Room peaks audible and bounded");
    check (roomShortTail > 0.1 && roomShortTail < 1.6, "Room Decay 0.5 tail roughly 0.5 s");
    check (roomLongTail > 1.0 && roomLongTail < 4.0, "Room Decay 2.0 tail roughly 2 s");
    check (roomShortTail < roomLongTail, "Room tail length follows Decay");
    check (roomLong.outRms > 0.0 && roomLong.diffRms > 0.5 * roomLong.outRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    // --- Room Size: tail follows Room Size at fixed Decay 2.0 ---
    auto smallRoom = renderImpulse (QrReverb::Room, 2.0f, 100.0f, false, 8.0);
    auto bigRoom   = renderImpulse (QrReverb::Room, 2.0f, 10000.0f, false, 9.0);
    const double smallTail = smallRoom.tailMinus60dB();
    const double bigTail   = bigRoom.tailMinus60dB();
    std::printf ("RoomSize 100m3: tail-60dB=%.2fs  10000m3: tail-60dB=%.2fs finite=%d/%d\n",
                 smallTail, bigTail, (int) smallRoom.finite, (int) bigRoom.finite);
    check (smallRoom.finite && bigRoom.finite, "Room Size renders finite");
    check (smallTail > 0.5 && bigTail > smallTail + 0.3, "tail length follows Room Size (big > small + 0.3 s)");

    // --- Freeze: holds, then releases ---
    auto frz = renderFreeze();
    const double hold1 = frz.rmsBetween (1.3, 1.8);
    const double hold2 = frz.rmsBetween (3.3, 3.8);
    const double rel   = frz.rmsBetween (6.3, 6.8);
    std::printf ("Freeze: peak=%.3f hold1=%.5f hold2=%.5f released=%.6f finite=%d\n",
                 frz.peak, hold1, hold2, rel, (int) frz.finite);
    check (frz.finite && frz.peak > 0.01 && frz.peak < 4.0, "Freeze render finite, audible, bounded (no divergence)");
    check (hold1 > 0.0 && hold2 > 0.25 * hold1, "Freeze holds the tail (hold2 > 0.25 x hold1 over 2 s)");
    check (hold2 > 0.0 && rel < 0.2 * hold2, "Freeze OFF resumes normal decay (released < 0.2 x hold2)");

    // --- No modulation: steady 440 Hz sine, zero-crossing rate stable ---
    {
        RetroVerbQrAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        setParam (proc, RetroVerbQrAudioProcessor::mixParameterID, 100.0f);
        setParam (proc, RetroVerbQrAudioProcessor::preDelayParameterID, 0.0f);
        setParam (proc, RetroVerbQrAudioProcessor::decayParameterID, 5.0f);
        const int blockSize = 512;
        const int numBlocks = (int) (3.5 * sampleRate / blockSize); // 3.5 s: the 2.5-3.0 s window must fit whole blocks
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        std::vector<float> left;
        double phase = 0.0;
        const double inc = 2.0 * juce::MathConstants<double>::pi * 440.0 / sampleRate;
        bool finite = true;
        for (int b = 0; b < numBlocks; ++b)
        {
            for (int n = 0; n < blockSize; ++n)
            {
                const float s = (float) (0.5 * std::sin (phase));
                phase += inc;
                buffer.setSample (0, n, s);
                buffer.setSample (1, n, s);
            }
            proc.processBlock (buffer, midi);
            for (int n = 0; n < blockSize; ++n)
            {
                const float l = buffer.getSample (0, n);
                if (! std::isfinite (l)) finite = false;
                left.push_back (l);
            }
        }
        const double f1 = zeroCrossingHz (left, 1.5, 2.0);
        const double f2 = zeroCrossingHz (left, 2.5, 3.0);
        std::printf ("Sine 440Hz: zc1=%.1f Hz zc2=%.1f Hz finite=%d\n", f1, f2, (int) finite);
        check (finite, "sine render finite");
        check (std::abs (f1 - 440.0) < 15.0 && std::abs (f2 - 440.0) < 15.0,
               "tail pitch stays at 440 Hz (within 15 Hz in both windows)");
        check (std::abs (f1 - f2) < 10.0, "no pitch drift between windows (no modulation)");
        proc.releaseResources();
    }

    // --- Frozen Space preset does not latch Freeze ---
    {
        RetroVerbQrAudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        buffer.clear();
        proc.processBlock (buffer, midi); // establishes lastPreset = Init
        setParam (proc, RetroVerbQrAudioProcessor::presetParameterID, 4.0f);
        buffer.clear();
        proc.processBlock (buffer, midi); // applies Frozen Space
        const float prog = proc.getValueTreeState().getRawParameterValue (RetroVerbQrAudioProcessor::programParameterID)->load();
        const float dec  = proc.getValueTreeState().getRawParameterValue (RetroVerbQrAudioProcessor::decayParameterID)->load();
        const float frzV = proc.getValueTreeState().getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load();
        std::printf ("Frozen Space preset: program=%.0f decay=%.1f freeze=%.0f\n", prog, dec, frzV);
        check (prog == (float) QrReverb::Space && dec > 11.0f, "Frozen Space preset sets Space / Decay 12 s");
        check (frzV < 0.5f, "Frozen Space preset does NOT latch Freeze");
        proc.releaseResources();
    }

    // --- Bypass: dry only, no tail ---
    auto bypassed = renderImpulse (QrReverb::Room, 2.0f, 1000.0f, true, 3.0);
    const double byTail = bypassed.tailMinus60dB();
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs finite=%d\n", bypassed.peak, byTail, (int) bypassed.finite);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (byTail >= 0.0 && byTail < 0.3, "bypass has no reverb tail");

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
