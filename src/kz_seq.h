// Keytarz's step-time sequencer: up to 256 events. A note of a chord is one event, a tie is one event a step, a rest is one
// event. A step is a sixteenth note. No host in here.
#pragma once
#include <cstdint>
#include <cstring>

namespace kz {

constexpr int kEvents = 256, kSteps = 256;

struct SeqStep { uint8_t n = 0, tie = 0, note[8] = {0}; };      // n = 0 and tie = 0: a rest

struct Sequence {
    SeqStep step[kSteps];
    int count = 0, events = 0;
    void clear() { count = events = 0; }
    static int cost(const SeqStep& s) { return s.tie ? 1 : s.n > 0 ? s.n : 1; }
    bool push(const SeqStep& s) {
        if (count >= kSteps || events + cost(s) > kEvents) return false;
        step[count++] = s; events += cost(s);
        return true;
    }
    void back() { if (count > 0) events -= cost(step[--count]); }          // START/STOP while writing
    bool rest() { SeqStep s; return push(s); }
    bool tie() { SeqStep s; s.tie = 1; return count > 0 && push(s); }
    bool notes(const uint8_t* n, int k) {
        SeqStep s; s.n = uint8_t(k > 8 ? 8 : k);
        std::memcpy(s.note, n, s.n);
        return push(s);
    }
    // the note step that sounds at step i (through ties), -1 if it is silent
    int sounding(int i) const {
        while (i >= 0 && step[i].tie) i--;
        return i >= 0 && step[i].n > 0 ? i : -1;
    }
};

// What is recorded from the keys: the notes pressed since all keys were up, and STEP presses while they were down.
struct Recorder {
    uint8_t buf[8];
    int n = 0, ties = 0;
    void press(int note) {
        for (int i = 0; i < n; i++) if (buf[i] == note) return;
        if (n < 8) buf[n++] = uint8_t(note);
    }
    void allUp(Sequence& q) {
        if (n > 0 && q.notes(buf, n)) for (int i = 0; i < ties; i++) q.tie();
        n = ties = 0;
    }
    void stepKey(Sequence& q, bool keysDown) {
        if (keysDown && n > 0) ties++;
        else q.rest();
    }
    void drop() { n = ties = 0; }
};
}
