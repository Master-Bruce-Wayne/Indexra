#include "semantic_index.h"
#include <algorithm>
#include <cmath>

namespace {
// Normalize once so cosine similarity becomes a simple dot product.
bool normalize(std::vector<float> &vector) {
  double norm = 0;
  for (float value : vector) {
    if (!std::isfinite(value))
      return false;
    norm += static_cast<double>(value) * value;
  }
  if (norm == 0 || !std::isfinite(norm))
    return false;
  norm = std::sqrt(norm);
  for (float &value : vector)
    value = static_cast<float>(value / norm);
  return true;
}
} // namespace

bool SemanticIndex::addDocument(int docId, const std::vector<float> &embedding) {
  if (!documents_.empty() && embedding.size() != documents_.front().second.size())
    return false;
  auto normalized = embedding;
  if (!normalize(normalized))
    return false;
  auto existing = std::find_if(documents_.begin(), documents_.end(),
                               [docId](const auto &entry) { return entry.first == docId; });
  if (existing != documents_.end())
    existing->second = std::move(normalized);
  else
    documents_.emplace_back(docId, std::move(normalized));
  return true;
}

std::vector<std::pair<int, double>>
SemanticIndex::search(const std::vector<float> &query, int k) const {
  if (k <= 0 || documents_.empty() ||
      query.size() != documents_.front().second.size())
    return {};
  auto normalized = query;
  if (!normalize(normalized))
    return {};
  std::vector<std::pair<int, double>> results;
  for (const auto &[id, vector] : documents_) {
    double score = 0;
    for (std::size_t i = 0; i < vector.size(); ++i)
      score += static_cast<double>(vector[i]) * normalized[i];
    results.emplace_back(id, score);
  }
  std::sort(results.begin(), results.end(), [](const auto &a, const auto &b) {
    return a.second == b.second ? a.first < b.first : a.second > b.second;
  });
  if (results.size() > static_cast<std::size_t>(k))
    results.resize(k);
  return results;
}
