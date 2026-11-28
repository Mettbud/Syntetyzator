#include "chords.h"

#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace chords {
namespace {

const int kMajor[7] = {0, 2, 4, 5, 7, 9, 11};
const int kMinor[7] = {0, 2, 3, 5, 7, 8, 10};
const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

struct Suffix {
    uint16_t mask;  // bity klas dźwięków względem prymy
    const char* s;
};
constexpr uint16_t M(int a, int b = -1, int c = -1, int d = -1, int e = -1) {
    return (uint16_t)((1u << a) | (b >= 0 ? 1u << b : 0) | (c >= 0 ? 1u << c : 0) |
                      (d >= 0 ? 1u << d : 0) | (e >= 0 ? 1u << e : 0));
}
const Suffix kSuffixes[] = {
    {M(0, 4, 7), ""},          {M(0, 3, 7), "m"},           {M(0, 3, 6), "dim"},
    {M(0, 4, 8), "aug"},       {M(0, 5, 7), "sus4"},        {M(0, 2, 7), "sus2"},
    {M(0, 4, 7, 11), "maj7"},  {M(0, 3, 7, 10), "m7"},      {M(0, 4, 7, 10), "7"},
    {M(0, 3, 6, 10), "m7b5"},  {M(0, 3, 6, 9), "dim7"},     {M(0, 2, 4, 7), "add9"},
    {M(0, 2, 3, 7), "madd9"},  {M(0, 4, 7, 9), "6"},        {M(0, 3, 7, 9), "m6"},
    {M(0, 2, 4, 7, 11), "maj9"}, {M(0, 2, 3, 7, 10), "m9"}, {M(0, 2, 4, 7, 10), "9"},
    {M(0, 2, 3, 6, 10), "m9b5"}, {M(0, 2, 3, 6), "dim9"},   {M(0, 3, 6, 9), "dim6"},
    {M(0, 3, 7, 11), "mMaj7"},
};

int scaleNote(const int* sc, int i) { return sc[i % 7] + 12 * (i / 7); }

}  // namespace

const char* modLabel(Mod m) {
    static const char* const k[kModCount] = {"", "maj/min", "7", "7th", "add9", "sus4", "6", "sus2", "9th"};
    return k[m];
}

const char* keyName(int key) { return kNames[((key % 12) + 12) % 12]; }

void noteName(int midi, char* buf) {
    snprintf(buf, 6, "%s%d", kNames[midi % 12], (midi / 12 - 1) % 10);
}

const char* romanNumeral(bool minorKey, int degree) {
    static const char* const kMaj[7] = {"I", "ii", "iii", "IV", "V", "vi", "vii"};
    static const char* const kMin[7] = {"i", "ii", "III", "iv", "v", "VI", "VII"};
    return (minorKey ? kMin : kMaj)[degree % 7];
}

Chord build(int key, bool minorKey, int degree, Mod mod) {
    const int* sc = minorKey ? kMinor : kMajor;
    Chord c;
    const int rootSemi = scaleNote(sc, degree);
    c.root = (key + rootSemi) % 12;
    int third = scaleNote(sc, degree + 2) - rootSemi;
    int fifth = scaleNote(sc, degree + 4) - rootSemi;
    const int seventh = scaleNote(sc, degree + 6) - rootSemi;
    int extra[2] = {-1, -1};

    switch (mod) {
        case kFlip:
            third = third == 4 ? 3 : 4;
            fifth = 7;
            break;
        case kDom7:
            third = 4;
            fifth = 7;
            extra[0] = 10;
            break;
        case kSeventh: extra[0] = seventh; break;
        case kAdd9: extra[0] = 14; break;
        case kSus4:
            third = 5;
            fifth = 7;
            break;
        case kSixth:
            if (fifth == 6) fifth = 7;
            extra[0] = 9;
            break;
        case kSus2:
            third = 2;
            fifth = 7;
            break;
        case kNinth:
            extra[0] = seventh;
            extra[1] = 14;
            break;
        default: break;
    }
    c.iv[c.count++] = 0;
    c.iv[c.count++] = third;
    c.iv[c.count++] = fifth;
    for (int e : extra)
        if (e >= 0) c.iv[c.count++] = e;

    uint16_t mask = 0;
    for (int i = 0; i < c.count; ++i) mask |= (uint16_t)(1u << (c.iv[i] % 12));
    const char* suf = "?";
    for (const auto& s : kSuffixes)
        if (s.mask == mask) {
            suf = s.s;
            break;
        }
    snprintf(c.name, sizeof(c.name), "%s%s", kNames[c.root], suf);
    return c;
}

int voice(const Chord& c, const int* prev, int prevCount, bool voiceLeading, int center, int* out) {
    // Klasy dźwięków (bez duplikatów), rosnąco względem prymy.
    int pcs[6] = {};
    int n = 0;
    for (int i = 0; i < c.count; ++i) {
        const int pc = (c.root + c.iv[i]) % 12;
        bool dup = false;
        for (int j = 0; j < n; ++j) dup |= pcs[j] == pc;
        if (!dup) pcs[n++] = pc;
    }

    auto build = [&](int inversion, int firstNote, int* dst) {
        int last = firstNote;
        dst[0] = firstNote;
        for (int i = 1; i < n; ++i) {
            const int pc = pcs[(inversion + i) % n];
            int note = last + ((pc - last % 12 + 12) % 12);
            if (note == last) note += 12;
            dst[i] = note;
            last = note;
        }
    };

    if (!voiceLeading || prevCount == 0) {
        // Pozycja zasadnicza, pryma w oktawie środka.
        int first = center - 5 + ((pcs[0] - (center - 5) % 12 + 12) % 12);
        build(0, first, out);
        if (!voiceLeading) return n;
        return n;
    }

    // Voice leading: wybierz przewrót, w którym palce "przesuwają się" najmniej.
    int best[6];
    int bestCost = 1 << 30;
    for (int inv = 0; inv < n; ++inv) {
        for (int base = center - 12; base <= center + 4; base += 12) {
            const int pc = pcs[inv];
            const int first = base + ((pc - base % 12 + 12) % 12);
            int cand[6];
            build(inv, first, cand);
            int cost = 0;
            for (int i = 0; i < n; ++i) {
                int dmin = 99;
                for (int j = 0; j < prevCount; ++j) dmin = std::min(dmin, std::abs(cand[i] - prev[j]));
                cost += dmin;
            }
            for (int j = 0; j < prevCount; ++j) {
                int dmin = 99;
                for (int i = 0; i < n; ++i) dmin = std::min(dmin, std::abs(cand[i] - prev[j]));
                cost += dmin;
            }
            // Trzymaj się blisko środka rejestru, żeby akordy nie "uciekały".
            const int mid = (cand[0] + cand[n - 1]) / 2;
            cost += std::abs(mid - (center + 4)) / 2;
            if (cand[0] < center - 10 || cand[n - 1] > center + 21) cost += 20;
            if (cost < bestCost) {
                bestCost = cost;
                std::memcpy(best, cand, sizeof(int) * n);
            }
        }
    }
    std::memcpy(out, best, sizeof(int) * n);
    return n;
}

}  // namespace chords
