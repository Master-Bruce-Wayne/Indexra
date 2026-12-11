#include "tokenizer.h"
#include "stemmer.h"
#include <cctype>

bool Tokenizer::isValidChar(char c)
{
  return std::isalnum(static_cast<unsigned char>(c));
}

std::vector<std::string> Tokenizer::tokenize(const std::string &text,
                                             bool applyStemming)
{
  std::vector<std::string> tokens;
  std::string current;

  for (char c : text)
  {
    if (isValidChar(c))
    {
      current += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    else
    {
      if (!current.empty())
      {
        tokens.push_back(applyStemming ? Stemmer::stem(current) : current);
        current.clear();
      }
    }
  }
  if (!current.empty())
  {
    tokens.push_back(applyStemming ? Stemmer::stem(current) : current);
  }
  return tokens;
}
