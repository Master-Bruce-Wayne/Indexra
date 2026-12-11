#include "stemmer.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace {

bool isConsonant(const std::string &word, std::size_t i) {
  const char c = word[i];
  if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
    return false;
  return c != 'y' || i == 0 || !isConsonant(word, i - 1);
}

bool hasVowel(const std::string &word, std::size_t end) {
  for (std::size_t i = 0; i < end; ++i)
    if (!isConsonant(word, i))
      return true;
  return false;
}

// Porter measure: count vowel-to-consonant transitions in the stem prefix.
int measure(const std::string &word, std::size_t end) {
  int m = 0;
  bool previousWasVowel = false;
  for (std::size_t i = 0; i < end; ++i) {
    const bool vowel = !isConsonant(word, i);
    if (!vowel && previousWasVowel)
      ++m;
    previousWasVowel = vowel;
  }
  return m;
}

bool endsWithDoubleConsonant(const std::string &word) {
  const std::size_t n = word.size();
  return n >= 2 && word[n - 1] == word[n - 2] && isConsonant(word, n - 1);
}

bool cvc(const std::string &word) {
  const std::size_t n = word.size();
  if (n < 3 || !isConsonant(word, n - 1) || isConsonant(word, n - 2) ||
      !isConsonant(word, n - 3))
    return false;
  const char c = word[n - 1];
  return c != 'w' && c != 'x' && c != 'y';
}

bool replaceSuffix(std::string &word, std::string_view suffix,
                   std::string_view replacement, int minimumMeasure) {
  if (!word.ends_with(suffix))
    return false;
  const std::size_t stemEnd = word.size() - suffix.size();
  if (measure(word, stemEnd) <= minimumMeasure)
    return false;
  word.replace(stemEnd, suffix.size(), replacement);
  return true;
}

// Steps 1a-1c handle plurals, verb endings and terminal y.
void step1a(std::string &word) {
  if (word.ends_with("sses")) word.replace(word.size() - 4, 4, "ss");
  else if (word.ends_with("ies")) word.replace(word.size() - 3, 3, "i");
  else if (word.ends_with("ss")) return;
  else if (word.ends_with('s')) word.pop_back();
}

void step1b(std::string &word) {
  if (replaceSuffix(word, "eed", "ee", 0)) return;
  std::size_t stemEnd = 0;
  if (word.ends_with("ed")) stemEnd = word.size() - 2;
  else if (word.ends_with("ing")) stemEnd = word.size() - 3;
  else return;
  if (!hasVowel(word, stemEnd)) return;
  word.erase(stemEnd);
  if (word.ends_with("at") || word.ends_with("bl") || word.ends_with("iz")) word += 'e';
  else if (endsWithDoubleConsonant(word) && !word.ends_with('l') &&
           !word.ends_with('s') && !word.ends_with('z')) word.pop_back();
  else if (measure(word, word.size()) == 1 && cvc(word)) word += 'e';
}

void step1c(std::string &word) {
  if (word.ends_with('y') && word.size() > 1 && hasVowel(word, word.size() - 1))
    word.back() = 'i';
}

// Steps 2-4 reduce derivational suffixes when the stem is long enough.
void step2(std::string &word) {
  constexpr std::array<std::pair<std::string_view, std::string_view>, 20> rules{{
      {"ational", "ate"}, {"tional", "tion"}, {"enci", "ence"}, {"anci", "ance"},
      {"izer", "ize"}, {"abli", "able"}, {"alli", "al"}, {"entli", "ent"},
      {"eli", "e"}, {"ousli", "ous"}, {"ization", "ize"}, {"ation", "ate"},
      {"ator", "ate"}, {"alism", "al"}, {"iveness", "ive"}, {"fulness", "ful"},
      {"ousness", "ous"}, {"aliti", "al"}, {"iviti", "ive"}, {"biliti", "ble"},
  }};
  for (const auto &[suffix, replacement] : rules)
    if (replaceSuffix(word, suffix, replacement, 0)) return;
}

void step3(std::string &word) {
  constexpr std::array<std::pair<std::string_view, std::string_view>, 7> rules{{
      {"icate", "ic"}, {"ative", ""}, {"alize", "al"}, {"iciti", "ic"},
      {"ical", "ic"}, {"ful", ""}, {"ness", ""},
  }};
  for (const auto &[suffix, replacement] : rules)
    if (replaceSuffix(word, suffix, replacement, 0)) return;
}

void step4(std::string &word) {
  constexpr std::array<std::string_view, 19> suffixes{{
      "al", "ance", "ence", "er", "ic", "able", "ible", "ant", "ement", "ment",
      "ent", "ion", "ou", "ism", "ate", "iti", "ous", "ive", "ize",
  }};
  for (const auto suffix : suffixes) {
    if (!word.ends_with(suffix)) continue;
    const std::size_t stemEnd = word.size() - suffix.size();
    if (measure(word, stemEnd) <= 1) return;
    if (suffix != "ion" || (stemEnd > 0 && (word[stemEnd - 1] == 's' || word[stemEnd - 1] == 't')))
      word.erase(stemEnd);
    return;
  }
}

// Step 5 removes a final e or doubled l when the measure permits it.
void step5(std::string &word) {
  if (word.ends_with('e')) {
    const std::size_t stemEnd = word.size() - 1;
    const int m = measure(word, stemEnd);
    if (m > 1 || (m == 1 && !cvc(word.substr(0, stemEnd)))) word.pop_back();
  }
  if (word.ends_with("ll") && measure(word, word.size()) > 1) word.pop_back();
}

} // namespace

std::string Stemmer::stem(const std::string &word) {
  if (word.size() <= 2) return word;
  std::string result = word;
  step1a(result);
  step1b(result);
  step1c(result);
  step2(result);
  step3(result);
  step4(result);
  step5(result);
  return result;
}
