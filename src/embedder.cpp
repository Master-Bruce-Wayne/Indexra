#include "embedder.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>

#ifndef INDEXRA_EMBED_SCRIPT
#define INDEXRA_EMBED_SCRIPT "scripts/onnx_embed.py"
#endif

std::vector<std::vector<float>>
Embedder::embed(const std::vector<std::string> &texts) const {
  if (texts.empty())
    return {};
  const std::string script = INDEXRA_EMBED_SCRIPT;
  if (script.find_first_of("\"\r\n$`%!&|<>^()") != std::string::npos)
    throw std::runtime_error("Invalid embedder script path");
#ifdef _WIN32
  std::string command = "python \"" + script + "\"";
#else
  std::string command = "python3 \"" + script + "\"";
#endif
  // Hex encoding keeps user text out of the shell syntax; the helper decodes
  // each argument as UTF-8 before tokenizing it.
  constexpr char hex[] = "0123456789abcdef";
  for (const auto &text : texts) {
    command += " ";
    if (text.empty())
      command += "\"\"";
    for (unsigned char c : text) {
      command += hex[c >> 4];
      command += hex[c & 15];
    }
  }
#ifdef _WIN32
  FILE *pipe = _popen(command.c_str(), "r");
#else
  FILE *pipe = popen(command.c_str(), "r");
#endif
  if (!pipe)
    throw std::runtime_error("Could not start ONNX helper");
  std::string output;
  char buffer[4096];
  while (std::fgets(buffer, sizeof buffer, pipe))
    output += buffer;
#ifdef _WIN32
  int status = _pclose(pipe);
#else
  int status = pclose(pipe);
#endif
  if (status != 0)
    throw std::runtime_error("ONNX helper failed; check model and Python dependencies");
  // The helper writes one whitespace-separated 384-dimensional vector per line.
  std::vector<std::vector<float>> result;
  std::istringstream lines(output);
  std::string line;
  while (std::getline(lines, line)) {
    std::istringstream values(line);
    std::vector<float> vector;
    float value;
    while (values >> value)
      vector.push_back(value);
    if (vector.size() != 384)
      throw std::runtime_error("Unexpected model embedding dimensions");
    result.push_back(std::move(vector));
  }
  if (result.size() != texts.size())
    throw std::runtime_error("Unexpected number of model embeddings");
  return result;
}
