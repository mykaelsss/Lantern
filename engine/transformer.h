#pragma once
#include "config.h"
#include "transformer-weights.h"
#include <istream>
#include <string>

// A llama2.c model: its hyperparameters (Config) and its trained weights.
class Transformer {
public:
  // Reads the 28-byte header, validates it, then loads every weight tensor.
  // `stream` must be positioned at the start of the model file.
  // explicit stops the compiler from silently building a Transformer from a
  // stream when some other type was expected.
  // Throws ModelLoadError if the file is malformed.
  explicit Transformer(std::istream &stream);

  // Opens the model file at `path` in binary mode and loads it.
  // Throws ModelLoadError if the file can't be opened or is malformed.
  static Transformer FromFile(const std::string &path);

  // Returns the model's hyperparameters (dim, layers, vocab_size, ...).
  const Config &GetConfig() const;

private:
  // Members are initialized in declaration order, and weights_ is built from
  // config_, so config_ must stay declared first.
  Config config_;
  TransformerWeights weights_;
};
