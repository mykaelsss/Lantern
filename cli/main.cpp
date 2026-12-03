#include "config.h"
#include "model-load-error.h"
#include "tokenizer-load-error.h"
#include "tokenizer.h"
#include "transformer.h"
#include <exception>
#include <iostream>
#include <print>
#include <string>

// Command-line entry point: loads a model and its tokenizer.
// Usage: engine_cli <model_path> <tokenizer_path>
// Returns 0 on success and 1 on bad arguments or any load failure.
int main(int argc, char **argv) {
  if (argc < 3) {
    std::cerr << "usage: " << argv[0] << " <model_path> <tokenizer_path>\n";
    return 1;
  }
  std::string model_path = argv[1];
  std::string tokenizer_path = argv[2];
  // Errors are thrown where they're detected and all handled here, so each
  // kind of failure gets one clear message naming the file involved.
  try {
    Transformer transformer{Transformer::FromFile(model_path)};
    const Config &config = transformer.GetConfig();
    // tokenizer.bin doesn't store its vocab size, so it comes from the model.
    Tokenizer tokenizer{Tokenizer::FromFile(tokenizer_path, config.vocab_size)};

    std::println(
        stdout,
        "model loaded from {}, dim: {}, layers: {}, heads: {}, vocab: {}",
        model_path, config.dim, config.n_transformer_layers,
        config.n_attention_heads, config.vocab_size);
  } catch (const ModelLoadError &e) {
    std::cerr << "failed to load model " << model_path << ": " << e.what()
              << "\n";
    return 1;
  } catch (const TokenizerLoadError &e) {
    std::cerr << "failed to load tokenizer " << tokenizer_path << ": "
              << e.what() << "\n";
    return 1;
  } catch (const std::exception &e) {
    // Fallback for anything else, e.g. std::bad_alloc.
    std::cerr << "unexpected error: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
