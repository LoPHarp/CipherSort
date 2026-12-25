// LoPHarp · CipherSort
#pragma once
#include "crypto/container.h"

#include <QString>

namespace cs {

struct PasswordOptions
{
    int length = 20;
    bool lower = true;
    bool upper = true;
    bool digits = true;
    bool symbols = true;
    bool skipLookalikes = true; // I l 1 | O 0 o
};

// Unbiased, with at least one character from every chosen set.
// Empty when no set is chosen or the length cannot fit them.
QString generatePassword(const PasswordOptions &options);

// "word-word-word-word": easier to remember, 11 bits per word.
QString generatePhrase(int words, QChar separator = '-');

// Roughly how many bits an informed guesser needs. Knows about words, years,
// keyboard rows, runs and repeats; anything else counts as random.
double passwordBits(const QString &password);

// Seconds to try half of all guesses on a hundred strong video cards.
double crackSeconds(double bits, const KdfParams &params);

}
