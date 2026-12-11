#include "ranking_engine.h"
#include <cmath>
#include <cstdlib>

int main() {
  RankingEngine ranker;
  auto results = ranker.fuseRRF({{1, 100}, {2, 1}}, {{2, 0.8}, {3, 0.5}}, 3);
  if (results.size() != 3 || results[0].first != 2 ||
      std::abs(results[0].second - (1.0 / 61 + 1.0 / 62)) > 1e-12 ||
      results[1].first != 1 || results[2].first != 3 ||
      !ranker.fuseRRF({}, {}, 5).empty() ||
      !ranker.fuseRRF({{1, 1}}, {}, 0).empty()) return EXIT_FAILURE;
}
