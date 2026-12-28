// Keytarz engine probe: the real plugin class with no host.   build/probe core | programs K N [--wav] | speed
#define _USE_MATH_DEFINES
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <complex>
// Prints a measured number for every claim in docs/ACCURACY.md and fails when a check does not hold.
#define GC_PLUGIN_ENTRY(X)
#define private public
#include "../src/Keytarz.cpp"
#undef private
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <memory>
using E = mpc::MidiEvent;
using Clock = std::chrono::steady_clock;

static int fails = 0;
static void check(bool ok, const char* label) { if (!ok) { std::printf("FAIL %s\n", label); fails++; } }
static std::unique_ptr<Keytarz> K;
static float Lb[512], Rb[512], *outp[] = {Lb, Rb};
// CPU seconds this thread has used. The PC is shared: wall clock would count the other programs' time slices.
#ifdef _WIN32
#include <windows.h>
static double cycleNow() { ULONG64 c = 0; QueryThreadCycleTime(GetCurrentThread(), &c); return double(c); }
static double cpuSeconds() {
    static const double hz = [] {
        double best = 0;                                       // the fastest of many short spins was not interrupted
        for (int r = 0; r < 200; r++) {
            const auto t = std::chrono::steady_clock::now(); const double c = cycleNow(); double s = 0;
            while ((s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()) < 0.001) {}
            best = std::max(best, (cycleNow() - c) / s);
        }
        return best;
    }();
    return cycleNow() / hz;
}
#else
static double cpuSeconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
#endif
static double rate = 44100, spent = 0, bpm = 120, ppq = 0;
static bool playing = false;
static std::vector<float> tape, tapeR;
static bool record = false;

static void block(int n, std::initializer_list<E> events = {}) {
    mpc::ProcessContext c;
    c.outputs = outp; c.numOutputs = 2; c.numFrames = n;
    c.midi = events.begin(); c.numMidiEvents = int(events.size());
    c.sampleRate = rate;
    c.transport.valid = true; c.transport.tempoValid = true; c.transport.bpm = bpm;
    c.transport.playing = playing; c.transport.ppqValid = playing; c.transport.ppqPos = ppq;
    const double t0 = cpuSeconds();
    { mpc::ScopedDenormalsOff denormalsOff; K->process(c); }           // as the framework does around every call
    spent += cpuSeconds() - t0;
    if (playing) ppq += n * bpm / (60.0 * rate);
    for (int j = 0; j < n; j++) {
        if (!(std::isfinite(Lb[j]) && std::isfinite(Rb[j]))) { check(false, "finite"); std::exit(1); }
        if (record) { tape.push_back(Lb[j]); tapeR.push_back(Rb[j]); }
    }
}
static void run(double seconds, int bs = 256) { for (long left = long(seconds * rate); left > 0; left -= bs) block(int(std::min<long>(bs, left))); }
static void setp(int id, float v) { K->set(id, v); }
static void fresh() {
    K.reset(new Keytarz());
    K->prepare(rate, 512);
    playing = false; ppq = 0; record = false; tape.clear(); tapeR.clear();
    // the tests start from the parameter defaults, not from program 11 (which the plugin loads)
    for (int j = 0; j <= kprog; j++) K->set(j, descriptor(j).def);
}
// a plain patch: one DCO, saw off, filter wide open, no chorus, instant envelope
static void plain() {
    fresh();
    setp(kchorus, 0); setp(kcutoff, 99); setp(kreso, 0); setp(kegint, 0); setp(ktrack, 0); setp(kvolume, 70);
    setp(kd1wave, 0); setp(kd1f0, 0); setp(kd1f1, 1); setp(kd1f2, 0); setp(kd1f3, 0);
    for (int i : {ke1att, ke1dec, ke1slp, ke1rel, ke3att, ke3rel}) setp(i, 0);
    setp(ke1bp, 31); setp(ke1sus, 31); setp(ke3bp, 31); setp(ke3sus, 31);
}
static double rms(const std::vector<float>& v, size_t a, size_t n) { double s = 0; for (size_t i = a; i < a + n && i < v.size(); i++) s += double(v[i]) * v[i]; return std::sqrt(s / n); }
static double goertzel(const std::vector<float>& v, size_t a, size_t n, double f) {      // amplitude of a component (Hann)
    double re = 0, im = 0, w = 0;
    for (size_t i = 0; i < n; i++) { const double h = 0.5 - 0.5 * std::cos(2 * M_PI * i / (n - 1)); w += h; const double p = 2 * M_PI * f * i / rate; re += h * v[a + i] * std::cos(p); im += h * v[a + i] * std::sin(p); }
    return 2 * std::sqrt(re * re + im * im) / w;
}
static void hold(std::initializer_list<int> notes, double secs, double settle = 0.3) {
    for (int n : notes) block(32, {E::noteOn(0, n, 100)});
    run(settle);
    record = true; tape.clear(); tapeR.clear(); run(secs); record = false;
}
// measured frequency by upward zero crossings
static double freqOf(const std::vector<float>& v) {
    int first = -1, last = 0, count = 0;
    for (size_t i = 1; i < v.size(); i++) if (v[i - 1] <= 0 && v[i] > 0) { if (first < 0) first = int(i); else count++; last = int(i); }
    return count > 0 ? count * rate / double(last - first) : 0;
}

static void footage() {
    // each footage alone: amplitude of its fundamental, square weights and saw weights (note 57 = A2: 16' = 55 Hz)
    for (int wave = 0; wave < 2; wave++) {
        double amp[4];
        for (int k = 0; k < 4; k++) {
            plain(); setp(kd1wave, float(wave)); setp(kd1f1, 0); setp(kd1f0 + k, 1);
            hold({57}, 1.0);
            amp[k] = goertzel(tape, 0, tape.size(), 110.0 * (1 << k));
        }
        std::printf("footage %s: 16' %.4f  8' %.4f  4' %.4f  2' %.4f  (rel 16': %.3f %.3f %.3f)\n", wave ? "saw" : "square",
                    amp[0], amp[1], amp[2], amp[3], amp[1] / amp[0], amp[2] / amp[0], amp[3] / amp[0]);
        if (wave == 0) for (int k = 1; k < 4; k++) check(std::fabs(amp[k] / amp[0] - 1) < 0.06, "square footages equal");
        else { check(std::fabs(amp[0] / amp[2] - 3.33) < 0.25, "saw 16' about 3x 4'"); check(amp[0] > amp[1] && amp[1] > amp[2] && amp[2] > amp[3], "saw falling"); }
    }
    // the four together in saw: a staircase, 16 steps down in one period of 16' (note 33: 16' = 27.5 Hz)
    plain(); setp(kd1wave, 1); for (int k = 0; k < 4; k++) setp(kd1f0 + k, 1);
    hold({45}, 1.0);
    const double per = rate / 55.0;
    size_t start = 1;
    for (size_t i = 100; i < 100 + size_t(per) * 2; i++) if (tape[i] - tape[i - 3] > 0.15f) { start = i + 3; break; }   // the big rise
    double step[16]; int falls = 0;
    for (int s = 0; s < 16; s++) { size_t a = start + size_t(per * (s + 0.3) / 16.0), b = start + size_t(per * (s + 0.7) / 16.0); double m = 0; for (size_t i = a; i < b; i++) m += tape[i]; step[s] = m / double(b - a); }
    for (int s = 1; s < 16; s++) if (step[s] < step[s - 1]) falls++;
    for (int q = 0; q < 16; q++) std::printf("%.3f ", step[q]); std::printf("\nstaircase: %d of 15 steps go down, top %.3f bottom %.3f\n", falls, step[0], step[15]);
    check(falls == 15, "staircase saw");
    // exact phase lock: the combined render equals the sum of the four alone
    std::vector<float> sum, all;
    for (int k = 0; k < 4; k++) { plain(); setp(kd1f1, 0); setp(kd1f0 + k, 1); record = true; block(32, {E::noteOn(0, 57, 100)}); run(0.5); if (sum.empty()) sum = tape; else for (size_t i = 0; i < sum.size(); i++) sum[i] += tape[i]; }
    plain(); for (int k = 0; k < 4; k++) setp(kd1f0 + k, 1); record = true; block(32, {E::noteOn(0, 57, 100)}); run(0.5); all = tape;
    double d = 0; for (size_t i = 8000; i < all.size(); i++) d = std::max(d, std::fabs(double(all[i]) - sum[i]));
    std::printf("phase lock: max difference of (all four) - (sum of singles) %.6f\n", d);
    check(d < 0.002, "footages phase locked");
}

static void aliasing() {
    plain(); setp(kd1wave, 1); for (int k = 0; k < 4; k++) setp(kd1f0 + k, 1);
    hold({96}, 0.8);
    const size_t n = 32768;
    const double f16 = 440.0 * std::pow(2.0, (96 - 69) / 12.0) / 2.0;
    std::vector<double> mag(n / 2);
    std::vector<std::complex<double>> a(n);
    for (size_t i = 0; i < n; i++) { const double x = 2 * M_PI * i / (n - 1); const double w = 0.35875 - 0.48829 * std::cos(x) + 0.14128 * std::cos(2 * x) - 0.01168 * std::cos(3 * x); a[i] = w * tape[i]; }
    for (size_t i = 1, j = 0; i < n; i++) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) for (size_t i = 0; i < n; i += len) { std::complex<double> wl = std::polar(1.0, -2 * M_PI / len), w = 1; for (size_t j = 0; j < len / 2; j++) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } }
    double top = 0, alias = 0, at = 0;
    for (size_t i = 20; i < n / 2; i++) { const double f = i * rate / n, m = std::abs(a[i]); const double h = f / f16, dist = std::fabs(h - std::floor(h + 0.5)) * f16; if (dist < 8 * rate / n) top = std::max(top, m); else if (f < 16000 && m > alias) { alias = m; at = f; } }
    std::printf("aliasing at C7 (all footages): worst non-harmonic below 16 kHz %.1f dB under the strongest partial (at %.0f Hz)\n", 20 * std::log10(alias / top), at);
    check(20 * std::log10(alias / top) < -45, "aliasing at C7");
}

static void envelopes() {
    const int steps[5] = {0, 8, 16, 24, 31};
    for (int k = 0; k < 5; k++) {
        const float sec = degSeconds(steps[k]), r = 1.0f / (sec * 44100);
        DegSet s{r, r, 0.0f, r, 1.0f, r};
        Deg d; d.on(); long ta = 0; while (d.stage == Deg::Attack && ta < 2000000) { d.step(s); ta++; }
        DegSet s2{1, r, 0.5f, r, 0.0f, r};                                   // decay to half
        Deg e; e.on(); e.step(s2); long td = 0; while (e.stage == Deg::Decay && td < 2000000) { e.step(s2); td++; }
        long ts = 0; while (e.stage == Deg::Slope && ts < 2000000) { e.step(s2); ts++; }      // slope down
        DegSet s3{1, 1, 0.25f, r, 0.75f, r};
        Deg f; f.on(); f.step(s3); f.step(s3); long tu = 0; while (f.stage == Deg::Slope && tu < 2000000) { f.step(s3); tu++; }
        DegSet s4{1, 1, 1, 1, 1, r};
        Deg g; g.on(); g.step(s4); g.step(s4); g.step(s4); g.off(); long tr = 0; while (g.stage != Deg::Off && tr < 2000000) { g.step(s4); tr++; }
        std::printf("DEG %2d: attack %.3f s  decay 1->.5 %.3f s  slope .5->0 %.3f s  slope up .25->.75 %.3f s  release %.3f s  (table %.3f s)\n",
                    steps[k], ta / 44100.0, td / 44100.0, ts / 44100.0, tu / 44100.0, tr / 44100.0, sec);
        check(std::fabs(ta / 44100.0 - sec) < sec * 0.02 + 0.001, "attack time");
        check(std::fabs(td / 44100.0 - sec / 2) < sec * 0.02 + 0.001, "decay is a rate");
        check(std::fabs(tu / 44100.0 - sec / 2) < sec * 0.02 + 0.001, "slope up");
        check(std::fabs(tr / 44100.0 - sec) < sec * 0.02 + 0.001, "release time");
    }
    // shape through the running plugin: attack 16 rises in a straight line
    plain(); setp(ke1att, 16); record = true; block(32, {E::noteOn(0, 57, 100)}); run(1.0);
    const double T = degSeconds(16);
    const double half = rms(tape, size_t(rate * T * 0.5) - 800, 1600), full = rms(tape, size_t(rate * 0.8), 8000);
    std::printf("DEG 16 through the plugin: level at half the attack time %.2f of full (linear = 0.5)\n", half / full);
    check(std::fabs(half / full - 0.52) < 0.12, "attack shape");
}

static void filter() {
    const double sr = 44100, fc = 1000;
    const float g = float(std::tan(M_PI * fc / sr)), G = g / (1 + g);
    auto gain = [&](double f, float k) {
        Ladder L; double p = 0; float peak = 0;
        for (int i = 0; i < 40000; i++) { const float x = 0.02f * float(std::sin(p)); p += 2 * M_PI * f / sr; const float y = L.run(x, G, k); if (i > 30000) peak = std::max(peak, std::fabs(y)); }
        return 20 * std::log10(peak / 0.02);
    };
    const double slope = gain(8000, 0) - gain(4000, 0);
    std::printf("filter: 4 kHz -> 8 kHz falls %.1f dB (24 dB/oct low-pass at 1 kHz)\n", -slope);
    check(slope < -22 && slope > -32, "24 dB per octave");
    for (int r : {0, 8, 15}) {
        const float k = r * (3.6f / 15);
        double best = -100, bf = 0, low = gain(60, k);
        for (double f = 300; f < 3000; f *= 1.02) { const double v = gain(f, k); if (v > best) { best = v; bf = f; } }
        std::printf("resonance %2d: low %.1f dB, peak %.1f dB at %.0f Hz (%.1f dB over the low end)\n", r, low, best, bf, best - low);
        if (r == 15) check(best - low > 15, "resonance strong");
        if (r == 0) check(best - low < 0.5, "no peak at 0");
    }
    // never self-oscillates: a click, then silence, at full resonance
    double worst = 0;
    for (double f : {50.0, 200.0, 1000.0, 5000.0, 15000.0}) {
        const float gg = float(std::tan(M_PI * f / sr)); Ladder L; double late = 0;
        for (int i = 0; i < 44100 * 6; i++) { const float y = L.run(i == 0 ? 1.0f : 0.0f, gg / (1 + gg), 3.6f); if (i > 44100 * 5) late = std::max(late, double(std::fabs(y))); }
        worst = std::max(worst, late);
    }
    std::printf("self-oscillation: 5 s after a click at full resonance the output is %.2e\n", worst);
    check(worst < 1e-6, "no self oscillation");
}

static void triggers() {
    for (int multi = 0; multi < 2; multi++) {
        plain(); setp(ktrig, float(multi)); setp(ke3att, 14); setp(ke3bp, 0); setp(ke3sus, 0); setp(ke3dec, 8); setp(ke3slp, 8);
        block(64, {E::noteOn(0, 60, 100)}); run(1.0);
        const float before = K->engine.deg3.v;
        block(64, {E::noteOn(0, 64, 100)}); run(0.05);
        const float after = K->engine.deg3.v;
        std::printf("trigger %s: DEG3 level before a second key %.3f, after %.3f\n", multi ? "multi" : "single", before, after);
        if (multi) check(after > before + 0.2f, "multi restarts"); else check(after <= before + 1e-3f, "single does not restart");
        block(64, {E::noteOff(0, 60), E::noteOff(0, 64)}); run(0.2); block(64, {E::noteOn(0, 65, 100)}); run(0.05);
        check(K->engine.deg3.v > 0.2f, "after all keys up it starts again");
    }
}

static void voices() {
    for (int dbl = 0; dbl < 2; dbl++) {
        plain(); setp(kmode, float(dbl)); setp(kd2level, 31); block(32);
        for (int n = 0; n < 10; n++) block(256, {E::noteOn(0, 48 + n, 100)});
        run(0.3);
        std::printf("%s: %d voices sound with 10 keys down\n", dbl ? "Double" : "Whole", K->engine.activeVoices());
        check(K->engine.activeVoices() == (dbl ? 4 : 8), "voice count");
    }
    plain(); setp(kcutoff, 70);
    record = true;
    for (int n = 0; n < 8; n++) block(32, {E::noteOn(0, 40 + n * 3, 100)});
    run(0.5);
    const size_t at = tape.size();
    auto jump = [&](size_t a, size_t b) { double m = 0; for (size_t i = a + 1; i < b && i < tape.size(); i++) m = std::max(m, std::fabs(double(tape[i]) - tape[i - 1])); return m; };
    const double steady = jump(at - 8000, at);
    block(32, {E::noteOn(0, 80, 100)}); run(0.1);
    const double steal = jump(at, at + 2000);
    std::printf("stealing: largest sample step %.3f while steady, %.3f around the taken voice (x%.2f)\n", steady, steal, steal / steady);
    check(steal < steady * 1.35, "no click when a voice is taken");
}

static void detune() {
    double base = 0;
    for (int d = 0; d < 4; d++) {
        plain(); setp(kmode, 1); setp(kd1level, 0); setp(kd2level, 31); setp(kd2wave, 0); setp(kd2f1, 1); setp(kd2det, float(d));
        setp(ke2att, 0); setp(ke2bp, 31); setp(ke2sus, 31); block(32);
        hold({69}, 4.0);
        const double f = freqOf(tape);
        if (!d) base = f;
        const double c = 1200 * std::log2(f / base);
        std::printf("detune %d: %.3f Hz, %.2f cents\n", d, f, c);
        static const double want[4] = {0, -7, -13, -20};
        check(std::fabs(c - want[d]) < 0.6, "detune cents");
    }
    plain(); setp(kmode, 1); setp(kd1level, 0); setp(kd2level, 31); setp(kd2det, 0); setp(kd2int, 7); setp(kd2f1, 1); setp(ke2att, 0); setp(ke2bp, 31); setp(ke2sus, 31); block(32);
    hold({69}, 2.0);
    std::printf("interval 7: %.2f Hz (want %.2f)\n", freqOf(tape), 440 * std::pow(2, 7 / 12.0));
    check(std::fabs(freqOf(tape) - 440 * std::pow(2, 7 / 12.0)) < 1.0, "interval");
    plain(); hold({69}, 1.0);
    std::printf("tuning: note 69 on 8' = %.2f Hz\n", freqOf(tape));
    check(std::fabs(freqOf(tape) - 440) < 0.3, "A = 440");
}

static void chorus() {
    plain(); setp(kchorus, 1); hold({93}, 10.0, 0.5);
    // short-time level wobbles with the delay sweep: find its period
    const size_t w = size_t(rate * 0.01);
    std::vector<double> env; for (size_t i = 0; i + w < tape.size(); i += w) env.push_back(rms(tape, i, w));
    double mean = 0; for (double v : env) mean += v; mean /= env.size(); for (double& v : env) v -= mean;
    double best = -1e9; int lag = 0;
    for (int l = 100; l < 250; l++) { double s = 0; for (size_t i = 0; i + l < env.size(); i++) s += env[i] * env[i + l]; s /= env.size() - l; if (s > best) { best = s; lag = l; } }
    double diff = 0; for (size_t i = 0; i < tape.size(); i++) diff += std::pow(tape[i] - tapeR[i], 2);
    std::printf("chorus: level pattern repeats every %.2f s (0.6 Hz = 1.67 s), L-R difference %.1f dB of L, delay 7.2 +/- 2.4 ms opposite sides\n",
                lag * 0.01, 10 * std::log10(diff / tape.size() / std::pow(rms(tape, 0, tape.size()), 2)));
    check(diff > 1e-4, "stereo chorus");
    plain(); hold({57}, 1.0);
    double d2 = 0; for (size_t i = 0; i < tape.size(); i++) d2 = std::max(d2, std::fabs(double(tape[i]) - tapeR[i]));
    check(d2 == 0, "mono without chorus and spread");
}

static void sequencer() {
    plain(); setp(kwrite, 1); block(64);
    block(64, {E::noteOn(0, 60, 100)}); block(64, {E::noteOff(0, 60)});
    block(64, {E::noteOn(0, 64, 100), E::noteOn(0, 67, 100)});
    setp(kstep, 1); run(0.3); // a tie while the chord is held
    block(64, {E::noteOff(0, 64), E::noteOff(0, 67)});
    setp(kstep, 1); run(0.3); // a rest
    block(64, {E::noteOn(0, 72, 100)}); block(64, {E::noteOff(0, 72)});
    setp(kwrite, 0); block(64);
    std::printf("recorded: %d steps, %d events (note, 2-note chord, tie, rest, note = 5 steps, 6 events)\n", K->seq.count, K->seq.events);
    check(K->seq.count == 5 && K->seq.events == 6, "recording");
    // 256 events at most
    { Sequence q; uint8_t c[4] = {60, 64, 67, 72}; int n = 0; while (q.notes(c, 4)) n++; std::printf("capacity: %d four-note chords, %d events\n", n, q.events); check(n == 64 && q.events == 256, "256 events"); }
    // timing over 5 minutes at Speed 40 = 120 BPM
    setp(kspeed, 40); setp(kstart, 1);
    long changes = 0; long long last = -2; const long total = long(300 * rate);
    for (long done = 0; done < total; done += 256) { block(256); if (K->lastStep != last) { last = K->lastStep; changes++; } }
    std::printf("free run: %ld step changes in %.2f s at 120 BPM (expected %ld)\n", changes, total / rate, long(total / rate * 8) + 1);
    check(std::labs(changes - (long(total / rate * 8) + 1)) <= 1, "5 minute timing");
    setp(kstart, 0); block(256); run(1.0);
    check(K->engine.activeVoices() == 0, "no stuck notes on stop");
    // MPC clock: song position, with a jump
    setp(ksync, 1); setp(kstart, 1); playing = true; bpm = 133; ppq = 0;
    int bad = 0;
    for (int i = 0; i < 4000; i++) {
        if (i == 2000) ppq = 37.31;
        const double p = ppq;
        block(256);
        const long long want = (long long)std::floor((p + 255 * bpm / 60 / rate) * 4);
        if (std::llabs(K->lastStep - want) > 1) bad++;
    }
    std::printf("MPC clock: %d blocks out of 4000 more than one step from floor(ppq x 4), including a jump\n", bad);
    check(bad == 0, "song position");
    playing = false; block(256); run(1.0);
    check(K->engine.activeVoices() == 0, "transport stop releases");
}

static void chordMemory() {
    plain();
    block(32, {E::noteOn(0, 60, 100), E::noteOn(0, 64, 100), E::noteOn(0, 67, 100)});
    run(0.1); setp(kkeymode, 1); block(64);
    block(32, {E::noteOff(0, 60), E::noteOff(0, 64), E::noteOff(0, 67)}); run(0.5);
    block(32, {E::noteOn(0, 48, 100)}); run(0.1);
    int notes[8], n = 0; for (auto& v : K->engine.voice) if (v.used && v.held) notes[n++] = v.note;
    std::sort(notes, notes + n);
    std::printf("chord memory: one key (48) plays %d notes: %d %d %d\n", n, n > 0 ? notes[0] : 0, n > 1 ? notes[1] : 0, n > 2 ? notes[2] : 0);
    check(n == 3 && notes[0] == 48 && notes[1] == 52 && notes[2] == 55, "chord memory");
    block(32, {E::noteOn(0, 53, 100)}); run(0.1);
    n = 0; for (auto& v : K->engine.voice) if (v.used && v.held) notes[n++] = v.note;
    std::sort(notes, notes + n); check(n == 3 && notes[0] == 53, "last note priority");
    block(32, {E::noteOff(0, 53)}); run(0.1);
    n = 0; for (auto& v : K->engine.voice) if (v.used && v.held) notes[n++] = v.note;
    std::sort(notes, notes + n); check(n == 3 && notes[0] == 48, "back to the key still held");
    block(32, {E::noteOff(0, 48)});
    // Hold
    plain(); setp(khold, 1); block(32, {E::noteOn(0, 60, 100)}); run(0.1); block(32, {E::noteOff(0, 60)}); run(1.0);
    check(K->engine.activeVoices() == 1, "hold keeps the note");
    setp(khold, 0); run(0.5); check(K->engine.activeVoices() == 0, "hold off lets go");
    std::printf("hold: a released key keeps sounding until Hold goes off\n");
}

static void stateTrip() {
    plain(); setp(kwrite, 1); block(64);
    for (int i = 0; i < 40; i++) { block(64, {E::noteOn(0, 48 + i % 24, 100)}); block(64, {E::noteOff(0, 48 + i % 24)}); }
    setp(kwrite, 0); block(64);
    block(32, {E::noteOn(0, 60, 100), E::noteOn(0, 63, 100)}); setp(kkeymode, 1); block(64); setp(kcutoff, 41);
    const std::vector<uint8_t> a = K->internalSaveState();
    fresh(); K->internalLoadState(a.data(), a.size()); K->reset(); block(64);
    const std::vector<uint8_t> b = K->internalSaveState();
    std::printf("state: %zu bytes, %d steps, %d-note chord, identical after a round trip: %s\n", b.size(), K->seq.count, K->chord.n, a == b ? "yes" : "no");
    check(K->seq.count == 40 && K->chord.n == 2 && K->getInt(kcutoff) == 41, "state restored");
}

// ---- regressions, one per fault found in review --------------------------------------------------------------------
static float peakOver(double seconds) {
    tape.clear(); tapeR.clear(); record = true; run(seconds); record = false;
    float p = 0; for (float x : tape) p = std::max(p, std::fabs(x)); tape.clear(); tapeR.clear(); return p;
}
static bool silentRest() { return K->engine.activeVoices() == 0 && K->engine.deg3.stage == Deg::Off; }
static void eight(bool on, int bs = 64) {
    for (int i = 0; i < 8; i++) block(bs, {on ? E::noteOn(0, 48 + i, 100) : E::noteOff(0, 48 + i)});
}
static void regressions() {
    // 1: a voice taken and every key let go within the 3 ms fade: the noise must stop
    plain(); setp(knoise, 15); setp(ke3sus, 31); eight(true); run(0.2);
    block(32, {E::noteOn(0, 80, 100)});
    block(32, {E::noteOff(0, 48), E::noteOff(0, 49), E::noteOff(0, 50), E::noteOff(0, 51), E::noteOff(0, 52), E::noteOff(0, 53), E::noteOff(0, 54), E::noteOff(0, 55), E::noteOff(0, 80)});
    run(1.0); float p = peakOver(0.5);
    std::printf("R1 steal then all keys up: peak after 1 s %.5f, filter envelope stage %d\n", p, K->engine.deg3.stage);
    check(silentRest() && p < 1e-4f, "R1 no stuck noise");
    // 2: the sequencer's notes released while one of them is still waiting for its voice
    plain(); K->engine.s.dbl = false; run(0.05);
    for (int i = 0; i < 8; i++) K->engine.noteOn(48 + i, 0.8f, 1);
    run(0.2); K->engine.noteOn(80, 0.8f, 1); K->engine.releaseTag(1); run(1.0); p = peakOver(0.5);
    std::printf("R2 release with a stolen voice waiting: %d voices still sounding, peak %.5f\n", K->engine.activeVoices(), p);
    check(silentRest() && p < 1e-4f, "R2 no stuck stolen voice");
    // 3: chord memory and Hold, and the pedal
    plain(); block(32, {E::noteOn(0, 60, 100), E::noteOn(0, 67, 100)}); run(0.1); setp(khold, 1); run(0.05); setp(kkeymode, 1); run(0.05);
    const int hold = K->getInt(khold);
    block(32, {E::noteOff(0, 60), E::noteOff(0, 67)}); run(0.1); block(32, {E::noteOn(0, 50, 100)}); run(0.1); block(32, {E::noteOff(0, 50)}); run(0.1);
    setp(khold, 0); run(1.0); p = peakOver(0.5);
    std::printf("R3 Hold, then Chord Memory: Hold reads %d with Chord on, peak after release %.5f\n", hold, p);
    check(hold == 0 && p < 1e-4f, "R3 hold off in chord memory, no drone");
    plain(); setp(kkeymode, 1); run(0.05); block(32, {E::cc(0, 64, 127)}); block(32, {E::noteOn(0, 50, 100)}); run(0.1);
    block(32, {E::noteOff(0, 50)}); run(0.2); const float held = peakOver(0.2); block(32, {E::cc(0, 64, 0)}); run(1.0); p = peakOver(0.5);
    std::printf("R3 pedal in Chord Memory: held %.3f, after pedal up %.5f\n", held, p);
    check(held > 0.005f && p < 1e-4f, "R3 pedal in chord memory");
    // 4: Trigger Single in Chord Memory: a second key while one is down does not restart DEG3 or the MG delay
    plain(); setp(ke3dec, 8); setp(ke3bp, 10); setp(ke3slp, 8); setp(ke3sus, 10); setp(kkeymode, 1); run(0.05);
    block(32, {E::noteOn(0, 50, 100)}); run(0.5); const int before = K->engine.deg3.stage;
    block(32, {E::noteOn(0, 55, 100)}); const int after = K->engine.deg3.stage; const float level = K->engine.deg3.v;
    run(0.3); block(32, {E::noteOff(0, 55)}); const int back = K->engine.deg3.stage;
    std::printf("R4 chord memory, Single: DEG3 stage %d before, %d after a second key (level %.2f), %d going back\n", before, after, level, back);
    check(before == Deg::Sustain && after == Deg::Sustain && back == Deg::Sustain, "R4 single trigger in chord memory");
    // 5: MG delay also holds back the wheel and pressure
    auto shot = [&](float wheel) {
        plain(); setp(kmgdly, 15); setp(kmgfreq, 12); run(0.05); block(32, {E::cc(0, 1, int(wheel * 127)), E::cc(0, 2, int(wheel * 127))});
        record = true; block(32, {E::noteOn(0, 60, 100)}); run(1.5); record = false; return tape;
    };
    const auto w0 = shot(0), w1 = shot(1);
    double d = 0; for (size_t i = 0; i < w0.size(); i++) d = std::max(d, std::fabs(double(w0[i]) - w1[i]));
    std::printf("R5 MG delay 4 s: wheel and pressure change the first 1.5 s by %.5f\n", d);
    check(d < 1e-6, "R5 delay holds wheel and pressure back");
    // 6: a new instance is program 11, value for value
    K.reset(new Keytarz()); int differ = 0;
    { Keytarz other; other.setProgram(0); for (int j = 0; j <= kprog; j++) if (std::fabs(K->get(j) - other.get(j)) > 0.5f) differ++; }
    std::printf("R6 new instance against program 11: %d values differ\n", differ);
    check(differ == 0, "R6 start state");
    // 7: the delay line holds 800 ms at every rate, also when the rate changes without prepare()
    for (double r : {44100.0, 96000.0, 192000.0}) {
        rate = r; plain(); setp(kdtime, 800); setp(kdmix, 100); setp(kdfb, 90);
        block(32, {E::noteOn(0, 60, 100)}); run(1.2); block(32, {E::noteOff(0, 60)}); const float echo = peakOver(1.0);
        std::printf("R7 %6.0f Hz, 800 ms: line %zu samples for %.0f needed, echo peak %.3f\n", r, K->engine.delaySize(), 0.8 * r, echo);
        check(K->engine.delaySize() > size_t(0.8 * r) && echo > 0.001f && echo <= 1.0f, "R7 delay length");
    }
    rate = 44100; plain(); rate = 192000; setp(kdtime, 800); setp(kdmix, 100); block(32, {E::noteOn(0, 60, 100)}); const float odd = peakOver(1.0);
    check(odd <= 1.0f, "R7 rate change without prepare");
    rate = 44100;
    // 8: a state load does not touch the sequence before the audio thread takes it, and a save before then returns it
    plain(); setp(kwrite, 1); block(64); for (int i = 0; i < 6; i++) { block(64, {E::noteOn(0, 50 + i, 100)}); block(64, {E::noteOff(0, 50 + i)}); }
    setp(kwrite, 0); block(64);
    const std::vector<uint8_t> a = K->internalSaveState();
    fresh(); block(64); K->internalLoadState(a.data(), a.size());
    const int early = K->seq.count; const bool same = K->internalSaveState() == a; block(64);
    std::printf("R8 load while running: %d steps before the next block, %d after; save in between is identical: %s\n", early, K->seq.count, same ? "yes" : "no");
    check(early == 0 && K->seq.count == 6 && same, "R8 state handover");
    // 9: START/STOP while writing steps back one
    plain(); setp(kwrite, 1); block(64); for (int i = 0; i < 4; i++) { block(64, {E::noteOn(0, 50 + i, 100)}); block(64, {E::noteOff(0, 50 + i)}); }
    setp(kstart, 1); run(0.3); const int one = K->seq.count, st = K->getInt(kstart);
    setp(kstart, 1); run(0.3); const int two = K->seq.count;
    block(64, {E::noteOn(0, 70, 100)}); block(64, {E::noteOff(0, 70)});
    std::printf("R9 START/STOP while writing: 4 steps, then %d, then %d, next note gives %d; start reads %d\n", one, two, K->seq.count, st);
    check(one == 3 && two == 2 && K->seq.count == 3 && st == 0 && K->seq.step[2].note[0] == 70, "R9 step back");
    // PROG / PARA: two number keys choose a program, held notes stay, PARA goes back to choosing parameters
    plain(); auto press = [&](int k) { setp(knum1 + k - 1, 1); run(0.2); };
    block(64, {E::noteOn(0, 60, 100)}); setp(kprogpara, 1); run(0.05); press(3); press(5);
    const int prog = K->currentProgram(), win = K->getInt(kprog), snd = K->engine.activeVoices(); const float ring = peakOver(0.3);
    Keytarz ref; ref.setProgram(20); int wrong = 0; for (int j = 0; j <= kprog; j++) if (std::fabs(K->get(j) - ref.get(j)) > 0.5f) wrong++;
    const int sel = K->getInt(ksel); setp(kprogpara, 0); run(0.05); press(1); press(7);
    std::printf("PROG 3 then 5: program %d (window value %d), %d note held, peak %.3f, %d values differ; PARA 1 then 7 shows number %d\n",
                prog, win, snd, ring, wrong, kNumber[K->getInt(ksel)]);
    check(prog == 20 && win == 20 && snd >= 1 && ring > 0.001f && wrong == 0 && K->currentProgram() == 20 && kNumber[K->getInt(ksel)] == 17 && sel >= 0, "R10 program keys");
    block(64, {E::noteOff(0, 60)});
}

// ---- figures for docs/ACCURACY.md ------------------------------------------------------------------------------------
static double peakHz(const std::vector<float>& v, double lo, double hi) {
    double best = -1, at = 0;
    for (double f = lo; f <= hi; f *= 1.015) {
        const double w = 2 * M_PI * f / rate, c = 2 * std::cos(w); double sum = 0;
        for (size_t o = 0; o + 2048 <= v.size(); o += 2048) {
            double a = 0, b = 0; for (size_t i = 0; i < 2048; i++) { const double n = v[o + i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / 2048)) + c * a - b; b = a; a = n; }
            sum += a * a + b * b - c * a * b;
        }
        if (sum > best) { best = sum; at = f; }
    }
    return at;
}
static double peakOf(int note, int cut, int track, int egint) {
    plain(); setp(kd1level, 0); setp(knoise, 15); setp(kreso, 15); setp(kcutoff, float(cut)); setp(ktrack, float(track)); setp(kegint, float(egint));
    setp(ke3att, 0); setp(ke3bp, 31); setp(ke3sus, 31); block(32, {E::noteOn(0, note, 100)}); run(0.5);
    record = true; run(6.0); record = false; const double f = peakHz(tape, 60, 12000); tape.clear(); tapeR.clear();
    block(32, {E::noteOff(0, note)}); return f;
}
static void measure() {
    auto hz = [&](int oct, int tune, int bend) {
        plain(); setp(kd1oct, float(oct)); setp(ktune, float(tune)); setp(kbend, float(bend));
        if (bend) { E up; up.size = 3; up.data[0] = 0xE0; up.data[1] = up.data[2] = 127; block(32, {up}); run(0.05); }
        hold({69}, 3.0); const double f = freqOf(tape); tape.clear(); tapeR.clear(); return f;
    };
    const double a = hz(1, 0, 0);
    std::printf("octave LOW / MID / HIGH: %.2f / %.2f / %.2f Hz\n", hz(0, 0, 0), a, hz(2, 0, 0));
    std::printf("tune -50 / +50: %.1f / %.1f cents\n", 1200 * std::log2(hz(1, -50, 0) / a), 1200 * std::log2(hz(1, 50, 0) / a));
    std::printf("bend range 12, lever full up: %.2f semitones; range 2: %.2f\n", 12 * std::log2(hz(1, 0, 12) / a), 12 * std::log2(hz(1, 0, 2) / a));
    // manual p.18: DECAY 31, Break Point 30 / 29 / 25 / 20 takes about 0.5 / 1.2 / 3 / 5 s
    const int bp[4] = {30, 29, 25, 20}; const double want[4] = {0.5, 1.2, 3, 5};
    for (int i = 0; i < 4; i++) {
        plain(); setp(ke1att, 0); setp(ke1dec, 31); setp(ke1bp, float(bp[i])); setp(ke1slp, 31); setp(ke1sus, float(bp[i]));
        block(32, {E::noteOn(0, 60, 100)}); double t = 0; while (K->engine.voice[0].env[0].stage <= Deg::Decay && t < 20) { block(32); t += 32 / rate; }
        std::printf("DECAY 31 to break point %d: %.2f s (manual %.1f)\n", bp[i], t, want[i]);
    }
    for (int tr = 0; tr < 3; tr++) {
        const double a = peakOf(48, 50, tr, 0), b = peakOf(72, 50, tr, 0);
        std::printf("keyboard track %d: resonant peak %.0f Hz at note 48, %.0f Hz at note 72: %.2f octaves for 2 octaves of keys\n", tr, a, b, std::log2(b / a));
    }
    const double e0 = peakOf(60, 30, 0, 0);
    for (int eg : {3, 7}) { const double f = peakOf(60, 30, 0, eg); std::printf("EG INT %2d, envelope at full: peak %.0f Hz, %.2f octaves over EG INT 0 (%.0f Hz)\n", eg, f, std::log2(f / e0), e0); }
    for (int fr : {0, 8, 15}) {
        plain(); setp(kmgfreq, float(fr)); setp(kmgdco, 15); hold({69}, 12.0);
        std::vector<double> when, hz; double last = -1;
        for (size_t i = 1; i < tape.size(); i++) if (tape[i - 1] <= 0 && tape[i] > 0) {
            const double t = (i - 1 + tape[i - 1] / double(tape[i - 1] - tape[i])) / rate;
            if (last >= 0) { when.push_back(t); hz.push_back(1.0 / (t - last)); }
            last = t;
        }
        double lo = 1e9, hi = 0; for (double f : hz) { lo = std::min(lo, f); hi = std::max(hi, f); }
        const double mid = std::sqrt(lo * hi); double first = -1, end = 0; int n = 0; bool above = false;
        for (size_t i = 0; i < hz.size(); i++) {
            const bool now = above ? hz[i] > mid * 0.999 : hz[i] > mid * 1.001;
            if (now && !above) { if (first < 0) first = when[i]; else n++; end = when[i]; }
            above = now;
        }
        std::printf("MG frequency %2d, DCO 15: %.2f Hz, pitch %.1f .. %.1f Hz (%+.2f / %+.2f semitones)\n", fr, n > 0 ? n / (end - first) : 0, lo, hi,
                    12 * std::log2(lo / 440), 12 * std::log2(hi / 440));
        tape.clear(); tapeR.clear();
    }
}

static void sameAcross() {
    auto render = [&](int bs) {
        plain(); setp(kchorus, 1); setp(kmgdco, 6); setp(ke1att, 10);
        std::vector<float> out; record = true;
        block(1, {E::noteOn(0, 57, 100)}); for (long left = 20000; left > 0; left -= bs) block(int(std::min<long>(bs, left)));
        return tape;
    };
    const auto a = render(64), b = render(512), c = render(1);
    double d1 = 0, d2 = 0; for (size_t i = 0; i < 16000; i++) { d1 = std::max(d1, std::fabs(double(a[i]) - b[i])); d2 = std::max(d2, std::fabs(double(a[i]) - c[i])); }
    std::printf("block size 1 / 64 / 512: largest difference %.2e\n", std::max(d1, d2));
    check(d1 < 1e-6 && d2 < 1e-6, "same at every block size");
    double lv[3]; int k = 0;
    for (double r : {44100.0, 48000.0, 96000.0}) { rate = r; plain(); hold({57}, 1.0); lv[k++] = 20 * std::log10(rms(tape, 0, tape.size())); }
    rate = 44100;
    std::printf("level at 44.1 / 48 / 96 kHz: %.2f %.2f %.2f dB\n", lv[0], lv[1], lv[2]);
    check(std::fabs(lv[0] - lv[1]) < 0.3 && std::fabs(lv[0] - lv[2]) < 0.3, "rates sound alike");
    plain(); record = true; run(1.0);
    double peak = 0; for (float v : tape) peak = std::max(peak, std::fabs(double(v)));
    check(peak == 0, "no notes is silence");
}

static void knobs() {                                                  // every sound parameter moves without a jump
    double worst = 0; int worstAt = 0;
    fresh(); K->setProgram(0); K->reset(); block(32, {E::noteOn(0, 52, 100)}); run(1.0);
    record = true; run(0.5);
    double steady = 0; for (size_t i = 1; i < tape.size(); i++) steady = std::max(steady, std::fabs(double(tape[i]) - tape[i - 1]));
    for (int p = 0; p < kSound; p++) {
        fresh(); K->setProgram(0); K->reset(); block(32, {E::noteOn(0, 52, 100)}); run(1.0);
        record = true; const mpc::Param& d = K->param(p);
        for (int i = 0; i <= 12; i++) { K->set(p, d.min + (d.max - d.min) * float(i % 2 ? i : 12 - i) / 12.0f); run(0.02); }
        double j = 0; for (size_t i = 1; i < tape.size(); i++) j = std::max(j, std::fabs(double(tape[i]) - tape[i - 1]));
        if (j / steady > worst) { worst = j / steady; worstAt = p; }
    }
    std::printf("knobs thrown about: largest sample step is %.1fx the steady one (%s)\n", worst, K->param(worstAt).name.c_str());
}

static void stress() {
    uint32_t r = 7;
    auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return int(r % uint32_t(n)); };
    for (double sr : {44100.0, 96000.0}) {
        rate = sr; fresh();
        double peak = 0; record = false;
        for (int i = 0; i < 1500; i++) {
            const int p = rnd(Count);
            if (p < kprog || (p >= kkeymode && p <= ksync)) K->setNormalised(p, rnd(1001) / 1000.0f);
            const int n = 30 + rnd(70);
            block(1 + rnd(512), {rnd(3) ? E::noteOn(0, n, 1 + rnd(127)) : E::noteOff(0, 30 + rnd(70)), E::cc(0, 1, rnd(128))});
            for (int j = 0; j < 64; j++) peak = std::max(peak, double(std::fabs(Lb[j])));
        }
        std::printf("random stress at %.0f Hz: peak %.2f, finite\n", sr, peak);
        check(peak <= 1.0, "bounded");
    }
    rate = 44100;
}

static void wavFile(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return;
    uint32_t bytes = uint32_t(tape.size() * 4), sr = uint32_t(rate);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 4, 1, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 8, 1, f); u32(16); u16(1); u16(2);
    u32(sr); u32(sr * 4); u16(4); u16(16); std::fwrite("data", 4, 1, f); u32(bytes);
    for (size_t i = 0; i < tape.size(); i++) { u16(uint16_t(int16_t(std::max(-1.f, std::min(1.f, tape[i])) * 32767))); u16(uint16_t(int16_t(std::max(-1.f, std::min(1.f, tapeR[i])) * 32767))); }
    std::fclose(f);
}

// every program: four notes, then release. Loudness (RMS of the played part) and peak go to build/levels_K.txt.
static void programs(int part, int parts, bool wav) {
    FILE* out = std::fopen(("build/levels_" + std::to_string(part) + ".txt").c_str(), "w");
    fresh();
    const int total = K->numPrograms();
    for (int i = part; i < total; i += parts) {
        fresh(); K->setProgram(i); K->reset(); run(0.05);
        const std::string name = K->programName(i);
        record = true;
        const int root = name.find("Bass") != std::string::npos || name.find("Floor") != std::string::npos || name.find("Thumb") != std::string::npos || name.find("Acid") != std::string::npos ? 36 : 52;
        block(64, {E::noteOn(0, root, 100), E::noteOn(0, root + 7, 100), E::noteOn(0, root + 12, 100), E::noteOn(0, root + 16, 100)});
        run(3.0);
        const size_t on = tape.size();
        block(64, {E::noteOff(0, root), E::noteOff(0, root + 7), E::noteOff(0, root + 12), E::noteOff(0, root + 16)});
        run(16.0);
        double loud = 0, peak = 0;
        const size_t w = size_t(rate * 0.4);
        for (size_t a = 0; a + w <= on; a += w / 4) loud = std::max(loud, rms(tape, a, w) * 0.5 + rms(tapeR, a, w) * 0.5);
        for (size_t j = 0; j < tape.size(); j++) peak = std::max(peak, double(std::max(std::fabs(tape[j]), std::fabs(tapeR[j]))));
        const double tail = rms(tape, tape.size() - size_t(rate), size_t(rate));
        const double db = 20 * std::log10(loud + 1e-9);
        std::fprintf(out, "LEVEL\t%s\t%.2f\t%.3f\t%.6f\n", name.c_str(), db, peak, tail);
        if (loud < 0.003) { std::printf("FAIL silent program %s\n", name.c_str()); fails++; }
        if (tail > 0.003) { std::printf("FAIL program %s still sounds 15 s after release (%.4f)\n", name.c_str(), tail); fails++; }
        if (wav && (i == 0 || i == 8 || i == 24 || i == 32 || i == 56)) { tape.resize(size_t(6 * rate)); tapeR.resize(size_t(6 * rate)); wavFile("build/demos/demo" + std::to_string(i) + ".wav"); }
    }
    std::fclose(out);
}

static void speed() {
    fresh();
    double worst = 0; std::string who;
    for (int i = 0; i < K->numPrograms(); i += 1) {
        double pc = 1e9;                                   // the cost is the fastest of three runs: the PC is shared
        for (int r = 0; r < 3; r++) {
            fresh(); K->setProgram(i); K->reset();
            setp(kmode, K->getInt(kmode)); spent = 0;
            for (int n = 0; n < 8; n++) block(64, {E::noteOn(0, 40 + 5 * n, 100)});
            for (int k = 0; k < 172; k++) block(256);
            pc = std::min(pc, 100 * spent / (173 * 256 / rate));
        }
        if (pc > worst) { worst = pc; who = K->programName(i); }
    }
    double all = 1e9;
    for (int r = 0; r < 3; r++) {
        fresh(); setp(kmode, 1); setp(kspread, 100); setp(kdrive, 50); setp(kfm, 50); setp(kdmix, 40); setp(kchorus, 1);
        for (int k = 0; k < 4; k++) { setp(kd1f0 + k, 1); setp(kd2f0 + k, 1); }
        spent = 0; for (int n = 0; n < 8; n++) block(64, {E::noteOn(0, 40 + 5 * n, 100)}); for (int k = 0; k < 862; k++) block(256);
        all = std::min(all, 100 * spent / (870 * 256 / rate));
    }
    std::printf("CPU: worst program %.2f %% of one core (%s), everything on %.2f %%\n", worst, who.c_str(), all);
    check(worst < 3.0 && all < 3.0, "cpu");
}

// values of every parameter after a program has settled, for the skin previews
static void show() {
    fresh(); run(4.0);
    for (int i = 0; i < K->numParams(); i++) std::printf("%d\t%g\t%s\n", i, double(K->get(i)), K->displayText(i).c_str());
}
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string mode = argc > 1 ? argv[1] : "core";
    bool wav = false; for (int i = 1; i < argc; i++) wav = wav || std::string(argv[i]) == "--wav";
    if (mode == "measure") { measure(); return 0; }
    if (mode == "regress") { regressions(); std::printf(fails ? "%d checks FAILED\n" : "ok\n", fails); return fails != 0; }
    if (mode == "show") { show(); return 0; }
    if (mode == "core") { footage(); aliasing(); envelopes(); filter(); triggers(); voices(); detune(); chorus(); sequencer(); chordMemory(); stateTrip(); regressions(); sameAcross(); knobs(); stress(); }
    else if (mode == "programs") programs(std::atoi(argv[2]), std::atoi(argv[3]), wav);
    else speed();
    std::printf(fails ? "%d checks FAILED\n" : "ok\n", fails);
    return fails ? 1 : 0;
}
