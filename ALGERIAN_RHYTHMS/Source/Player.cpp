#include "Player.h"
#include <cmath>

namespace ar
{
void Player::prepare (double sampleRate)
{
    sr = sampleRate;
}

void Player::setStyle (int s)
{
    style = juce::jlimit (0, juce::jmax (0, (int) Library::get().styles.size() - 1), s);
}

void Player::selectPattern (int p)
{
    p = juce::jlimit (0, numPatterns - 1, p);
    if (running.load())
        queued = p;
    else
    {
        current = p;
        queued = -1;
        posTicks = 0;
        if (isMain (p)) lastMain = p;
    }
}

void Player::play()  { wantPlay = true; wantStop = false; }
void Player::stop()  { wantStop = true; wantPlay = false; }

void Player::startPattern (int p, double ppqAtStart)
{
    current = p;
    if (isMain (p)) lastMain = p;
    patStartPpq = ppqAtStart;
    posTicks = 0;
}

void Player::process (int numSamples, const HostInfo& host, const Options& opt, const Trigger& trig)
{
    const auto& lib = Library::get();
    if (lib.styles.empty()) return;
    const int st = juce::jlimit (0, (int) lib.styles.size() - 1, style.load());
    const auto& S = lib.styles[(size_t) st];

    const double bpm = (opt.followHostTempo && host.hasPosition && host.bpm > 1) ? host.bpm : juce::jlimit (30.0, 300.0, opt.tempo);
    tempoNow = bpm;
    const double quarters = numSamples * bpm / 60.0 / sr;
    const double spq = sr * 60.0 / bpm;

    const bool hostDrives = opt.followHostTransport && host.hasPosition && host.playing;
    if (hostDrives)
    {
        wantPlay = false;
        if (endedUnderHost) return; // the ending was played: silent until the DAW stops
        const double start = host.ppq, end = host.ppq + quarters;
        const double bar = S.barQuarters();
        if (! hostWasPlaying || ! running.load() || std::abs (start - lastHostEnd) > 0.05 || st != playingStyle)
        {
            // (re)locate: the current pattern restarts at the bar line before the play head
            const double barStart = std::floor (start / bar + 1e-9) * bar;
            running = true;
            playingStyle = st;
            startPattern (current.load(), barStart);
            // when the play head is inside the bar, catch up silently
        }
        hostWasPlaying = true;
        if (wantStop.exchange (false)) {}
        advanceTo (end, start, numSamples, spq, opt, trig);
        lastHostEnd = end;
        return;
    }

    endedUnderHost = false;
    if (hostWasPlaying)
    {
        hostWasPlaying = false;
        if (opt.followHostTransport)
        {
            running = false;
            const int c = current.load();
            if (! isMain (c) && c != ending) current = lastMain.load();
            posTicks = 0;
        }
    }

    if (wantStop.exchange (false))
    {
        running = false;
        posTicks = 0;
        queued = -1;
        if (current.load() == ending) current = lastMain.load();
    }
    if (wantPlay.exchange (false) && ! running.load())
    {
        running = true;
        playingStyle = st;
        clockPpq = 0;
        startPattern (current.load(), 0);
    }
    if (! running.load()) return;
    if (st != playingStyle)
    {
        playingStyle = st;
        const double bar = S.barQuarters();
        startPattern (current.load(), std::ceil (clockPpq / bar) * bar - bar);
    }
    const double start = clockPpq, end = clockPpq + quarters;
    advanceTo (end, start, numSamples, spq, opt, trig);
    clockPpq = end;
}

void Player::advanceTo (double ppqEnd, double ppqStart, int numSamples, double spq, const Options& opt, const Trigger& trig)
{
    const auto& lib = Library::get();
    const int st = juce::jlimit (0, (int) lib.styles.size() - 1, style.load());
    const auto& S = lib.styles[(size_t) st];
    const double tpq = lib.ppq;
    const double bar = S.barQuarters();
    double from = ppqStart;
    int guard = 0;

    while (from < ppqEnd && running.load() && ++guard < 64)
    {
        const int cp = juce::jlimit (0, (int) S.patterns.size() - 1, current.load());
        const auto& P = S.patterns[(size_t) cp];
        const double lenQ = juce::jmax (1, P.lengthTicks) / tpq;
        double patEnd = patStartPpq + lenQ;

        // a queued pattern starts at the next bar line (or at the end of an intro / fill / break)
        const int q = queued.load();
        if (q >= 0 && (isMain (cp)))
        {
            const double nextBar = patStartPpq + std::ceil ((from - patStartPpq) / bar - 1e-9) * bar;
            patEnd = juce::jmin (patEnd, juce::jmax (nextBar, from));
        }
        const double segEnd = juce::jmin (ppqEnd, patEnd);

        // notes in [from, segEnd)
        for (const auto& n : P.notes)
        {
            double t = n.tick / tpq;
            const double stepQ = 0.25;
            // extra swing on off-beat 16ths of binary styles
            if (opt.swing > 0.f && S.den == 4)
            {
                const double pos16 = t / stepQ;
                const double frac = pos16 - std::floor (pos16 + 1e-6);
                if (frac < 1e-6 && ((long) std::floor (pos16 + 1e-6)) % 2 == 1)
                    t += opt.swing * stepQ * 0.33;
            }
            const double at = patStartPpq + t;
            if (at < from - 1e-9 || at >= segEnd - 1e-9) continue;
            int vel = n.velocity;
            int off = (int) std::llround ((at - ppqStart) * spq);
            if (opt.humanize > 0.f)
            {
                vel = juce::jlimit (1, 127, vel + (int) std::lround ((rng.nextFloat() * 2.f - 1.f) * 14.f * opt.humanize));
                off += (int) (rng.nextFloat() * opt.humanize * 0.008 * sr); // late only: no look-ahead in real time
            }
            off = juce::jlimit (0, numSamples - 1, off);
            trig (n.pad, vel, off, (int) (spq * 0.25));
        }
        posTicks = (segEnd - patStartPpq) * tpq;
        from = segEnd;

        if (segEnd >= patEnd - 1e-9)
        {
            int next = cp;
            const int qq = queued.exchange (-1);
            if (qq >= 0) next = qq;
            else if (isIntro (cp)) next = lastMain.load() > 0 && isMain (lastMain.load()) ? lastMain.load() : mainA;
            else if (isFill (cp)) next = lastMain.load();
            else if (cp == ending) { running = false; endedUnderHost = hostWasPlaying; current = lastMain.load(); posTicks = 0; return; }
            startPattern (next, patEnd);
        }
    }
}
} // namespace ar
