#ifndef EMBEDDER_H
#define EMBEDDER_H
#include <string>
#include <vector>

class Embedder {
public:
  std::vector<std::vector<float>> embed(const std::vector<std::string> &texts) const;
};
#endif
