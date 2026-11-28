// Teoria akordów: akordy diatoniczne tonacji, modyfikatory z joysticka, nazwy, voice leading.
#pragma once
#include <cstdint>

namespace chords {

// Modyfikator wybierany odchyleniem joysticka (8 kierunków).
enum Mod : uint8_t {
    kNone,
    kFlip,     // góra:          dur <-> moll
    kDom7,     // góra-prawo:    akord septymowy dominantowy (7)
    kSeventh,  // prawo:         septyma z tonacji (maj7 / m7 / m7b5)
    kAdd9,     // dół-prawo:     add9
    kSus4,     // dół:           sus4
    kSixth,    // dół-lewo:      seksta (6 / m6)
    kSus2,     // lewo:          sus2
    kNinth,    // góra-lewo:     nona (maj9 / m9 / 9)
    kModCount
};

const char* modLabel(Mod m);  // krótka etykieta, np. "+7", "sus4"

struct Chord {
    int root = 0;          // klasa dźwięku 0..11 (0 = C)
    int iv[6] = {};        // interwały od prymy (półtony)
    int count = 0;
    char name[12] = {};    // np. "Am7", "Fmaj9"
};

// degree 0..6 (I..vii), key 0..11, minorKey = tonacja molowa (eolska)
Chord build(int key, bool minorKey, int degree, Mod mod);

// Rozkład akordu na konkretne dźwięki MIDI (rosnąco). Zwraca liczbę dźwięków.
// prev/prevCount: poprzedni akord (dla voice leading), center: środek rejestru (np. 60).
int voice(const Chord& c, const int* prev, int prevCount, bool voiceLeading, int center, int* out);

const char* keyName(int key);          // "C", "C#", ...
void noteName(int midi, char* buf);     // "C4", "F#3" (buf >= 6 znaków)
const char* romanNumeral(bool minorKey, int degree);

}  // namespace chords
