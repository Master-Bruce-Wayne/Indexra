#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "inverted_index.h"
#include "embedder.h"
#include "semantic_index.h"
#include "query_processor.h"
#include "ranking_engine.h"
#include "tokenizer.h"
#include "trie.h"

// ANSI Color Codes for terminal aesthetics
namespace Color {
const std::string RESET = "\033[0m";
const std::string BOLD = "\033[1m";
const std::string GREEN = "\033[32m";
const std::string CYAN = "\033[36m";
const std::string YELLOW = "\033[33m";
const std::string RED = "\033[31m";
const std::string MAGENTA = "\033[35m";
} // namespace Color

namespace {
constexpr int AND_BOOST = 10;
constexpr int CANDIDATE_LIMIT = 15;
constexpr int DISPLAY_LIMIT = 5;
using SearchResults = std::vector<std::pair<int, double>>;

// Give documents containing every query term an additional frequency boost.
SearchResults searchLexical(const std::vector<std::string> &queryTokens,
                            const InvertedIndex &index,
                            QueryProcessor &processor, RankingEngine &ranker) {
  std::vector<std::unordered_map<int, int>> postingLists;
  for (const auto &token : queryTokens)
    postingLists.push_back(index.search(token));

  const auto andResult = processor.processAndQuery(postingLists);
  auto blended = processor.processOrQuery(postingLists);
  for (const auto &[docId, frequency] : andResult)
    blended[docId] += frequency * AND_BOOST;

  if (blended.empty())
    return {};
  // The current scorer uses the number of candidates as one query-wide IDF.
  return ranker.rankTFIDF(blended, index.getTotalDocuments(),
                          static_cast<int>(blended.size()), CANDIDATE_LIMIT);
}

void printResults(const std::string &label, const SearchResults &ranked,
                  const std::vector<std::string> &docs, double micros) {
  const auto shown = std::min(ranked.size(), static_cast<size_t>(DISPLAY_LIMIT));
  std::cout << "\n" << Color::GREEN << " [" << label << ": " << shown
            << " results found in " << micros << " us]\n" << Color::RESET;
  std::cout << std::string(60, '-') << "\n";
  std::cout << std::setw(6) << "Rank" << std::setw(6) << "DocID"
            << std::setw(12) << "Score" << "  Snippet\n";
  std::cout << std::string(60, '-') << "\n";

  for (size_t i = 0; i < shown; ++i) {
    const auto &[docId, score] = ranked[i];
    std::cout << std::setw(6) << i + 1 << std::setw(6) << docId
              << std::setw(12) << std::fixed << std::setprecision(4) << score
              << "  " << Color::BOLD << docs[docId].substr(0, 45) << "..."
              << Color::RESET << "\n";
  }
  std::cout << "\n";
}
} // namespace

void printBanner() {
  std::cout << Color::CYAN << Color::BOLD << R"(
  ___           _
 |_ _|_ __   __| | _____  ___ __ __ _
  | || '_ \ / _` |/ _ \ \/ / '__/ _` |
  | || | | | (_| |  __/>  <| | | (_| |
 |___|_| |_|\__,_|\___/_/\_\_|  \__,_|

)" << Color::RESET;
  std::cout << Color::BOLD << " High-Performance Search Engine Core (C++23)\n"
            << Color::RESET;
  std::cout << " Type your query, or type " << Color::RED << "'/exit'"
            << Color::RESET << " to quit.\n";
  std::cout << " Type " << Color::MAGENTA << "'/auto <prefix>'" << Color::RESET
            << " for autocomplete demo.\n";
  std::cout << " Use /mode lexical|semantic|hybrid or /compare <query>.\n";
  std::cout << std::string(50, '=') << "\n\n";
}

int main() {
  Tokenizer tokenizer;
  InvertedIndex index;
  RankingEngine ranker;
  QueryProcessor processor;
  Trie trie;
  Embedder embedder;
  SemanticIndex semanticIndex;
  bool semanticReady = false;
  std::string mode = "lexical";

  std::vector<std::string> docs = {
      "Data Structures and Algorithms form the core of computer science",
      "advanced data structures like Segment trees and Fenwick trees",
      "graph algorithms include bfs, dfs, Dijkstra and Bellman ford",
      "dynamic programming is a powerful ALGorithmic technique",
      "competitive programming requires strong data structures knowledge.",
      "C plus plus is widely used for systems programming and performance",
      "hash maps and hash TABles provide average constant time access.",
      "binary search trees heaps and tries are fundamental data structures",
      "search engines use inverted index ranking and query processing",
      "tf idf is a ranking ALGorithm used in information retrieval",
      "autocomplete systems use trie data structures for fast prefix search",
      "large scale systems require efficient indexing and caching.",
      "algorithms and data structures are essential for coding interviews",
      "machine learning models depend on data preprocessing and algorithms",
      "operating systems use SCHeduling algorithms and memory management"};

  std::cout << Color::YELLOW << "[SYSTEM] " << Color::RESET
            << "Booting Indexra and ingesting corpus...\n";

  auto start_index = std::chrono::high_resolution_clock::now();
  // Autocomplete needs complete surface words; retrieval uses stemmed words.
  for (size_t docId = 0; docId < docs.size(); ++docId) {
    auto rawTokens = tokenizer.tokenize(docs[docId], false);
    for (const auto &token : rawTokens)
      trie.insert(token);
    index.addDocument(static_cast<int>(docId), tokenizer.tokenize(docs[docId]));
  }
  try {
    auto embeddings = embedder.embed(docs);
    semanticReady = true;
    for (size_t i = 0; i < embeddings.size(); ++i)
      if (!semanticIndex.addDocument(static_cast<int>(i), embeddings[i]))
        throw std::runtime_error("invalid document embedding");
  } catch (const std::exception &e) {
    semanticReady = false;
    std::cerr << "[WARNING] Semantic search unavailable: " << e.what() << "\n";
  }
  if (semanticReady)
    mode = "hybrid";
  auto end_index = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double, std::milli> index_time =
      end_index - start_index;

  std::cout << Color::GREEN << "[OK] " << Color::RESET << "Indexed "
            << index.getTotalDocuments() << " documents in " << Color::BOLD
            << index_time.count() << " ms\n\n"
            << Color::RESET;

  printBanner();
  std::cout << " Search mode: " << mode << "\n\n";

  std::string input;

  while (true) {
    std::cout << Color::CYAN << "indexra> " << Color::RESET;
    if (!std::getline(std::cin, input) || input == "/exit")
      break;
    if (input.empty())
      continue;

    if (input.rfind("/mode ", 0) == 0) {
      std::string requested = input.substr(6);
      if (requested != "lexical" && requested != "semantic" && requested != "hybrid")
        std::cout << "Unknown mode. Choose lexical, semantic, or hybrid.\n";
      else if (requested != "lexical" && !semanticReady)
        std::cout << "Semantic search is unavailable; check model and dependencies.\n";
      else { mode = requested; std::cout << "Mode: " << mode << "\n"; }
      continue;
    }

    if (input.substr(0, 5) == "/auto") {
      std::string prefix = input.size() > 6 ? input.substr(6) : "";
      auto prefixTokens = tokenizer.tokenize(prefix, false);
      std::string normalizedPrefix = prefixTokens.empty() ? "" : prefixTokens.back();
      auto suggestions = trie.autocomplete(normalizedPrefix);
      std::cout << Color::MAGENTA << " Autocomplete for '" << prefix << "':\n"
                << Color::RESET;
      if (suggestions.empty())
        std::cout << "   (No suggestions)\n";
      else
        for (const auto &word : suggestions)
          std::cout << "   - " << word << "\n";
      std::cout << "\n";
      continue;
    }

    bool compare = input.rfind("/compare ", 0) == 0;
    std::string query = compare ? input.substr(9) : input;
    if (compare && !semanticReady) {
      std::cout << "Semantic search is unavailable; check model and dependencies.\n";
      continue;
    }
    auto start_query = std::chrono::high_resolution_clock::now();

    auto queryTokens = tokenizer.tokenize(query);
    if (queryTokens.empty())
      continue;

    auto lexical = searchLexical(queryTokens, index, processor, ranker);
    auto lexicalEnd = std::chrono::high_resolution_clock::now();
    std::vector<std::pair<int, double>> semantic;
    if (compare || mode != "lexical") {
      try {
        auto vectors = embedder.embed({query});
        semantic = semanticIndex.search(vectors.at(0), CANDIDATE_LIMIT);
      } catch (const std::exception &e) {
        std::cerr << "Semantic query failed: " << e.what() << "\n";
        continue;
      }
    }
    auto semanticEnd = std::chrono::high_resolution_clock::now();
    auto hybrid = ranker.fuseRRF(lexical, semantic, DISPLAY_LIMIT);

    auto end_query = std::chrono::high_resolution_clock::now();
    auto elapsed = [](auto from, auto to) { return std::chrono::duration<double, std::micro>(to - from).count(); };
    if (compare) {
      printResults("lexical", lexical, docs, elapsed(start_query, lexicalEnd));
      printResults("semantic", semantic, docs, elapsed(lexicalEnd, semanticEnd));
      printResults("hybrid", hybrid, docs, elapsed(start_query, end_query));
    } else if (mode == "lexical") printResults(mode, lexical, docs, elapsed(start_query, lexicalEnd));
    else if (mode == "semantic") printResults(mode, semantic, docs, elapsed(lexicalEnd, semanticEnd));
    else printResults(mode, hybrid, docs, elapsed(start_query, end_query));
  }

  std::cout << Color::YELLOW << "Shutting down Indexra.\n" << Color::RESET;
  return 0;
}
