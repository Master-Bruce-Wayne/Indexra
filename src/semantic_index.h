#ifndef SEMANTIC_INDEX_H
#define SEMANTIC_INDEX_H

#include <utility>
#include <vector>

class SemanticIndex {
public:
  // Rejects empty, zero, non-finite, or dimensionally inconsistent vectors.
  bool addDocument(int docId, const std::vector<float> &embedding);
  std::vector<std::pair<int, double>> search(const std::vector<float> &query, int k) const;
private:
  std::vector<std::pair<int, std::vector<float>>> documents_;
};

#endif
