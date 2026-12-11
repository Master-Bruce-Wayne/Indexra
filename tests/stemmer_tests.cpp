#include "stemmer.h"
#include "tokenizer.h"

#include <cassert>
#include <string>
#include <vector>

int main() {
  assert(Stemmer::stem("trees") == "tree");
  assert(Stemmer::stem("algorithmic") == "algorithm");
  assert(Stemmer::stem("algorithms") == "algorithm");
  assert(Stemmer::stem("programming") == "program");
  assert(Stemmer::stem("is") == "is");

  Tokenizer tokenizer;
  assert((tokenizer.tokenize("Trees, algorithmic!", false) ==
          std::vector<std::string>{"trees", "algorithmic"}));
  assert((tokenizer.tokenize("Trees, algorithmic!") ==
          std::vector<std::string>{"tree", "algorithm"}));
}
