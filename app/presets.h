#pragma once
#include <QString>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

namespace presets {

// The answers to the questionnaire. Each value is a row or column index in
// the tables in presets.cpp, so keep the order in sync with them.
enum class Use { kHomework, kWriting, kCoding, kGeneral };
enum class Style { kPredictable, kCreative };

struct Model {
  QString name;
  QString repo;    // Hugging Face repo, passed to llama-server -hf
  double size_gb;  // file size of the quant llama-server downloads
  QString good_at;
};

struct Recommendation {
  std::optional<Model> model; // empty when no model fits in memory
  double temperature{0.0};
  QString explanation;
};

// Returns table[row][col]. Throws std::out_of_range if either index is outside
// the table. Used for both preset tables (doubles and Models).
template <typename T>
const T &Lookup(const std::vector<std::vector<T>> &table, std::size_t row,
                std::size_t col) {
  if (row >= table.size() || col >= table[row].size()) {
    throw std::out_of_range("preset table index out of range");
  }
  return table[row][col];
}

double Temperature(Use use, Style style);
Recommendation Recommend(Use use, Style style, std::uint64_t ram_bytes);
QString Command(const Model &model); // the llama-server command to run it

// For saving answers in the settings table. FromString returns nullopt for
// a value that isn't a known answer.
QString ToString(Use use);
QString ToString(Style style);
std::optional<Use> UseFromString(const QString &use);
std::optional<Style> StyleFromString(const QString &style);

} // namespace presets
