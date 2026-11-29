#pragma once
#include <cstdint>

struct Config {
  std::int32_t dim;        // Embedding size (length of each token's vector)
  std::int32_t hidden_dim; // Size of feed-forward layer inside each block
  std::int32_t n_transformer_layers; // Number of transformer layers
  std::int32_t n_attention_heads;    // Number of attention heads for queries
  std::int32_t n_kv_heads;           // Number of heads for key/values
  std::int32_t vocab_size;           // Number of tokens
  std::int32_t seq_len;              // Context window size
  std::int32_t HeadSize() const { return dim / n_attention_heads; }
  std::int32_t KvDim() const { return n_kv_heads * HeadSize(); }
};

static_assert(sizeof(Config) == 7 * sizeof(std::int32_t),
              "Config must match the 28-byte file header");
