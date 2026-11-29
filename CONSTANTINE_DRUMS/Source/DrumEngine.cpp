#include "DrumEngine.h"
#include <cmath>

namespace ar
{
DrumEngine::DrumEngine()
{
    pending.reserve (512);
    for (auto& a : padLevel) a = 0.f;
    for (auto& a : padHits) a = 0;
}

void DrumEngine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    revBuf.setSize (2, juce::jmax (1, maxBlock));
    reverb.setSampleRate (sampleRate);
    reset();
}

void DrumEngine::reset()
{
    for (auto& v : voices) v.active = false;
    pending.clear();
    reverb.reset();
    revHpL = revHpR = revLpL = revLpR = 0;
}

void DrumEngine::setKit (int k)
{
    if (k == kit) return;
    kit = k;
    for (auto& v : voices)
        if (v.active) { v.releasing = true; v.releaseMul = std::exp (-1.f / (0.01f * (float) sr)); }
}

void DrumEngine::noteOn (int pad, int velocity, int offset, int lengthSamples)
{
    if (pad < 0 || pad >= numPads || velocity <= 0) return;
    if (pending.size() < pending.capacity())
        pending.push_back ({ offset, pad, velocity, lengthSamples, true });
}

void DrumEngine::noteOff (int pad, int offset)
{
    if (pad < 0 || pad >= numPads) return;
    if (pending.size() < pending.capacity())
        pending.push_back ({ offset, pad, 0, -1, false });
}

void DrumEngine::allNotesOff()
{
    for (auto& v : voices)
        if (v.active) { v.releasing = true; v.releaseMul = std::exp (-1.f / (0.02f * (float) sr)); }
}

void DrumEngine::startVoice (const Event& e, const EngineSettings& s)
{
    const auto& lib = Library::get();
    if (kit < 0 || kit >= (int) lib.kits.size()) return;
    const auto& k = lib.kits[(size_t) kit];
    if (e.pad >= (int) k.pads.size()) return;
    const int si = k.pads[(size_t) e.pad].sound;
    if (si < 0) return;
    const auto& snd = lib.sounds[(size_t) si];
    if (snd.layers.empty()) return;
    const auto& ps = s.pads[(size_t) e.pad];

    // choke: same group (or the same pad when it is a long roll) fades out fast
    for (auto& v : voices)
        if (v.active && ! v.releasing && ps.choke > 0 && s.pads[(size_t) v.pad].choke == ps.choke && v.pad != e.pad)
        {
            v.releasing = true;
            v.releaseMul = std::exp (-1.f / (0.006f * (float) sr));
        }

    const int nl = (int) snd.layers.size();
    // a little velocity jitter on the layer choice keeps repeated strokes alive
    const int layer = juce::jlimit (0, nl - 1, (int) ((e.velocity + rng.nextInt (9) - 4) * nl / 128));
    const auto& rr = snd.layers[(size_t) layer];
    auto& c = rrCounter[(size_t) e.pad][(size_t) juce::jmin (layer, 3)];
    int pick = (int) rr.size() > 1 ? (c + 1 + rng.nextInt ((int) rr.size() - 1)) % (int) rr.size() : 0;
    c = pick;

    Voice* v = nullptr;
    for (auto& cand : voices)
        if (! cand.active) { v = &cand; break; }
    if (v == nullptr)
    {
        v = &voices[0];
        for (auto& cand : voices)
            if (cand.age < v->age) v = &cand;
    }
    v->active = true;
    v->pad = e.pad;
    v->sample = &rr[(size_t) pick];
    v->pos = 0;
    const float micro = (rng.nextFloat() - 0.5f) * 0.06f; // +-3 cents: two strokes are never identical
    v->inc = libraryRate / sr * std::pow (2.0, (ps.tune + micro) / 12.0);
    const float vn = e.velocity / 127.f;
    const float velGain = std::pow (vn, 1.2f * s.dynamics) * (layer == nl - 1 ? 1.f : 1.f + 0.15f * (1.f - s.dynamics));
    v->gain = velGain;
    v->env = ps.attack > 0.0005f ? 0.f : 1.f;
    v->attackInc = ps.attack > 0.0005f ? (float) (1.0 / (ps.attack * sr)) : 1.f;
    v->decayMul = ps.decay >= 3.99f ? 1.f : std::exp (-1.f / (ps.decay * 0.5f * (float) sr));
    v->release = 1.f;
    v->releasing = false;
    v->gateLeft = (ps.gate && e.length > 0) ? e.length : -1;
    v->delay = e.offset;
    v->lp1 = v->lp2 = 0.f;
    v->age = ++ageCounter;
    padHits[(size_t) e.pad].fetch_add (1);
}

void DrumEngine::renderVoice (Voice& v, float* l, float* r, float* revL, float* revR, int start, int n, const EngineSettings& s)
{
    const auto& ps = s.pads[(size_t) v.pad];
    const float* src = v.sample->getReadPointer (0);
    const int len = v.sample->getNumSamples() - 3;
    const float pan = juce::jlimit (-1.f, 1.f, ps.pan);
    const float gl = std::cos ((pan + 1.f) * juce::MathConstants<float>::pi * 0.25f) * 1.41421356f;
    const float gr = std::sin ((pan + 1.f) * juce::MathConstants<float>::pi * 0.25f) * 1.41421356f;
    const float g = v.gain * ps.gain * s.masterGain;
    const bool filt = ps.cutoff < 19500.f;
    const float fc = juce::jlimit (0.001f, 0.99f, (float) (2.0 * std::sin (juce::MathConstants<double>::pi * juce::jmin (ps.cutoff, (float) sr * 0.45f) / sr)));
    float pk = peak[(size_t) v.pad];
    for (int i = start; i < start + n; ++i)
    {
        if (v.delay > 0) { --v.delay; continue; }
        const int ip = (int) v.pos;
        if (ip >= len) { v.active = false; break; }
        const float f = (float) (v.pos - ip);
        const float xm1 = ip > 0 ? src[ip - 1] : 0.f, x0 = src[ip], x1 = src[ip + 1], x2 = src[ip + 2];
        // 4-point Hermite
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        float x = ((c3 * f + c2) * f + c1) * f + x0;
        if (filt)
        {
            v.lp1 += fc * (x - v.lp1);
            v.lp2 += fc * (v.lp1 - v.lp2);
            x = v.lp2;
        }
        if (v.env < 1.f) v.env = juce::jmin (1.f, v.env + v.attackInc);
        float a = v.env * v.release;
        v.release *= v.decayMul;
        if (v.gateLeft >= 0 && --v.gateLeft < 0) { v.releasing = true; v.releaseMul = std::exp (-1.f / (0.03f * (float) sr)); }
        if (v.releasing)
        {
            v.release *= v.releaseMul;
            if (v.release < 0.0005f) { v.active = false; break; }
        }
        const float y = x * a * g;
        l[i] += y * gl;
        r[i] += y * gr;
        if (ps.reverb > 0.f)
        {
            revL[i] += y * gl * ps.reverb;
            revR[i] += y * gr * ps.reverb;
        }
        pk = juce::jmax (pk, std::abs (y));
        v.pos += v.inc;
    }
    peak[(size_t) v.pad] = pk;
}

void DrumEngine::render (float* const* outL, float* const* outR, int numOutputs, int numSamples, const EngineSettings& s)
{
    std::stable_sort (pending.begin(), pending.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });
    revBuf.clear (0, 0, numSamples);
    revBuf.clear (1, 0, numSamples);
    float* revL = revBuf.getWritePointer (0);
    float* revR = revBuf.getWritePointer (1);
    peak.fill (0.f);

    bool anySolo = false;
    for (auto& p : s.pads) anySolo |= p.solo;

    // note offs first act on running voices at their offset (approximated to the block start)
    for (auto& e : pending)
    {
        if (e.on)
        {
            const auto& ps = s.pads[(size_t) e.pad];
            if (ps.mute || (anySolo && ! ps.solo)) { padHits[(size_t) e.pad].fetch_add (1); continue; }
            startVoice (e, s);
        }
        else
        {
            for (auto& v : voices)
                if (v.active && v.pad == e.pad && s.pads[(size_t) e.pad].gate && ! v.releasing)
                {
                    v.releasing = true;
                    v.releaseMul = std::exp (-1.f / (0.03f * (float) sr));
                }
        }
    }
    pending.clear();

    for (auto& v : voices)
    {
        if (! v.active) continue;
        const int out = juce::jlimit (0, numOutputs - 1, s.pads[(size_t) v.pad].output);
        renderVoice (v, outL[out], outR[out], revL, revR, 0, numSamples, s);
    }

    // reverb on the main output (like a room around the players), filtered return
    juce::Reverb::Parameters rp;
    rp.roomSize = s.revSize;
    rp.damping = s.revDamp;
    rp.wetLevel = 1.f;
    rp.dryLevel = 0.f;
    rp.width = 1.f;
    reverb.setParameters (rp);
    reverb.processStereo (revL, revR, numSamples);
    const float hp = std::exp (-2.f * juce::MathConstants<float>::pi * s.revLowCut / (float) sr);
    const float lp = 1.f - std::exp (-2.f * juce::MathConstants<float>::pi * s.revHighCut / (float) sr);
    for (int i = 0; i < numSamples; ++i)
    {
        revLpL += lp * (revL[i] - revLpL);
        revLpR += lp * (revR[i] - revLpR);
        revHpL = hp * revHpL + (1.f - hp) * revLpL;
        revHpR = hp * revHpR + (1.f - hp) * revLpR;
        outL[0][i] += (revLpL - revHpL) * 0.6f;
        outR[0][i] += (revLpR - revHpR) * 0.6f;
    }

    for (int p = 0; p < numPads; ++p)
    {
        const float old = padLevel[(size_t) p].load();
        padLevel[(size_t) p] = juce::jmax (peak[(size_t) p], old * 0.85f);
    }
}
} // namespace ar
