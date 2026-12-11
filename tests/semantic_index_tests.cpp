#include "semantic_index.h"
#include <cmath>
#include <cstdlib>
#include <limits>

int main() {
  SemanticIndex index;
  if (index.addDocument(0, {}) || index.addDocument(0, {0, 0}) ||
      !index.addDocument(1, {3, 4}) || !index.addDocument(2, {0, 1}) ||
      index.addDocument(3, {1}) || index.addDocument(3, {1, std::numeric_limits<float>::infinity()})) return EXIT_FAILURE;
  auto hits = index.search({3, 4}, 2);
  if (hits.size() != 2 || hits[0].first != 1 || std::abs(hits[0].second - 1) > 1e-6 ||
      hits[1].first != 2 || std::abs(hits[1].second - 0.8) > 1e-6 ||
      !index.search({0, 0}, 2).empty() || !index.search({1}, 2).empty()) return EXIT_FAILURE;
  if (!index.addDocument(1, {0, -1}) || index.search({0, 1}, 1)[0].first != 2) return EXIT_FAILURE;
}
