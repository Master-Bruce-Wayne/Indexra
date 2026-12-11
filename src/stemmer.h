#ifndef STEMMER_H
#define STEMMER_H

#include <string>

// English Porter stemming for the lexical index.  The interface deliberately
// has no state, so tokenization remains safe to use from future parallel
// ingestion code.
class Stemmer {
public:
  static std::string stem(const std::string &word);
};

#endif
