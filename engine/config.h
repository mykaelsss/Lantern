#pragma once
#include <cstdint>

// The model's hyperparameters, after validation.
// Built by ReadConfig from the file header. Unlike the raw header, vocab_size
// here is always positive, and its sign is stored in has_own_classifier.
struct Config {
  std::int32_t dim;        // Embedding size (length of each token's vector)
  std::int32_t hidden_dim; // Size of feed-forward layer inside each block
  std::int32_t n_transformer_layers; // Number of transformer layers
  std::int32_t n_attention_heads;    // Number of attention heads for queries
  std::int32_t n_kv_heads;           // Number of heads for key/values
  std::int32_t vocab_size;           // Number of tokens (always positive)
  std::int32_t seq_len;              // Context window size
  // True if the file stores a separate classifier (wcls). False means the
  // token_embedding_table is reused as the classifier (weight tying).
  bool has_own_classifier;

  // Length of the slice of each vector that one attention head works on.
  std::int32_t HeadSize() const { return dim / n_attention_heads; }

  // Total size of the key (or value) vector: one slice per key/value head.
  // Equals dim when n_kv_heads == n_attention_heads.
  std::int32_t KvDim() const { return n_kv_heads * HeadSize(); }
};
