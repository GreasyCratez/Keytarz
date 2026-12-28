// Keytarz engine: the sound, no host in here.
//
//   notes -> up to 8 oscillators (Whole: 8 voices of one DCO, Double: 4 voices of two) -> each DCO is four squares, 16' 8' 4' 2',
//   divided down from one phase (exact lock), band-limited at 2x the sample rate, times its own six-stage envelope (DEG1 / DEG2)
//   -> all of them, plus noise times DEG3, into ONE four-pole low-pass (cutoff = panel + DEG3 + MG + the highest note) -> drive
//   -> chorus -> delay (ours) -> volume.
//
// Control values are read once per 32-sample tick, so the host's block size cannot change the sound.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace kz {

constexpr int kTick = 32, kVoices = 8, kMaxChord = 8;
constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

struct Rng {
    uint32_t s = 0x1234567u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(int32_t(s)) * (1.0f / 2147483648.0f); }
};

// ------------------------------------------------------------------------------------------------- the six-stage envelope
struct DegSet { float att, dec, bp, slp, sus, rel; };                 // times as per-sample rates, levels 0..1

struct Deg {
    enum Stage { Off, Attack, Decay, Slope, Sustain, Release };
    int stage = Off;
    float v = 0;
    void on() { stage = Attack; }                                     // from where it is: no jump
    void off() { if (stage != Off) stage = Release; }
    void kill() { stage = Off; v = 0; }
    float step(const DegSet& s) {
        switch (stage) {
        case Attack: v += s.att; if (v >= 1.0f) { v = 1.0f; stage = Decay; } break;
        case Decay: v -= s.dec; if (v <= s.bp) { v = s.bp; stage = Slope; } break;
        case Slope:
            if (v < s.sus) { v += s.slp; if (v >= s.sus) { v = s.sus; stage = Sustain; } }
            else { v -= s.slp; if (v <= s.sus) { v = s.sus; stage = Sustain; } }
            break;
        case Sustain: v += clampf(s.sus - v, -0.002f, 0.002f); break;
        case Release: v -= s.rel; if (v <= 0.0f) { v = 0.0f; stage = Off; } break;
        default: v = 0; break;
        }
        return v;
    }
};

// Full-scale time of a rate step 0..31: 2 ms up to 15 s (our reading; the manual gives one example, about 3 s at a partial swing).
inline float degSeconds(int v) { return 0.002f * std::pow(7500.0f, float(v) / 31.0f); }

// ------------------------------------------------------------------------------------------------- settings of one tick
struct Settings {
    float sr = 44100;
    bool dbl = false;
    // per DCO: octave shift (-1..1), footage weights (already times waveform), level 0..1
    int oct[2] = {0, 0};
    float foot[2][4] = {{1, 1, 0, 0}, {0, 1, 0, 0}};
    float level[2] = {1, 1};
    float interval = 0, detune = 0;                                    // DCO2: semitones, cents
    float noise = 0;
    float cutoff = 60, smoothMs = 3;                                   // panel steps 0..99
    float res = 0;                                                     // feedback 0..3.6
    float track = 0.5f, egOct = 0, mgPitch = 0, mgCut = 0, velF = 0, velL = 0;   // egOct in octaves, mgPitch in semitones, mgCut octaves
    float mgHz = 4, mgDelay = 0;
    DegSet deg[3]{};
    bool multi = false;
    float drift = 0, spread = 0, fm = 0, drive = 0;
    float bend = 0, tune = 0;                                          // semitones, cents
    bool chorus = true;
    float hiss = 0;
    float dmix = 0, dtime = 0.32f, dfb = 0.35f, dtone = 0.55f;
    float volume = 0.5f;
};

// ------------------------------------------------------------------------------------------------- voices
struct Voice {
    bool used = false;
    int note = 60, tag = 0;                                            // tag: 0 keys, 1 sequencer
    bool held = false, sustained = false;                              // key down / kept by Hold or the pedal
    float vel = 1;
    unsigned stamp = 0;
    uint32_t phase[2] = {0, 0};
    Deg env[2];
    float steal = 1.0f;                                                // fades to 0 before a taken voice restarts
    bool pending = false;
    int pNote = 0, pTag = 0;
    float pVel = 1;
    bool pHeld = false, pSus = false, pCancel = false;                 // the waiting note: key down, kept by Hold, dropped
    float drift = 0, driftTo = 0;
    bool quiet() const { return env[0].stage == Deg::Off && env[1].stage == Deg::Off; }
};

// 4-point B-spline BLEP residual for a unit step, d = samples after the edge.
inline float blep(float d) {
    const float a = d < 0 ? -d : d;
    float r;
    if (a >= 2) return 0;
    if (a >= 1) { const float b = 2 - a; r = b * b * b * b * (1.0f / 24.0f); }
    else { const float a3 = a * a * a; r = 1.0f / 24.0f + (2.75f - 4 * a + 2 * a3 - 0.75f * a3 * a) * (1.0f / 6.0f); }
    return d < 0 ? r : -r;
}

struct Halfband {                                                      // 2x decimator, 31 taps (odd ones zero but the centre)
    float h[8], z[64] = {0};
    int p = 0;
    Halfband() {
        float sum = 0;
        for (int k = 0; k < 8; k++) {
            const int n = 2 * k + 1;                                   // distance from the centre: 1,3,..15
            const float w = 0.42f + 0.5f * std::cos(kPi * n / 16.0f) + 0.08f * std::cos(2 * kPi * n / 16.0f);
            h[k] = std::sin(kPi * n / 2.0f) / (kPi * n) * w;
            sum += h[k];
        }
        for (float& v : h) v *= 0.25f / sum;                           // 0.5 (centre) + 2 * sum = 1
    }
    float run(float a, float b) {
        z[p] = z[p + 32] = a; p = (p + 1) & 31;
        z[p] = z[p + 32] = b; p = (p + 1) & 31;
        const float* x = z + p;                                        // x[0] oldest of the last 32
        float y = 0.5f * x[16];
        for (int k = 0; k < 8; k++) y += h[k] * (x[16 - 2 * k - 1] + x[16 + 2 * k + 1]);
        return y;
    }
    void clear() { std::memset(z, 0, sizeof z); p = 0; }
};

struct Ladder {
    float s1 = 0, s2 = 0, s3 = 0, s4 = 0;
    float run(float x, float G, float k) {
        const float H = 1 - G, G2 = G * G;
        const float sig = H * (G2 * G * s1 + G2 * s2 + G * s3 + s4);
        const float u = (x * (1 + 0.45f * k) - k * sig) / (1 + k * G2 * G2);
        float v = (u - s1) * G; const float y1 = v + s1; s1 = y1 + v;
        v = (y1 - s2) * G; const float y2 = v + s2; s2 = y2 + v;
        v = (y2 - s3) * G; const float y3 = v + s3; s3 = y3 + v;
        v = (y3 - s4) * G; const float y4 = v + s4; s4 = y4 + v;
        return y4;
    }
    void clear() { s1 = s2 = s3 = s4 = 0; }
};

inline float softClip(float x) { x = clampf(x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }

class Engine {
public:
    Voice voice[kVoices];
    Deg deg3;
    Settings s;
    float wheel = 0, press = 0, bendWheel = 0;
    int lastNotes = 0;

    Engine() {
        allocate(48000);
        for (int i = 0; i < kVoices; i++) { voice[i].phase[0] = 0x9e3779b9u * uint32_t(i + 1); voice[i].phase[1] = 0x6a09e667u * uint32_t(i + 3); }
    }

    // the delay line holds 800 ms at this rate. Not for the audio thread.
    void allocate(float rate) {
        const size_t n = size_t(0.8f * std::max(rate, 48000.0f)) + 8;
        if (n != dL.size()) { dL.assign(n, 0); dR.assign(n, 0); dPos = 0; }
    }
    void reset(float rate) {
        s.sr = rate;
        for (int i = 0; i < kVoices; i++) {
            Voice& v = voice[i];
            v.used = v.held = v.sustained = v.pending = v.pHeld = v.pSus = v.pCancel = false; v.steal = 1; v.env[0].kill(); v.env[1].kill();
            v.drift = v.driftTo = 0;
            v.phase[0] = 0x9e3779b9u * uint32_t(i + 1); v.phase[1] = 0x6a09e667u * uint32_t(i + 3);
        }
        deg3.kill(); for (auto& h : hb) h.clear(); for (auto& l : lad) l.clear();
        std::fill(dL.begin(), dL.end(), 0.0f); std::fill(dR.begin(), dR.end(), 0.0f);
        std::memset(cho, 0, sizeof cho);
        dPos = cPos = 0; dLp[0] = dLp[1] = 0; wetHp[0] = wetHp[1] = wetLp[0] = wetLp[1] = 0;
        cutNow = -1; modNow = 0; gNow = -1; lfo = 0; mgT = 0; choPhase = 0; choMix = -1; driveNow = 0; volNow = -1; hissNow = 0;
        noiseAmp = 0; spreadNow = 0; quietFor = 1 << 30; dtimeNow = -1; rng.s = 0x1234567u; driftClock = 0;
        for (int d = 0; d < 2; d++) { levelNow[d] = -1; for (int k = 0; k < 4; k++) footNow[d][k] = -1; }
    }

    int voiceCount() const { return s.dbl ? 4 : 8; }
    bool anyHeld(int tag = -1) const {
        for (auto& v : voice) if ((v.used && v.held && (tag < 0 || v.tag == tag)) || (v.pending && v.pHeld && (tag < 0 || v.pTag == tag))) return true;
        return false;
    }
    bool anyKeep() const { for (auto& v : voice) if ((v.used && (v.held || v.sustained)) || (v.pending && (v.pHeld || v.pSus))) return true; return false; }
    int activeVoices() const { int n = 0; for (auto& v : voice) if (!v.quiet() || v.pending) n++; return n; }

    // firstKey: -1 = the engine decides from its voices; 0 / 1 = the caller knows from the keys (chord memory)
    void noteOn(int note, float vel, int tag, int firstKey = -1) {
        const bool first = firstKey < 0 ? !anyHeld() : firstKey != 0;
        if (first) mgT = 0;
        const int n = voiceCount();
        int k = -1;
        for (int i = 0; i < n; i++)
            if ((voice[i].used && voice[i].note == note && voice[i].tag == tag) || (voice[i].pending && voice[i].pNote == note && voice[i].pTag == tag)) { k = i; break; }
        const bool same = k >= 0;
        if (k < 0) for (int i = 0; i < n; i++) if (!voice[i].used && voice[i].quiet() && !voice[i].pending) { k = i; break; }
        if (k < 0) {                                                   // the oldest released, else the oldest of all
            for (int i = 0; i < n; i++) if (!voice[i].held && !voice[i].sustained && !voice[i].pending && (k < 0 || voice[i].stamp < voice[k].stamp)) k = i;
            if (k < 0) for (int i = 0; i < n; i++) if (k < 0 || voice[i].stamp < voice[k].stamp) k = i;
        }
        Voice& v = voice[k];
        v.stamp = ++stamp;
        if (same && !v.pending) { v.note = note; v.tag = tag; v.vel = vel; v.held = true; v.sustained = false; v.used = true; v.env[0].on(); if (s.dbl) v.env[1].on(); }
        else if (v.quiet() && !v.pending) start(v, note, vel, tag, true);
        else { v.pending = true; v.pNote = note; v.pTag = tag; v.pVel = vel; v.pHeld = true; v.pSus = v.pCancel = false; v.used = false; v.held = false; v.sustained = false; }
        if (s.multi || first || deg3.stage == Deg::Off) deg3.on();
        lastVel = vel;
    }
    void noteOff(int note, int tag, bool hold) {
        for (auto& v : voice) {
            if (v.pending && !v.pCancel && v.pHeld && v.pNote == note && v.pTag == tag) { v.pHeld = false; v.pSus = hold; }
            if (v.used && v.note == note && v.tag == tag && v.held) {
                v.held = false;
                if (hold) v.sustained = true; else { v.env[0].off(); v.env[1].off(); }
            }
        }
        releaseFilter();
    }
    void dropSustain() {                                               // Hold went off
        for (auto& v : voice) {
            v.pSus = false;
            if (v.sustained) { v.sustained = false; if (!v.held) { v.env[0].off(); v.env[1].off(); } }
        }
        releaseFilter();
    }
    void allOff() {
        for (auto& v : voice) { cancel(v); v.held = v.sustained = false; v.env[0].off(); v.env[1].off(); }
        deg3.off();
    }
    // filter = false: the notes are about to be replaced (chord memory), the filter envelope goes on
    void releaseTag(int tag, bool filter = true) {
        for (auto& v : voice) {
            if (v.pending && v.pTag == tag) cancel(v);
            if (v.used && v.tag == tag && (v.held || v.sustained)) { v.held = v.sustained = false; v.env[0].off(); v.env[1].off(); }
        }
        if (filter) releaseFilter();
    }
    void sustainTag(int tag) {                                         // the keys went up under Hold or the pedal
        for (auto& v : voice) {
            if (v.used && v.tag == tag && v.held) { v.held = false; v.sustained = true; }
            if (v.pending && v.pTag == tag && v.pHeld) { v.pHeld = false; v.pSus = true; }
        }
    }
    void modeChanged() {                                               // Whole <-> Double: voices beyond the new limit let go
        for (int i = 0; i < kVoices; i++) {
            Voice& v = voice[i];
            if (i >= voiceCount()) { cancel(v); v.held = v.sustained = false; v.env[0].off(); v.env[1].off(); }
            else if (s.dbl && v.used && (v.held || v.sustained)) v.env[1].on();
            else if (!s.dbl) v.env[1].off();
        }
        releaseFilter();
    }
    bool resting() const { return quietFor > int(4 * s.sr); }

    // ------------------------------------------------------------------------------- one tick of kTick samples
    void tick(float* L, float* R) {
        const float sr = s.sr, dtTick = kTick / sr;
        bool any = false;
        for (auto& v : voice) if (!v.quiet() || v.pending) any = true;
        if (!any && resting()) { std::memset(L, 0, kTick * sizeof(float)); std::memset(R, 0, kTick * sizeof(float)); return; }

        // ---- modulation generator
        mgT += dtTick;
        lfo += s.mgHz * dtTick; lfo -= std::floor(lfo);
        float tri = 1 - 4 * std::fabs(lfo - 0.5f);                     // -1..1
        tri = tri * (1.5f - 0.5f * tri * tri);
        // DELAY holds back everything the MG does, also what the wheel and pressure add (manual p.19); 0 = at once
        const float fade = s.mgDelay > 0 ? clampf((mgT - s.mgDelay) / 0.35f, 0, 1) : 1.0f;
        const float pitchMod = tri * fade * (s.mgPitch + wheel * wheel * 1.0f);
        const float cutMod = tri * fade * (s.mgCut + press * 1.5f);

        // ---- oscillators, at twice the rate
        if (s.drift > 0) {
            if ((driftClock -= kTick) <= 0) { driftClock = int(sr * 0.4f); for (auto& v : voice) v.driftTo = rng.next(); }
        }
        float mix[2][2 * kTick];
        std::memset(mix, 0, sizeof mix);
        float stride[2][5];                                            // level and footage weights ramp across the tick
        for (int d = 0; d < 2; d++) {
            if (levelNow[d] < 0) levelNow[d] = s.level[d];
            stride[d][4] = (s.level[d] - levelNow[d]) / (2 * kTick);
            for (int k = 0; k < 4; k++) { if (footNow[d][k] < 0) footNow[d][k] = s.foot[d][k]; stride[d][k] = (s.foot[d][k] - footNow[d][k]) / (2 * kTick); }
        }
        spreadNow += (s.spread - spreadNow) * 0.2f;
        const bool stereo = spreadNow > 0.001f;
        const float inv2 = 1.0f / (2 * sr);
        int highest = -1;
        const float stealStep = 1.0f / (0.003f * sr);
        for (int i = 0; i < kVoices; i++) {
            Voice& v = voice[i];
            if (v.used && !v.quiet()) highest = std::max(highest, v.note);
            if (v.pending && !v.pCancel) highest = std::max(highest, v.pNote);
            if (v.quiet() && !v.pending) { v.used = v.used && v.held; continue; }
            v.drift += (v.driftTo - v.drift) * 0.004f;
            float envBuf[2][kTick];
            const bool two = s.dbl || v.env[1].stage != Deg::Off;
            for (int n = 0; n < kTick; n++) {
                envBuf[0][n] = v.env[0].step(s.deg[0]);
                envBuf[1][n] = two ? v.env[1].step(s.deg[1]) : 0;
                if (v.pending) {
                    v.steal -= stealStep;
                    if (v.steal <= 0) { v.steal = 0; }
                }
                stealBuf[n] = v.steal;
            }
            const float velG = 1 - s.velL * (1 - v.vel);
            const float pan = stereo ? ((i & 1) ? spreadNow : -spreadNow) : 0;
            const float gl = stereo ? 1 - std::max(0.0f, pan) : 1, gr = stereo ? 1 + std::min(0.0f, pan) : 1;
            for (int d = 0; d < 2; d++) {
                if (d == 1 && !two) break;
                const float semis = float(v.note - 69) + s.bend * bendWheel + s.tune * 0.01f + pitchMod + v.drift * s.drift * 0.12f
                                  + (d == 1 ? s.interval + s.detune * 0.01f : 0.0f);
                // 16' is an octave below the key at the middle setting
                const float hz16 = 220.0f * std::pow(2.0f, semis / 12.0f) * (s.oct[d] > 0 ? 2.0f : s.oct[d] < 0 ? 0.5f : 1.0f);
                const uint32_t inc = uint32_t(clampf(hz16 * inv2, 0.0f, 0.24f) * 4294967296.0f);
                uint32_t ph = v.phase[d];
                float fw[4], lv = levelNow[d];
                for (int k = 0; k < 4; k++) fw[k] = footNow[d][k];
                for (int n = 0; n < 2 * kTick; n++) {
                    ph += inc;
                    float out = 0;
                    for (int k = 0; k < 4; k++) {
                        fw[k] += stride[d][k];
                        const float dt = hz16 * inv2 * float(1 << k);
                        if (fw[k] <= 0.0001f || dt > 0.23f) continue;
                        const float q = float((ph << k) >> 8) * (1.0f / 16777216.0f);
                        float y = q < 0.5f ? 1.0f : -1.0f;
                        const float inv = 1.0f / dt;
                        const float a = (q > 0.5f ? q - 1.0f : q) * inv;          // the rising edge at 0
                        if (a > -2 && a < 2) y += 2.0f * blep(a);
                        const float b = (q - 0.5f) * inv;                          // the falling edge at half
                        if (b > -2 && b < 2) y -= 2.0f * blep(b);
                        out += y * fw[k];
                    }
                    lv += stride[d][4];
                    const float amp = out * envBuf[d][n >> 1] * lv * velG * stealBuf[n >> 1] * 0.085f;
                    mix[0][n] += amp * gl;
                    if (stereo) mix[1][n] += amp * gr;
                }
                v.phase[d] = ph;
            }
            if (!two) v.phase[1] += 0;
            if (v.pending && v.steal <= 0) {                           // the taken voice has faded: start the new note
                v.pending = false; v.env[0].kill(); v.env[1].kill(); v.steal = 1;
                if (v.pCancel) { v.pCancel = false; v.used = v.held = v.sustained = false; }
                else {
                    start(v, v.pNote, v.pVel, v.pTag, v.pHeld);
                    if (!v.held) { if (v.pSus) v.sustained = true; else { v.env[0].off(); v.env[1].off(); } }
                }
                releaseFilter();                                       // every key may have gone up during the fade
            }
            if (v.used && v.quiet() && !v.held) v.used = false;
        }
        for (int d = 0; d < 2; d++) { levelNow[d] = s.level[d]; for (int k = 0; k < 4; k++) footNow[d][k] = s.foot[d][k]; }
        if (highest >= 0) lastHigh = highest;

        // ---- the one filter
        float env3[kTick];
        for (int n = 0; n < kTick; n++) env3[n] = deg3.step(s.deg[2]);
        const float smooth = 1 - std::exp(-dtTick / (s.smoothMs * 0.001f));
        if (cutNow < 0) cutNow = s.cutoff;
        cutNow += (s.cutoff - cutNow) * smooth;
        float oct = cutNow * (9.35f / 99.0f) + s.egOct * env3[kTick - 1] + s.track * float(lastHigh - 60) / 12.0f
                  + cutMod + s.velF * (lastVel - 0.6f) * 3.0f + (s.drift > 0 ? voice[0].drift * s.drift * 0.15f : 0.0f);
        const float fc = clampf(30.0f * std::pow(2.0f, oct), 12.0f, std::min(19500.0f, sr * 0.44f));
        const float g = std::tan(kPi * fc / sr);
        if (gNow < 0) gNow = g;
        const float gStep = (g - gNow) / kTick;
        const float noiseTo = s.noise * 0.22f;
        const float noiseStep = (noiseTo - noiseAmp) / kTick;
        driveNow += (s.drive - driveNow) * 0.2f;
        const float pre = 1 + driveNow * 7, post = driveNow > 0 ? 1.0f / softClip(0.3f * pre) * 0.3f : 1.0f;
        float mono[kTick], side[kTick];
        for (int n = 0; n < kTick; n++) {
            gNow += gStep; noiseAmp += noiseStep;
            const float white = rng.next();
            const float nz = white * noiseAmp * env3[n];
            const float a = hb[0].run(mix[0][2 * n], mix[0][2 * n + 1]) + nz;
            float gg = gNow;
            if (s.fm > 0) gg = clampf(gNow * (1 + a * s.fm * 6.0f), gNow * 0.05f, 4.0f);
            const float G = gg / (1 + gg);
            float y = lad[0].run(a, G, s.res);
            if (driveNow > 0.001f) y = softClip(y * pre) * post;
            mono[n] = y;
            if (stereo) {
                const float b = hb[1].run(mix[1][2 * n], mix[1][2 * n + 1]) + nz;
                float y2 = lad[1].run(b, G, s.res);
                if (driveNow > 0.001f) y2 = softClip(y2 * pre) * post;
                side[n] = y2;
            } else side[n] = y;
        }
        gNow = g;
        if (!stereo) { lad[1] = lad[0]; hb[1] = hb[0]; }

        // ---- chorus, delay, volume
        if (choMix < 0) choMix = s.chorus ? 1.0f : 0.0f;
        const float choStep = (float(s.chorus) - choMix) / std::max(1.0f, 0.02f * sr);
        if (dtimeNow < 0) dtimeNow = s.dtime * sr;
        if (volNow < 0) volNow = s.volume;
        const float volStep = (s.volume - volNow) / kTick;
        const float hpA = 1 - std::exp(-2 * kPi * 150 / sr), lpA = 1 - std::exp(-2 * kPi * 8500 / sr);
        const float tone = 1 - std::exp(-2 * kPi * (500.0f * std::pow(20.0f, s.dtone)) / sr);
        const float hissTo = any ? s.hiss * 0.004f : 0.0f;
        float peak = 0;
        for (int n = 0; n < kTick; n++) {
            float l = mono[n], r = side[n];
            choPhase += 0.6f / sr; if (choPhase >= 1) choPhase -= 1;
            const float t = 1 - 4 * std::fabs(choPhase - 0.5f);        // triangle -1..1
            cho[0][cPos] = l; cho[1][cPos] = r;
            choMix = clampf(choMix + choStep, 0, 1);
            hissNow += (hissTo - hissNow) * 0.001f;
            if (choMix > 0) {
                float w[2];
                for (int c = 0; c < 2; c++) {
                    const float dly = (0.0072f + (c ? -0.0024f : 0.0024f) * t) * sr;
                    float rp = float(cPos) - dly; if (rp < 0) rp += kCho;
                    const int i0 = int(rp); const float fr = rp - float(i0);
                    float x = cho[c][i0 & (kCho - 1)] * (1 - fr) + cho[c][(i0 + 1) & (kCho - 1)] * fr;
                    x += rng.next() * hissNow;
                    wetLp[c] += lpA * (x - wetLp[c]);
                    wetHp[c] += hpA * (wetLp[c] - wetHp[c]);
                    w[c] = wetLp[c] - wetHp[c];                        // the low end stays in the middle
                }
                l += choMix * (w[0] * 0.75f - l * 0.18f);
                r += choMix * (w[1] * 0.75f - r * 0.18f);
            }
            cPos = (cPos + 1) & (kCho - 1);
            dtimeNow += (s.dtime * sr - dtimeNow) * 0.0004f;
            const int len = int(dL.size());                        // a rate change without prepare(): a shorter delay, never outside
            float rp = float(dPos) - clampf(dtimeNow, 1.0f, float(len - 2)); if (rp < 0) rp += float(len);
            const int i0 = int(rp) % len, i1 = (i0 + 1) % len; const float fr = rp - std::floor(rp);
            const float el = dL[i0] + (dL[i1] - dL[i0]) * fr, er = dR[i0] + (dR[i1] - dR[i0]) * fr;
            dLp[0] += tone * (el - dLp[0]); dLp[1] += tone * (er - dLp[1]);
            dL[dPos] = l + dLp[0] * s.dfb; dR[dPos] = r + dLp[1] * s.dfb;
            if (++dPos >= len) dPos = 0;
            l += dLp[0] * s.dmix; r += dLp[1] * s.dmix;
            volNow += volStep;
            l *= volNow; r *= volNow;
            L[n] = std::fabs(l) < 1e-18f ? 0.0f : clampf(l, -1, 1);         // decays end in true zeros
            R[n] = std::fabs(r) < 1e-18f ? 0.0f : clampf(r, -1, 1);
            peak = std::max(peak, std::max(std::fabs(l), std::fabs(r)));
        }
        volNow = s.volume;
        if (any || peak > 2e-6f) quietFor = 0;
        else {
            quietFor += kTick;
            if (resting()) {                                           // nothing left anywhere: clear the states
                for (auto& h : hb) h.clear(); for (auto& f : lad) f.clear();
                wetHp[0] = wetHp[1] = wetLp[0] = wetLp[1] = dLp[0] = dLp[1] = 0;
                std::memset(cho, 0, sizeof cho);
            }
        }
    }

    int highestNote() const { return lastHigh; }
    size_t delaySize() const { return dL.size(); }

private:
    void start(Voice& v, int note, float vel, int tag, bool held) {
        v.used = true; v.note = note; v.vel = vel; v.tag = tag; v.held = held; v.sustained = false; v.steal = 1;
        v.env[0].on(); if (s.dbl) v.env[1].on(); else v.env[1].kill();
    }
    void releaseFilter() { if (!anyKeep()) deg3.off(); }
    // a note still waiting for its voice is dropped; the old sound finishes its fade and is then stopped
    static void cancel(Voice& v) { if (v.pending) { v.pCancel = true; v.pHeld = v.pSus = false; } }

    static constexpr int kCho = 2048;
    float cho[2][kCho] = {{0}};
    std::vector<float> dL, dR;
    Halfband hb[2];
    Ladder lad[2];
    Rng rng;
    float stealBuf[kTick] = {0};
    float levelNow[2] = {-1, -1}, footNow[2][4] = {{-1, -1, -1, -1}, {-1, -1, -1, -1}};
    float cutNow = -1, modNow = 0, gNow = -1, lfo = 0, mgT = 0, choPhase = 0, choMix = -1, driveNow = 0, volNow = -1, hissNow = 0;
    float noiseAmp = 0, spreadNow = 0, dtimeNow = -1, lastVel = 0.6f, wetHp[2] = {0, 0}, wetLp[2] = {0, 0}, dLp[2] = {0, 0};
    int lastHigh = 60, quietFor = 1 << 30, dPos = 0, cPos = 0, driftClock = 0;
    unsigned stamp = 0;
};
}
