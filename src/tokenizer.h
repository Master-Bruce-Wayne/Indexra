#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <string>
#include <vector>

class Tokenizer
{
private:
  bool isValidChar(char c);

public:
  // Stemming is enabled for lexical retrieval.  Callers building word-facing
  // features (such as autocomplete) can retain normalized surface forms.
  std::vector<std::string> tokenize(const std::string &text,
                                    bool applyStemming = true);
};

#endif
