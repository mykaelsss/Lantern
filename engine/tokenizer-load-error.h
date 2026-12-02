#pragma once
#include <stdexcept>

// Thrown when a tokenizer file can't be opened or doesn't match the expected
// format. A separate type lets callers report tokenizer and model failures
// differently.
class TokenizerLoadError : public std::runtime_error {
public:
  // Reuse std::runtime_error's constructors (they take the message).
  using std::runtime_error::runtime_error;
};
