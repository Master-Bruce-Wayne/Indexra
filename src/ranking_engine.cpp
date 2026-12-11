#include "ranking_engine.h"
#include <queue>
#include <cmath>
#include <algorithm>
#include <unordered_set>

std::vector<std::pair<int, double>> RankingEngine::fuseRRF(
    const std::vector<std::pair<int, double>> &lexical,
    const std::vector<std::pair<int, double>> &semantic,
    int k, int rrfK) const {
  if (k <= 0 || rrfK < 0) return {};
  std::unordered_map<int, double> scores;
  // RRF combines positions, not raw scores, because lexical and cosine scores
  // are on different scales. A document contributes at most once per list.
  auto accumulate = [&](const auto &results) {
    std::unordered_set<int> seen;
    for (std::size_t i = 0; i < results.size(); ++i)
      if (seen.insert(results[i].first).second)
        scores[results[i].first] += 1.0 / (static_cast<double>(rrfK) + i + 1.0);
  };
  accumulate(lexical);
  accumulate(semantic);
  std::vector<std::pair<int, double>> result(scores.begin(), scores.end());
  std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
    return a.second == b.second ? a.first < b.first : a.second > b.second;
  });
  if (result.size() > static_cast<std::size_t>(k)) result.resize(k);
  return result;
}

std::vector<std::pair<int, int>> RankingEngine::rankTF(
    const std::unordered_map<int, int> &docFreq,
    int k)
{
  std::priority_queue<
      std::pair<int, int>,
      std::vector<std::pair<int, int>>,
      std::greater<>>
      minHeap;

  for (const auto &[docId, tf] : docFreq)
  {
    minHeap.push({tf, docId});
    if (minHeap.size() > static_cast<size_t>(k))
      minHeap.pop();
  }

  std::vector<std::pair<int, int>> result;
  while (!minHeap.empty())
  {
    result.push_back({minHeap.top().second,
                      minHeap.top().first});
    minHeap.pop();
  }

  std::reverse(result.begin(), result.end());
  return result;
}

std::vector<std::pair<int, double>> RankingEngine::rankTFIDF(
    const std::unordered_map<int, int> &docFreq,
    int totalDocs,
    int docsWithWord,
    int k)
{
  // docsWithWord is currently the total number of blended query candidates,
  // so this is one shared IDF for the query rather than a per-term IDF.
  double idf = std::log(
      1.0 + static_cast<double>(totalDocs) / docsWithWord);

  std::priority_queue<
      std::pair<double, int>,
      std::vector<std::pair<double, int>>,
      std::greater<>>
      minHeap;

  for (const auto &[docId, rawTF] : docFreq)
  {
    double tf = 1.0 + std::log(rawTF);

    double score = tf * idf;
    minHeap.push({score, docId});

    if (minHeap.size() > static_cast<size_t>(k))
      minHeap.pop();
  }

  std::vector<std::pair<int, double>> result;
  while (!minHeap.empty())
  {
    result.push_back({minHeap.top().second,
                      minHeap.top().first});
    minHeap.pop();
  }

  std::reverse(result.begin(), result.end());
  return result;
}
