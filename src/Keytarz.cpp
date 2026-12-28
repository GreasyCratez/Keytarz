// GreasyCratez Keytarz: a strap-on digital-analogue polysynth in the manner of the early 1980s.
//
// Signal flow:
//   keys (MIDI) -> Poly / Chord Memory / Hold ─┐
//   step-time sequencer (src/kz_seq.h) ────────┴-> the engine (src/kz_engine.h): 8 DCOs of four squares (16' 8' 4' 2'),
//   DEG1 / DEG2 each, -> ONE 24 dB low-pass (DEG3, noise, MG, the highest note) -> chorus -> delay (ours) -> volume.
//
// Parameters (the list, order and ids live in tools/panel.py, which writes src/kz_params.h; never reorder them):
//   0 Volume (the MPC nudges parameter 0 on every load, so it is the harmless one), the 47 numbered table parameters 11..84,
//   Bend, Tune, ours, then the sequencer keys and the display parameters (which number the display shows, curves, the sequence).
//   Display parameters are reported at most eight a block, never in the two seconds after a load, and only when changed.
#include "kz_engine.h"
#include "kz_params.h"
#include "kz_seq.h"
#include "kz_bank.h"
#include "gc_preset_report.h"
#include <atomic>
#include <complex>
#include <cstdio>
#include <string>

using namespace kz;

class Keytarz : public mpc::Plugin {
public:
    Engine engine;
    Sequence seq;
    Recorder rec;

private:
    struct Chord { int n = 1; int iv[kMaxChord] = {0}; };
    struct Extra { Chord chord; Sequence seq; };
    Extra staged;
    std::atomic<bool> stagePending{false};
    std::atomic_flag stageBusy = ATOMIC_FLAG_INIT;                       // guards `staged`; the audio thread never waits for it
    Chord chord;

    float buf[2][kTick] = {{0}};
    int bufPos = kTick;
    float sr = 44100;
    std::atomic<bool> clearAll{true};

    // keys
    bool keyDown[128] = {false};
    float keyVel[128] = {0};
    int stack[128] = {0}, stackN = 0;
    bool pedal = false, holdOn = false, chordMode = false, dblNow = false;
    // sequencer
    bool running = false, writing = false;
    double stepPos = 0;
    long long lastStep = -1;
    uint8_t seqNote[8] = {0};
    int seqN = 0, playIndex = -1;
    bool song = false;
    // momentary keys
    static constexpr int kMom = 12;
    int reportNext = -1;                       // after a program pick by the number keys: parameters still to tell the host
    bool progKeys = false;
    std::atomic<bool> keepNotes{false};
    int touchBack[kMom] = {0};
    int tens = 0, tensLeft = 0;
    static int momId(int k) { static const int ids[kMom] = {kstep, kclear, kdown, kup, knum1, knum2, knum3, knum4, knum5, knum6, knum7, knum8}; return ids[k]; }
    // display
    float lastTable[kTableN];
    bool haveLast = false;
    float shown[Count];
    int quiet = 0, clockLeft = 0, cursor = 0;
    unsigned seqSerial = 1;
    int curveKey[4] = {-1, -1, -1, -1};

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Keytarz";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('K', 'y', 't', 'z');
        i.version = 1000;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 88200;
        return i;
    }

    void bank() {
        std::vector<float> seed(Count);
        for (int j = 0; j < Count; j++) { mpc::Param d = descriptor(j); addParam(d); seed[size_t(j)] = d.def; }
        int number = 0;
        for (const auto& program : factoryBank) {
            std::vector<float> p(seed.begin(), seed.begin() + kprog + 1);      // prog is the first after the sound
            for (int j = 0; j < program.count; j++) p[size_t(program.values[j].id)] = program.values[j].value;
            p[size_t(kprog)] = float(number++);
            addProgram(program.name, p);
        }
    }

    // ---- settings ------------------------------------------------------------------------------------------
    static float curveTime(int v) { return degSeconds(v); }

    void derive(const mpc::ProcessContext& ctx) {
        Settings& s = engine.s;
        auto v = [&](int i) { return getInt(i); };
        s.sr = sr;
        s.dbl = v(kmode) != 0;
        static const float sawW[4] = {1.0f, 0.52f, 0.30f, 0.16f};
        for (int d = 0; d < 2; d++) {
            const int base = d ? kd2oct : kd1oct;
            s.oct[d] = v(base) - 1;
            const bool saw = v(base + 1) != 0;
            for (int k = 0; k < 4; k++) s.foot[d][k] = v(base + 2 + k) ? (saw ? sawW[k] * 1.6f : 1.0f) : 0.0f;
            s.level[d] = float(v(d ? kd2level : kd1level)) / 31.0f;
        }
        s.interval = float(v(kd2int));
        static const float det[4] = {0, -7, -13, -20};
        s.detune = det[v(kd2det)];
        s.noise = float(v(knoise)) / 15.0f;
        const bool smooth = v(ksmooth) != 0;
        s.smoothMs = smooth ? 40.0f : 3.0f;
        s.cutoff = clampf(float(v(kcutoff) + v(kmodcut)), 0, 99);
        const float res = clampf(float(v(kreso)) + float(v(kmodres)), 0, 15);
        s.res = res * (3.6f / 15.0f);
        static const float trk[3] = {0, 0.5f, 1.0f};
        s.track = trk[v(ktrack)];
        s.egOct = float(v(kegint)) / 15.0f * 7.0f * (v(kpolar) ? -1.0f : 1.0f);
        const float mg = float(v(kmgdco)) / 15.0f;
        s.mgPitch = mg * mg * 2.0f;                                        // semitones
        s.mgCut = float(v(kmgvcf)) / 15.0f * 2.5f;                          // octaves
        s.mgHz = 0.2f * std::pow(100.0f, float(v(kmgfreq)) / 15.0f);
        const float md = float(v(kmgdly)) / 15.0f;
        s.mgDelay = md * md * 4.0f;
        for (int e = 0; e < 3; e++) {
            const int b = e == 0 ? ke1att : e == 1 ? ke2att : ke3att;
            DegSet& d = s.deg[e];
            d.att = 1.0f / (curveTime(v(b)) * sr);
            d.dec = 1.0f / (curveTime(v(b + 1)) * sr);
            d.bp = float(v(b + 2)) / 31.0f;
            d.slp = 1.0f / (curveTime(v(b + 3)) * sr);
            d.sus = float(v(b + 4)) / 31.0f;
            d.rel = 1.0f / (curveTime(v(b + 5)) * sr);
        }
        s.multi = v(ktrig) != 0;
        s.drift = v(kdrift) * 0.01f;
        s.spread = v(kspread) * 0.01f;
        s.fm = v(kfm) * 0.01f;
        s.drive = v(kdrive) * 0.01f;
        s.velF = v(kvelf) * 0.01f;
        s.velL = v(kvell) * 0.01f;
        s.bend = float(v(kbend));
        s.tune = float(v(ktune));
        s.chorus = v(kchorus) != 0;
        s.hiss = v(khiss) * 0.01f;
        s.dmix = v(kdmix) * 0.01f;
        s.dtime = float(v(kdtime)) * 0.001f;
        s.dfb = v(kdfb) * 0.01f;
        s.dtone = v(kdtone) * 0.01f;
        const float vol = v(kvolume) * 0.01f;
        s.volume = vol * vol * 2.6f;
        (void)ctx;
    }

    // ---- notes ----------------------------------------------------------------------------------------------
    int voicesMax() const { return engine.s.dbl ? 4 : 8; }
    // first: no other key was down (Trigger Single restarts the filter envelope and the MG delay only then)
    void playKeys(int note, float vel, bool first) {
        if (chordMode) {
            engine.releaseTag(0, false);
            const int n = std::min(chord.n, voicesMax());
            for (int i = 0; i < n; i++) engine.noteOn(std::min(127, note + chord.iv[i]), vel, 0, first && i == 0);
        } else engine.noteOn(note, vel, 0);
    }
    void record(int note) {
        if (!writing) return;
        if (chordMode) { const int n = std::min(chord.n, voicesMax()); for (int i = 0; i < n; i++) rec.press(std::min(127, note + chord.iv[i])); }
        else rec.press(note);
    }
    bool anyKeyDown() const { return stackN > 0; }
    void removeFromStack(int n) {
        for (int i = 0; i < stackN; i++)
            if (stack[i] == n) { for (int j = i; j + 1 < stackN; j++) stack[j] = stack[j + 1]; stackN--; return; }
    }
    void noteOn(int n, int velocity) {
        const float vel = float(velocity) / 127.0f;
        removeFromStack(n);
        stack[stackN++] = n;
        keyDown[n] = true; keyVel[n] = vel;
        record(n);
        playKeys(n, vel, stackN == 1 && !engine.anyHeld(1));
    }
    void noteOff(int n) {
        if (!keyDown[n]) return;
        const bool wasTop = stackN > 0 && stack[stackN - 1] == n;
        keyDown[n] = false;
        removeFromStack(n);
        const bool hold = holdOn || pedal;
        if (chordMode) {
            if (wasTop) {
                if (stackN > 0) playKeys(stack[stackN - 1], keyVel[stack[stackN - 1]], false);
                else if (hold) engine.sustainTag(0);                  // the pedal: it lets go when the pedal does
                else engine.releaseTag(0);
            }
        } else engine.noteOff(n, 0, hold);
        if (writing && stackN == 0) { rec.allUp(seq); seqSerial++; }
    }
    void captureChord() {
        int note[kMaxChord], n = 0;
        for (const auto& v : engine.voice)
            if (((v.used && (v.held || v.sustained)) || v.pending) && v.tag == 0 && n < kMaxChord) note[n++] = v.pending ? v.pNote : v.note;
        if (n == 0) return;                                             // nothing held: keep the chord there was
        std::sort(note, note + n);
        chord.n = n;
        for (int i = 0; i < n; i++) chord.iv[i] = note[i] - note[0];
    }
    void midi(const mpc::MidiEvent& e) {
        if (e.isNoteOn()) { noteOn(e.note() & 127, e.velocity()); return; }
        if (e.isNoteOff()) { noteOff(e.note() & 127); return; }
        if (e.isPitchBend()) engine.bendWheel = float(e.pitchBend()) / 8192.0f;
        if (e.isAftertouch()) engine.press = float(e.data[1]) / 127.0f;
        if (!e.isController()) return;
        const int cc = e.controller();
        const float x = float(e.controllerValue()) / 127.0f;
        if (cc == 1) engine.wheel = x;                                  // the joystick pushed up: more DCO modulation
        if (cc == 2) engine.press = x;                                  // and down: VCF modulation
        if (cc == 64) { const bool on = x >= 0.5f; if (!on && pedal && !holdOn) engine.dropSustain(); pedal = on; }
        if (cc == 121) { engine.wheel = engine.press = engine.bendWheel = 0; pedal = false; }
        if (cc == 123 || cc == 120) {
            stackN = 0; std::fill(keyDown, keyDown + 128, false); rec.drop();
            seqN = 0; engine.allOff();
            if (cc == 120) engine.reset(sr);
        }
    }

    // ---- the sequencer --------------------------------------------------------------------------------------
    void seqRelease() { if (seqN > 0) { engine.releaseTag(1); seqN = 0; } }
    void seqPlay(int i) {
        seqRelease();
        const SeqStep& st = seq.step[i];
        seqN = std::min(int(st.n), voicesMax());
        for (int k = 0; k < seqN; k++) { seqNote[k] = st.note[k]; engine.noteOn(st.note[k], 0.75f, 1); }
    }
    void runSeq(double bpm, double songAtTick) {
        const bool mpcSync = getInt(ksync) == 1;
        const double samplesPerStep = 60.0 * sr / (std::max(20.0, bpm) * 4.0);
        const double freeSamples = 60.0 * sr / ((40.0 + 2.0 * getInt(kspeed)) * 4.0);
        bool go = running && seq.count > 0;
        if (mpcSync) go = go && song;
        if (!go) {
            if (lastStep != -1) { seqRelease(); lastStep = -1; playIndex = -1; seqSerial++; }
            stepPos = 0;
            return;
        }
        const double pos = mpcSync ? songAtTick * 4.0 : stepPos;
        const long long now = (long long)std::floor(pos + 1e-7);
        const int n = seq.count;
        const int idx = int(((now % n) + n) % n);
        if (now != lastStep) {
            const bool jumped = lastStep < 0 || now != lastStep + 1;
            if (jumped) {
                const int from = seq.sounding(idx);
                if (from >= 0) seqPlay(from); else seqRelease();
            } else if (!seq.step[idx].tie) {
                if (seq.step[idx].n > 0) seqPlay(idx); else seqRelease();
            } else if (idx == 0) seqRelease();                          // a loop that starts on a tie
            lastStep = now; playIndex = idx; seqSerial++;
        }
        const bool nextTie = seq.step[(idx + 1) % n].tie && idx + 1 < n;
        if (seqN > 0 && !nextTie && pos - double(now) > 0.85) seqRelease();     // a short gap before the next note
        stepPos += double(kTick) / (mpcSync ? samplesPerStep : freeSamples);
    }

    // ---- the keys on the screen that fire once -------------------------------------------------------------
    // PROG: bank then number, 11 to 88. The notes go on sounding, as on the original. The host is told the new values the
    // way gc_preset_report.h does it: a parameter report each, at most 48 a block, then one display update.
    void pickProgram(int digit) {
        if (tensLeft <= 0) { tens = digit; tensLeft = int(2.0f * sr); return; }
        tensLeft = 0;
        keepNotes.store(true);                                           // the SDK calls reset() after a program change
        setProgram((tens - 1) * 8 + digit - 1);
        reportNext = 0;
        haveLast = false;
    }
    void reportProgram() {
        if (reportNext < 0) return;
        const int end = std::min(reportNext + 48, int(kprog) + 1);
        for (; reportNext < end; reportNext++) notifyHostParameterChanged(reportNext);
        if (reportNext > kprog) { reportNext = -1; requestDisplayUpdate(); }
    }
    void pickNumber(int digit) {                                        // as on the original: tens first, then units
        if (progKeys) { pickProgram(digit); return; }
        const int want = tensLeft > 0 ? tens * 10 + digit : digit * 10 + 1;
        int found = -1;
        for (int i = 0; i < kTableN; i++) if (kNumber[i] == want) found = i;
        if (tensLeft > 0) tensLeft = 0;
        else { tens = digit; tensLeft = int(2.0f * sr); }
        if (found >= 0 && found != getInt(ksel)) { set(ksel, float(found)); notifyHostParameterChanged(ksel); }
    }
    void momentary(int frames) {
        if (tensLeft > 0) tensLeft -= frames;
        if (progKeys != (getInt(kprogpara) != 0)) { progKeys = !progKeys; tensLeft = 0; }   // a half typed number is dropped
        for (int k = 0; k < kMom; k++) {
            const int id = momId(k);
            const bool on = getInt(id) != 0;
            if (on && touchBack[k] == 0) {
                touchBack[k] = 1;
                if (k == 0 && writing) { rec.stepKey(seq, anyKeyDown()); seqSerial++; }
                if (k == 1) { seq.clear(); rec.drop(); seqRelease(); lastStep = -1; playIndex = -1; seqSerial++; }
                if (k == 2 || k == 3) {
                    const int t = kTable[getInt(ksel)];
                    const mpc::Param& d = param(t);
                    const int now = getInt(t), next = std::max(int(d.min), std::min(int(d.max), now + (k == 3 ? 1 : -1)));
                    if (next != now) { set(t, float(next)); notifyHostParameterChanged(t); }
                }
                if (k >= 4) pickNumber(k - 3);
            }
            if (on && (touchBack[k] += frames) > int(0.12f * sr)) { set(id, 0); notifyHostParameterChanged(id); touchBack[k] = 0; }
            else if (!on) touchBack[k] = 0;
        }
    }

    // ---- the display ----------------------------------------------------------------------------------------
    void follow() {                                                     // the display shows the number last moved
        int changed = -1, count = 0;
        for (int i = 0; i < kTableN; i++) {
            const float x = get(kTable[i]);
            if (haveLast && x != lastTable[i]) { changed = i; count++; }
            lastTable[i] = x;
        }
        haveLast = true;
        if (count == 1 && quiet <= 0 && changed != getInt(ksel)) { set(ksel, float(changed)); notifyHostParameterChanged(ksel); }
    }
    float lcdValue() const {
        const int i = getInt(ksel), t = kTable[i];
        return float(i * 128 + (getInt(t) - int(param(t).min)));
    }
    void curveTargets(float* want) {
        // DEG pictures: a schematic of the six points, longer for slower rates
        for (int e = 0; e < 3; e++) {
            const int b = e == 0 ? ke1att : e == 1 ? ke2att : ke3att;
            const int a = getInt(b), d = getInt(b + 1), bp = getInt(b + 2), sl = getInt(b + 3), su = getInt(b + 4), r = getInt(b + 5);
            const float w[5] = {2 + a * 0.4f, 2 + (31 - bp) / 31.0f * (2 + d * 0.4f), 2 + std::abs(bp - su) / 31.0f * (2 + sl * 0.4f), 9, 2 + r * 0.4f};
            const float y[6] = {0, 31, float(bp), float(su), float(su), 0};
            float total = 0; for (float q : w) total += q;
            for (int c = 0; c < kCols; c++) {
                float t = (c + 0.5f) * total / kCols, x = 0;
                for (int k = 0; k < 5; k++) {
                    if (t <= x + w[k] || k == 4) { const float f = clampf((t - x) / w[k], 0, 1); want[kg1_0 + e * kCols + c] = std::floor(y[k] + (y[k + 1] - y[k]) * f + 0.5f); break; }
                    x += w[k];
                }
            }
        }
        const float cut = clampf(float(getInt(kcutoff) + getInt(kmodcut)), 0, 99);
        const float fc = 30.0f * std::pow(2.0f, cut * (9.35f / 99.0f));
        const float k = clampf(float(getInt(kreso) + getInt(kmodres)), 0, 15) * (3.6f / 15.0f);
        for (int c = 0; c < kCols; c++) {
            const float f = 30.0f * std::pow(600.0f, c / float(kCols - 1));
            const std::complex<float> jw(1.0f, f / fc);
            const std::complex<float> h = (1 + 0.45f * k) / (jw * jw * jw * jw + k);
            const float db = 20 * std::log10(std::abs(h) + 1e-6f);
            want[kflt0 + c] = std::floor(clampf((db + 36) / 54.0f, 0, 1) * 32 + 0.5f);
        }
    }
    void show(int frames) {
        if (quiet > 0) { quiet -= frames; return; }
        if ((clockLeft -= frames) > 0) return;
        clockLeft = int(sr / 40);
        float want[Count];
        const int hash = getInt(kcutoff) * 131 + getInt(kreso) * 7 + getInt(kmodcut) * 3301 + getInt(kmodres) * 977;
        int eg = 0;
        for (int i = ke1att; i <= ke1att + 5; i++) eg = eg * 33 + getInt(i);
        for (int i = ke2att; i <= ke2att + 5; i++) eg = eg * 33 + getInt(i);
        for (int i = ke3att; i <= ke3att + 5; i++) eg = eg * 33 + getInt(i);
        if (hash != curveKey[0] || eg != curveKey[1]) {
            curveKey[0] = hash; curveKey[1] = eg;
            curveTargets(wantCurve);
        }
        want[klcd] = lcdValue();
        const float serial = float(seqSerial & 1023);
        for (int k = 0; k < 32; k++) want[ks0 + k] = serial;
        for (int d = 0; d < 2; d++) {
            const int base = d ? kd2oct : kd1oct;
            int bits = 16 * getInt(base + 1);
            for (int k = 0; k < 4; k++) bits |= getInt(base + 2 + k) << k;
            want[kwpic1 + d] = float(bits);
        }
        want[kseqinfo] = float((seq.events * 257 + seq.count) & 65535);
        for (int i = kg1_0; i < Count; i++) want[i] = wantCurve[i];
        int sent = 0;
        auto send = [&](int j) {
            const float norm = param(j).toNormalised(want[j]);
            if (shown[j] >= 0 && std::fabs(norm - shown[j]) < 1e-6f) return;
            if (std::fabs(norm - getNormalised(j)) < 1e-6f && shown[j] < 0) { shown[j] = norm; return; }
            shown[j] = norm;
            setNormalised(j, norm);
            notifyHostParameterChanged(j);
            sent++;
        };
        send(klcd);
        for (int j = ks0; j <= kseqinfo && sent < 8; j++) send(j);
        for (int n = 0; n < Count - kg1_0 && sent < 8; n++) {
            const int j = kg1_0 + (cursor + n) % (Count - kg1_0);
            send(j);
            if (sent >= 8) cursor = (j - kg1_0 + 1) % (Count - kg1_0);
        }
    }
    float wantCurve[Count] = {0};

    static void noteName(int n, char* b) {
        static const char* const nm[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        std::snprintf(b, 8, "%s%d", nm[n % 12], n / 12 - 2);
    }
    std::string seqCell(int k) const {
        const int n = seq.count;
        const int cur = running && playIndex >= 0 ? playIndex : std::max(0, n - 1);
        const int i = (cur / 32) * 32 + k;
        char name[8] = "-", cell[16];
        if (i < n) {
            const SeqStep& s = seq.step[i];
            if (s.tie) std::snprintf(name, sizeof name, "TIE");
            else if (s.n == 0) std::snprintf(name, sizeof name, "REST");
            else noteName(s.note[0], name);
        }
        std::snprintf(cell, sizeof cell, running && i == playIndex ? "> %s" : "%s", name);
        return cell;
    }

public:
    Keytarz() : mpc::Plugin(infoForHost()) {
        bank();
        setProgram(0);                                                   // what the preset menu shows is what sounds
        for (int i = 0; i < Count; i++) shown[i] = -1;
        for (int i = 0; i < Count; i++) wantCurve[i] = 0;
        curveTargets(wantCurve);
        for (int i = kg1_0; i < Count; i++) setNormalised(i, param(i).toNormalised(wantCurve[i]));
        setNormalised(klcd, param(klcd).toNormalised(lcdValue()));
    }

    bool formatValue(int index, float value, std::string& out) override {
        char b[40];
        const int v = int(std::floor(value + 0.5f));
        if (index == klcd) {
            const int i = std::min(kTableN - 1, v / 128), t = kTable[i];
            const int plain = v % 128 + int(param(t).min);
            out = param(t).display(float(plain));
            return true;
        }
        if (index == kprog) { std::snprintf(b, sizeof b, "%d", (v / 8 + 1) * 10 + v % 8 + 1); out = b; return true; }
        if (index >= ks0 && index < ks0 + 32) { out = seqCell(index - ks0); return true; }
        if (index == kwpic1 || index == kwpic2) { out.clear(); return true; }
        if (index == kseqinfo) { std::snprintf(b, sizeof b, "%d STEPS  %d / 256 EVENTS", seq.count, seq.events); out = b; return true; }
        if (index >= kg1_0) { out.clear(); return true; }
        if (index == kspeed) { std::snprintf(b, sizeof b, "%d BPM", 40 + 2 * v); out = b; return true; }
        if (index == ktune) { std::snprintf(b, sizeof b, v > 0 ? "+%d ct" : "%d ct", v); out = b; return true; }
        if (index == kbend) { std::snprintf(b, sizeof b, "%d st", v); out = b; return true; }
        if (index == kdtime) { std::snprintf(b, sizeof b, "%d ms", v); out = b; return true; }
        if (index == kmodcut) { std::snprintf(b, sizeof b, v > 0 ? "+%d" : "%d", v); out = b; return true; }
        return false;
    }

    void prepare(double rate, int) override {
        sr = float(rate >= 16000 && rate <= 192000 ? rate : 44100);
        engine.allocate(sr);
        clearAll.store(true);
    }
    void reset() override { if (!keepNotes.exchange(false)) clearAll.store(true); }

    void lockStage() { while (stageBusy.test_and_set(std::memory_order_acquire)) {} }   // never from the audio thread
    void unlockStage() { stageBusy.clear(std::memory_order_release); }
    void saveExtraState(std::vector<uint8_t>& out) override {
        lockStage();
        const Chord& c = stagePending.load() ? staged.chord : chord;       // loaded and not taken yet: that is the state
        const Sequence& q = stagePending.load() ? staged.seq : seq;
        out.push_back(1);
        out.push_back(uint8_t(c.n));
        for (int i = 0; i < kMaxChord; i++) out.push_back(uint8_t(c.iv[i]));
        out.push_back(uint8_t(q.count & 255)); out.push_back(uint8_t(q.count >> 8));
        for (int i = 0; i < q.count; i++) {
            const SeqStep& s = q.step[i];
            out.push_back(uint8_t(s.n | (s.tie << 7)));
            for (int k = 0; k < s.n; k++) out.push_back(s.note[k]);
        }
        unlockStage();
    }
    void loadExtraState(const uint8_t* data, size_t size) override {
        if (size < 12 || data[0] != 1) return;
        Extra e;
        e.chord.n = std::max(1, std::min(int(data[1]), kMaxChord));
        for (int i = 0; i < kMaxChord; i++) e.chord.iv[i] = data[2 + i] & 127;
        const int count = std::min(int(data[10] | (data[11] << 8)), kSteps);
        size_t p = 12;
        for (int i = 0; i < count && p < size; i++) {
            SeqStep s;
            s.tie = data[p] >> 7; s.n = std::min(data[p] & 127, 8); p++;
            if (p + s.n > size) break;
            for (int k = 0; k < s.n; k++) s.note[k] = data[p++] & 127;
            e.seq.push(s);
        }
        lockStage();
        staged = e;
        stagePending.store(true, std::memory_order_release);
        unlockStage();
    }
    void takeStaged() {                                                   // audio thread
        if (!stagePending.load(std::memory_order_acquire) || stageBusy.test_and_set(std::memory_order_acquire)) return;
        chord = staged.chord; seq = staged.seq;
        stagePending.store(false);
        stageBusy.clear(std::memory_order_release);
        rec.drop(); seqRelease(); lastStep = -1; playIndex = -1; seqSerial++;
        const bool wantChord = getInt(kkeymode) == 1;                     // the loaded chord, not one captured from held keys
        if (wantChord != chordMode) { chordMode = wantChord; engine.releaseTag(0); }
    }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1) return;
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? float(ctx.sampleRate) : 44100;
        if (clearAll.exchange(false) || sr != rate) {
            sr = rate;
            engine.reset(sr);
            engine.wheel = engine.press = engine.bendWheel = 0;
            std::fill(keyDown, keyDown + 128, false); stackN = 0; pedal = false; rec.drop();
            seqN = 0; lastStep = -1; playIndex = -1; stepPos = 0; bufPos = kTick;
            for (int k = 0; k < kMom; k++) touchBack[k] = getInt(momId(k)) ? 1 : 0;
            tensLeft = 0;
            haveLast = false; curveKey[0] = curveKey[1] = -1; seqSerial++;
            quiet = int(2 * sr);
            chordMode = getInt(kkeymode) == 1;
            if (chordMode && getInt(khold)) { set(khold, 0); notifyHostParameterChanged(khold); }
            holdOn = getInt(khold) != 0; dblNow = getInt(kmode) != 0; writing = getInt(kwrite) != 0;
            if (writing && getInt(kstart)) { set(kstart, 0); notifyHostParameterChanged(kstart); }
            for (int i = 0; i < Count; i++) shown[i] = -1;
        }

        takeStaged();

        derive(ctx);
        const bool wantWrite = getInt(kwrite) != 0;
        const bool writeEdge = wantWrite != writing;
        if (writeEdge) { writing = wantWrite; rec.drop(); }
        if (writing && getInt(kstart) != 0) {                            // no playback while writing: the key steps back one
            if (!writeEdge) { seq.back(); rec.drop(); seqSerial++; }
            set(kstart, 0); notifyHostParameterChanged(kstart);
        }
        running = getInt(kstart) != 0;
        const bool wantHold = getInt(khold) != 0;
        if (wantHold && !holdOn && getInt(kkeymode) == 1) { set(kkeymode, 0); notifyHostParameterChanged(kkeymode); }   // Hold goes with Poly
        const bool wantChord = getInt(kkeymode) == 1;
        if (wantChord != chordMode) {
            if (wantChord) captureChord();                              // before Hold lets go of what it keeps
            chordMode = wantChord;
            engine.releaseTag(0);
            if (stackN > 0 && !chordMode) for (int i = 0; i < stackN; i++) engine.noteOn(stack[i], keyVel[stack[i]], 0);
        }
        bool holdNow = wantHold;
        if (holdNow && chordMode) { holdNow = false; set(khold, 0); notifyHostParameterChanged(khold); }   // Hold works with Poly only
        if (holdNow != holdOn) { holdOn = holdNow; if (!holdOn && !pedal) engine.dropSustain(); }
        const bool dbl = engine.s.dbl;
        if (dbl != dblNow) { dblNow = dbl; engine.modeChanged(); }
        momentary(ctx.numFrames);
        reportProgram();

        double bpm = ctx.transport.bpm;
        if (!ctx.transport.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 120;
        song = ctx.transport.playing && ctx.transport.ppqValid;

        int event = 0, done = 0;
        while (done < ctx.numFrames) {
            if (bufPos >= kTick) {
                while (event < ctx.numMidiEvents && ctx.midi[event].sampleOffset <= done) midi(ctx.midi[event++]);
                runSeq(bpm, ctx.transport.ppqPos + done * bpm / (60.0 * sr));
                engine.tick(buf[0], buf[1]);
                bufPos = 0;
            }
            const int n = std::min(kTick - bufPos, ctx.numFrames - done);
            for (int i = 0; i < n; i++) {
                ctx.outputs[0][done + i] = buf[0][bufPos + i];
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = buf[1][bufPos + i];
            }
            bufPos += n; done += n;
        }
        while (event < ctx.numMidiEvents) midi(ctx.midi[event++]);
        follow();
        show(ctx.numFrames);
    }
};
GC_PLUGIN_ENTRY(Keytarz)
