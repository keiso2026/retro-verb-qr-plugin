#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// QrReverb - digital room-simulator reverb in the style of the classic
// Quantec QRS (sonic model only; no affiliation). Original implementation.
//
// Structure:
//   input -> one-pole bandwidth limit -> tapped early-reflection line
//          + 4 series diffusion allpasses
//          -> cross-coupled feedback tank (two branches, Schroeder/Moorer
//             reverberator topology)
//   Stereo outputs are sums of taps on the tank delays plus the stereo
//   early reflections.
//
// QRS traits implemented here:
//   - NO modulation anywhere: no LFO, no modulated delay reads. The tail
//     does not move, so it adds no pitch colour (the opposite philosophy
//     to Retro Verb 224's chorusing tank).
//   - Room Size is a main control: the early-reflection spacing and the
//     effective tank decay scale with the cube root of the room volume
//     (factor 1.0 at the 1,000 m3 default).
//   - Freeze: the reverb input is closed and the loop gains blend to a
//     long-hold value (60 s-equivalent decay), so the tail is maintained
//     without diverging; switching Freeze off resumes the normal decay.
//
// Programs (tank tuning multipliers only; decay is global 0.3..20 s):
//   0 Room      - decayScale 1.00, ER level 0.50
//   1 Small Room- decayScale 0.85, ER level 0.70, density boosted
//   2 Hall      - decayScale 1.20, ER level 0.35
//   3 Space     - decayScale 1.50, ER level 0.30
// Damping is a one-pole lowpass in each feedback path (high frequencies
// decay faster). Bass Decay scales the -60 dB time of the low band
// (< ~250 Hz) only. Density scales the diffusion allpass gains.
class QrReverb
{
public:
    enum Program { Room = 0, SmallRoom, Hall, Space, NumPrograms };

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0.0 ? sampleRate : 44100.0;
        const double scale = fs / 29761.0;
        auto scaled = [scale] (double base)
        {
            return std::max (1, (int) std::lround (base * scale));
        };

        inAP1.prepare (scaled (142));
        inAP2.prepare (scaled (107));
        inAP3.prepare (scaled (379));
        inAP4.prepare (scaled (277));

        apA1.prepare (scaled (672));
        delayA1.prepare (scaled (4453));
        apA.prepare (scaled (1800));
        delayA2.prepare (scaled (3720));

        apB1.prepare (scaled (908));
        delayB1.prepare (scaled (4217));
        apB.prepare (scaled (2656));
        delayB2.prepare (scaled (3163));

        loopSamplesA = scaled (672 + 4453 + 1800 + 3720);
        loopSamplesB = scaled (908 + 4217 + 2656 + 3163);

        // Early-reflection line: 1.2 s covers the longest tap even at the
        // largest Room Size (113 ms x ~3.11 = ~351 ms).
        erLine.prepare ((int) std::ceil (1.2 * fs));

        freezeStep = (float) (1.0 / (0.01 * fs)); // ~10 ms freeze blend
        reset();
        updateParameters (program, roomSizeM3, decaySeconds, dampingHz, bassDecay, densityPercent);
    }

    void reset()
    {
        inAP1.reset(); inAP2.reset(); inAP3.reset(); inAP4.reset();
        apA1.reset(); delayA1.reset(); apA.reset(); delayA2.reset();
        apB1.reset(); delayB1.reset(); apB.reset(); delayB2.reset();
        erLine.reset();
        inputLpState = 0.0f;
        dampStateA = dampStateB = 0.0f;
        bassStateA = bassStateB = 0.0f;
        feedbackA = feedbackB = 0.0f;
        freezeBlend = 0.0f;
    }

    // Cube-root volume factor: 1.0 at 1,000 m3, ~0.31 at 30 m3,
    // ~3.11 at 30,000 m3.
    float roomFactor() const
    {
        return std::pow (std::clamp (roomSizeM3, 30.0f, 30000.0f) / 1000.0f, 1.0f / 3.0f);
    }

    float programDecayScale() const
    {
        switch (program)
        {
            case SmallRoom: return 0.85f;
            case Hall:      return 1.20f;
            case Space:     return 1.50f;
            default:        return 1.00f;
        }
    }

    // Effective -60 dB time of the tank (before the Freeze hold).
    float effectiveDecay() const
    {
        const float roomScale = 0.6f + 0.4f * roomFactor(); // 1.0 at 1,000 m3
        return std::clamp (decaySeconds * roomScale * programDecayScale(), 0.05f, 40.0f);
    }

    void setFreeze (bool shouldFreeze) { freezeTarget = shouldFreeze ? 1.0f : 0.0f; }
    bool isFrozen() const { return freezeTarget > 0.5f; }

    // Called once per block from the processor (values already smoothed).
    void updateParameters (int newProgram, float newRoomSizeM3, float newDecaySeconds,
                           float newDampingHz, float newBassDecay, float newDensityPercent)
    {
        program        = std::clamp (newProgram, 0, NumPrograms - 1);
        roomSizeM3     = std::clamp (newRoomSizeM3, 30.0f, 30000.0f);
        decaySeconds   = std::clamp (newDecaySeconds, 0.3f, 20.0f);
        dampingHz      = std::clamp (newDampingHz, 2000.0f, 16000.0f);
        bassDecay      = std::clamp (newBassDecay, 0.5f, 2.0f);
        densityPercent = std::clamp (newDensityPercent, 0.0f, 100.0f);

        const float dec = effectiveDecay();
        const double loopTimeA = loopSamplesA / fs;
        const double loopTimeB = loopSamplesB / fs;
        gainA     = loopGain (loopTimeA, dec);
        gainB     = loopGain (loopTimeB, dec);
        gainBassA = loopGain (loopTimeA, dec * bassDecay);
        gainBassB = loopGain (loopTimeB, dec * bassDecay);
        // Freeze hold: gains for a 60 s decay (bass band follows Bass Decay).
        freezeGainA     = loopGain (loopTimeA, 60.0);
        freezeGainB     = loopGain (loopTimeB, 60.0);
        freezeGainBassA = loopGain (loopTimeA, 60.0 * bassDecay);
        freezeGainBassB = loopGain (loopTimeB, 60.0 * bassDecay);

        dampCoeff = 1.0f - std::exp (-2.0f * pi * dampingHz / (float) fs);
        bassCoeff = 1.0f - std::exp (-2.0f * pi * 250.0f / (float) fs);
        inputLpCoeff = 1.0f - std::exp (-2.0f * pi * 14000.0f / (float) fs);

        const float dens = densityPercent / 100.0f;
        const float smallBoost = program == SmallRoom ? 0.08f : 0.0f;
        inGain1 = 0.25f + 0.50f * dens + smallBoost;
        inGain2 = 0.25f + 0.45f * dens + smallBoost;
        tankApGain = 0.30f + 0.35f * dens;

        erLevel = program == SmallRoom ? 0.70f : program == Hall ? 0.35f
                : program == Space     ? 0.30f : 0.50f;
    }

    // One sample of the (mono-summed, pre-delayed) input in, stereo wet out.
    inline void process (float input, float& outL, float& outR)
    {
        // Freeze blend moves over ~10 ms; while it rises the input closes
        // and the loop gains move to the hold values.
        freezeBlend += std::clamp (freezeTarget - freezeBlend,
                                   -freezeStep, freezeStep);
        const float fb = freezeBlend;
        const float liveIn = input * (1.0f - fb);

        inputLpState += inputLpCoeff * (liveIn - inputLpState);
        const float in = inputLpState;

        // --- Early reflections (silent while frozen: input is closed) ---
        erLine.push (in);
        float erL = 0.0f, erR = 0.0f;
        earlyReflections (erL, erR);

        // --- Diffusion ---
        float diffused = in;
        diffused = inAP1.process (diffused, inGain1);
        diffused = inAP2.process (diffused, inGain1);
        diffused = inAP3.process (diffused, inGain2);
        diffused = inAP4.process (diffused, inGain2);

        // --- Tank (outputs read before this sample's feedback update) ---
        float tankL = tapsLeft();
        float tankR = tapsRight();

        const float gA  = gainA     + fb * (freezeGainA     - gainA);
        const float gB  = gainB     + fb * (freezeGainB     - gainB);
        const float gBa = gainBassA + fb * (freezeGainBassA - gainBassA);
        const float gBb = gainBassB + fb * (freezeGainBassB - gainBassB);

        float a = apA1.process (diffused + feedbackB, 0.7f);
        a = delayA1.process (a);
        a = apA.process (a, tankApGain);
        a = delayA2.process (a);
        feedbackA = feedbackFilter (a, dampStateA, bassStateA, gA, gBa);

        float b = apB1.process (diffused + feedbackA, 0.7f);
        b = delayB1.process (b);
        b = apB.process (b, tankApGain);
        b = delayB2.process (b);
        feedbackB = feedbackFilter (b, dampStateB, bassStateB, gB, gBb);

        outL = erL * erLevel + tankL;
        outR = erR * erLevel + tankR;
    }

private:
    static constexpr float pi = 3.14159265358979323846f;

    static float loopGain (double loopTimeSeconds, double decaySeconds)
    {
        return (float) std::pow (10.0, -3.0 * loopTimeSeconds / decaySeconds);
    }

    float feedbackFilter (float x, float& dampState, float& bassState,
                          float gain, float gainBass) const
    {
        dampState += dampCoeff * (x - dampState);
        const float damped = dampState;
        bassState += bassCoeff * (damped - bassState);
        const float low  = bassState;
        const float high = damped - low;
        return low * gainBass + high * gain;
    }

    struct DelayLine
    {
        void prepare (int lengthSamples)
        {
            len = std::max (1, lengthSamples);
            buffer.assign ((size_t) len + 4, 0.0f);
            writePos = 0;
        }
        void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        int length() const { return len; }
        inline void push (float x)
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % len;
        }
        inline float readInt (int d) const
        {
            int idx = (writePos - 1 - d) % len;
            if (idx < 0) idx += len;
            return buffer[(size_t) idx];
        }
        inline float tap (float fraction) const
        {
            return readInt ((int) ((float) len * fraction));
        }
        inline float process (float x)
        {
            const float out = readInt (len - 1);
            push (x);
            return out;
        }
        std::vector<float> buffer;
        int len = 1;
        int writePos = 0;
    };

    struct Allpass
    {
        void prepare (int lengthSamples) { line.prepare (lengthSamples); }
        void reset() { line.reset(); }
        inline float process (float x, float g)
        {
            const float delayed = line.readInt (line.length() - 1);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        DelayLine line;
    };

    void earlyReflections (float& erL, float& erR) const
    {
        // Tap times (ms) scaled by the Room Size factor, gains falling.
        static constexpr float tapMsL[] = { 7.0f, 13.0f, 21.0f, 31.0f, 43.0f, 59.0f, 79.0f, 103.0f };
        static constexpr float tapMsR[] = { 9.0f, 17.0f, 25.0f, 37.0f, 51.0f, 67.0f, 89.0f, 113.0f };
        static constexpr float tapGain[] = { 0.55f, 0.48f, 0.42f, 0.36f, 0.30f, 0.25f, 0.20f, 0.16f };
        const float spread = roomFactor();
        erL = 0.0f; erR = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            erL += tapGain[i] * erLine.readInt ((int) (tapMsL[i] * spread / 1000.0 * fs));
            erR += tapGain[i] * erLine.readInt ((int) (tapMsR[i] * spread / 1000.0 * fs));
        }
        erL *= 0.5f;
        erR *= 0.5f;
    }

    float tapsLeft() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayA1.tap (0.06f);
        acc += 0.6f * delayA1.tap (0.62f);
        acc -= 0.6f * delayA2.tap (0.28f);
        acc += 0.6f * delayB1.tap (0.34f);
        acc -= 0.6f * delayB1.tap (0.86f);
        acc += 0.6f * delayB2.tap (0.52f);
        return acc * 0.30f;
    }
    float tapsRight() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayB1.tap (0.06f);
        acc += 0.6f * delayB1.tap (0.62f);
        acc -= 0.6f * delayB2.tap (0.28f);
        acc += 0.6f * delayA1.tap (0.34f);
        acc -= 0.6f * delayA1.tap (0.86f);
        acc += 0.6f * delayA2.tap (0.52f);
        return acc * 0.30f;
    }

    double fs = 44100.0;
    int program = Room;
    float roomSizeM3 = 1000.0f, decaySeconds = 2.0f, dampingHz = 9000.0f;
    float bassDecay = 1.0f, densityPercent = 85.0f;
    float gainA = 0.5f, gainB = 0.5f, gainBassA = 0.5f, gainBassB = 0.5f;
    float freezeGainA = 0.9f, freezeGainB = 0.9f, freezeGainBassA = 0.9f, freezeGainBassB = 0.9f;
    float dampCoeff = 0.5f, bassCoeff = 0.03f, inputLpCoeff = 0.8f;
    float inGain1 = 0.7f, inGain2 = 0.65f, tankApGain = 0.6f;
    float erLevel = 0.5f;
    int loopSamplesA = 10645, loopSamplesB = 10944;
    float freezeTarget = 0.0f, freezeBlend = 0.0f;
    float freezeStep = 1.0f / 480.0f; // ~10 ms at 48 kHz, set in prepare via fs

    Allpass inAP1, inAP2, inAP3, inAP4;
    Allpass apA1, apA, apB1, apB;
    DelayLine delayA1, delayA2, delayB1, delayB2;
    DelayLine erLine;

    float inputLpState = 0.0f;
    float dampStateA = 0.0f, dampStateB = 0.0f;
    float bassStateA = 0.0f, bassStateB = 0.0f;
    float feedbackA = 0.0f, feedbackB = 0.0f;
};
