#include "presets.h"
#include <QString>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace {
// A model's file can use at most this share of total RAM. The model also
// needs room for the conversation (context), and other apps need the rest.
constexpr double kMaxModelShare{0.30};
// RAM is shown the way macOS shows it (16 GB = 16 x 1024^3 bytes). Model sizes
// are Hugging Face's (1 GB = 1000^3 bytes), so comparing the two numbers
// directly is slightly stricter than comparing bytes.
constexpr double kBytesPerGb{1024.0 * 1024.0 * 1024.0};

const QString kGemmaGoodAt{
    "Gemma 3 is a general model: good for homework help, writing and everyday "
    "questions."};
const QString kCoderGoodAt{
    "Qwen2.5-Coder is trained on code: good for writing, explaining and fixing "
    "programs."};

const presets::Model kGemma1B{"Gemma 3 1B", "ggml-org/gemma-3-1b-it-GGUF", 0.81,
                     kGemmaGoodAt};
const presets::Model kGemma4B{"Gemma 3 4B", "ggml-org/gemma-3-4b-it-GGUF", 2.49,
                     kGemmaGoodAt};
const presets::Model kGemma12B{"Gemma 3 12B", "ggml-org/gemma-3-12b-it-GGUF",
                               7.30, kGemmaGoodAt};
const presets::Model kCoder1_5B{"Qwen2.5-Coder 1.5B",
                                "ggml-org/Qwen2.5-Coder-1.5B-Q8_0-GGUF", 1.65,
                                kCoderGoodAt};
const presets::Model kCoder3B{"Qwen2.5-Coder 3B",
                              "ggml-org/Qwen2.5-Coder-3B-Q8_0-GGUF", 3.29,
                              kCoderGoodAt};
const presets::Model kCoder7B{"Qwen2.5-Coder 7B",
                              "ggml-org/Qwen2.5-Coder-7B-Q8_0-GGUF", 8.10,
                              kCoderGoodAt};

// Rows: Use. Columns: Style (predictable, creative).
const std::vector<std::vector<double>> kTemperatures{
    {0.3, 0.7}, // homework help
    {0.7, 1.0}, // writing
    {0.2, 0.5}, // coding
    {0.5, 0.8}, // general questions
};

// Rows: Use. Columns: RAM tier (under 16 GB, 16 to 31 GB, 32 GB or more).
const std::vector<std::vector<presets::Model>> kModels{
    {kGemma1B, kGemma4B, kGemma12B},    // homework help
    {kGemma1B, kGemma4B, kGemma12B},    // writing
    {kCoder1_5B, kCoder3B, kCoder7B},   // coding
    {kGemma1B, kGemma4B, kGemma12B},    // general questions
};

// The column in kModels for this much RAM.
std::size_t RamTier(double ram_gb) {
  if (ram_gb < 16) {
    return 0;
  }
  if (ram_gb < 32) {
    return 1;
  }
  return 2;
}

// True if the model's file is at most kMaxModelShare of the RAM.
bool Fits(const presets::Model &model, double ram_gb) {
  return model.size_gb <= kMaxModelShare * ram_gb;
}

// Formats a size in GB with 2 decimals under 10 and 1 decimal otherwise.
QString Gb(double gb) { return QString::number(gb, 'f', gb < 10 ? 2 : 1); }
} // namespace

double presets::Temperature(Use use, Style style) {
  return Lookup(kTemperatures, std::to_underlying(use),
                std::to_underlying(style));
}

presets::Recommendation presets::Recommend(Use use, Style style,
                                           std::uint64_t ram_bytes) {
  double ram_gb{static_cast<double>(ram_bytes) / kBytesPerGb};
  double limit_gb{kMaxModelShare * ram_gb};
  double temperature{Temperature(use, style)};

  QString memory{
      QString("Your computer has %1 GB of memory. A model needs memory while "
              "it runs, and your other apps need the rest, so a model's file "
              "should use at most 30% of it (%2 GB). Bigger models give better "
              "answers but use more memory and reply more slowly.")
          .arg(std::round(ram_gb))
          .arg(limit_gb, 0, 'f', 1)};

  const Model &pick{
      Lookup(kModels, std::to_underlying(use), RamTier(ram_gb))};
  // The tier's model can still be too big near the bottom of a tier, e.g.
  // Qwen2.5-Coder 1.5B on a computer with under 6 GB.
  if (Fits(pick, ram_gb)) {
    return {pick, temperature, memory};
  }
  if (Fits(kGemma1B, ram_gb)) {
    return {kGemma1B, temperature,
            memory + QString(" %1 (%2 GB) is too big for that, so this is the "
                             "smallest general model instead.")
                         .arg(pick.name, Gb(pick.size_gb))};
  }
  return {std::nullopt, temperature,
          memory + " This computer doesn't have enough memory to run a model "
                   "well."};
}

// -hf downloads the model from Hugging Face. --no-mmproj skips the image
// projector some of these repos include, since Lantern only sends text.
QString presets::Command(const Model &model) {
  return QString("llama-server -hf %1 --port 9931 --no-mmproj").arg(model.repo);
}

QString presets::ToString(Use use) {
  switch (use) {
  case Use::kHomework:
    return "homework";
  case Use::kWriting:
    return "writing";
  case Use::kCoding:
    return "coding";
  case Use::kGeneral:
    return "general";
  }
  std::unreachable();
}

QString presets::ToString(Style style) {
  switch (style) {
  case Style::kPredictable:
    return "predictable";
  case Style::kCreative:
    return "creative";
  }
  std::unreachable();
}

std::optional<presets::Use> presets::UseFromString(const QString &use) {
  for (Use u : {Use::kHomework, Use::kWriting, Use::kCoding, Use::kGeneral}) {
    if (use == ToString(u)) {
      return u;
    }
  }
  return std::nullopt;
}

std::optional<presets::Style>
presets::StyleFromString(const QString &style) {
  for (Style s : {Style::kPredictable, Style::kCreative}) {
    if (style == ToString(s)) {
      return s;
    }
  }
  return std::nullopt;
}
