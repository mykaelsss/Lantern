#pragma once
#include <stdexcept>

// Thrown when a model file can't be opened or doesn't match the llama2.c
// format. A separate type lets callers report model and tokenizer failures
// differently.
class ModelLoadError : public std::runtime_error {
public:
  // Reuse std::runtime_error's constructors (they take the message).
  using std::runtime_error::runtime_error;
};
