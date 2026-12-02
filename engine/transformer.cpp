#include "transformer.h"
#include "config.h"
#include "model-load-error.h"
#include <cstdlib>
#include <format>
#include <fstream>
#include <istream>
#include <limits>

// Anonymous namespace: everything in here is private to this .cpp file.
namespace {
// The model file's header exactly as stored on disk: 7 int32s, 28 bytes.
// Kept separate from Config because Config has an extra bool, which (with
// padding) makes it 32 bytes and would no longer match the file.
struct RawConfig {
  std::int32_t dim;        // Embedding size (length of each token's vector)
  std::int32_t hidden_dim; // Size of feed-forward layer inside each block
  std::int32_t n_transformer_layers; // Number of transformer layers
  std::int32_t n_attention_heads;    // Number of attention heads for queries
  std::int32_t n_kv_heads;           // Number of heads for key/values
  std::int32_t vocab_size; // Number of tokens. Negative = has own classifier
  std::int32_t seq_len;    // Context window size
};
static_assert(sizeof(RawConfig) == 7 * sizeof(std::int32_t),
              "Raw Config must match the 28-byte file header");

// Reads and validates the header, and returns it as a Config.
// Every check runs before any weight memory is allocated, so a corrupt or
// wrong file is rejected cheaply instead of triggering a huge allocation.
// Leaves `stream` positioned just after the header.
Config ReadConfig(std::istream &stream) {
  RawConfig raw{};
  stream.read(reinterpret_cast<char *>(&raw), sizeof(raw));
  if (!stream) {
    throw ModelLoadError("file is too short to contain the header");
  }

  if (raw.dim <= 0 || raw.hidden_dim <= 0 || raw.n_transformer_layers <= 0 ||
      raw.n_attention_heads <= 0 || raw.n_kv_heads <= 0 || raw.seq_len <= 0) {
    throw ModelLoadError(
        std::format("all header values except for vocab_size must be greater "
                    "than 0: dim: {}, hidden_dim: {}, n_transformer_layers: "
                    "{}, n_attention_heads: {}, n_kv_heads: {}, seq_len: {}",
                    raw.dim, raw.hidden_dim, raw.n_transformer_layers,
                    raw.n_attention_heads, raw.n_kv_heads, raw.seq_len));
  }

  // vocab_size may be negative (that's the classifier flag), but not 0, and
  // not INT32_MIN, because std::abs(INT32_MIN) is undefined behavior.
  if (raw.vocab_size == 0 ||
      raw.vocab_size == std::numeric_limits<std::int32_t>::min()) {
    throw ModelLoadError(
        std::format("vocab size is not valid: got {}", raw.vocab_size));
  }

  // Each attention head gets an equal slice of dim (head_size).
  if (raw.dim % raw.n_attention_heads != 0) {
    throw ModelLoadError(std::format(
        "dim / n_attention_heads should be evenly divisible: dim {}, "
        "n_attention_heads {}, remainder {}",
        raw.dim, raw.n_attention_heads, raw.dim % raw.n_attention_heads));
  }

  // Query heads are split into equal groups that share one key/value head.
  if (raw.n_attention_heads % raw.n_kv_heads != 0) {
    throw ModelLoadError(std::format(
        "n_attention_heads / n_kv_heads should be evenly divisible: "
        "n_attention_heads {}, n_kv_heads {}, remainder {}",
        raw.n_attention_heads, raw.n_kv_heads,
        raw.n_attention_heads % raw.n_kv_heads));
  }

  // The sign of vocab_size becomes the has_own_classifier flag.
  const Config config{.dim = raw.dim,
                      .hidden_dim = raw.hidden_dim,
                      .n_transformer_layers = raw.n_transformer_layers,
                      .n_attention_heads = raw.n_attention_heads,
                      .n_kv_heads = raw.n_kv_heads,
                      .vocab_size = std::abs(raw.vocab_size),
                      .seq_len = raw.seq_len,
                      .has_own_classifier = raw.vocab_size < 0};

  // 64-bit copies so the size math below can't overflow int32_t
  const std::int64_t dim{config.dim};
  const std::int64_t hidden_dim{config.hidden_dim};
  const std::int64_t n_layers{config.n_transformer_layers};
  const std::int64_t vocab_size{config.vocab_size};
  const std::int64_t seq_len{config.seq_len};
  const std::int64_t head_size{config.HeadSize()};
  const std::int64_t kv_dim{config.KvDim()};

  // Same order as the Fill calls in TransformerWeights
  const std::int64_t n_floats =
      (vocab_size * dim) +                // token_embedding_table
      (n_layers * dim) +                  // rms_att_weight
      (n_layers * dim * dim) +            // wq
      (n_layers * dim * kv_dim) +         // wk
      (n_layers * dim * kv_dim) +         // wv
      (n_layers * dim * dim) +            // wo
      (n_layers * dim) +                  // rms_ffn_weight
      (n_layers * hidden_dim * dim) +     // w1
      (n_layers * dim * hidden_dim) +     // w2
      (n_layers * hidden_dim * dim) +     // w3
      dim +                               // rms_final_weight
      (((seq_len * head_size) / 2) * 2) + // skipped freq_cis
      (config.has_own_classifier ? vocab_size * dim : 0); // wcls

  // sizeof returns an unsigned size_t, so convert once to keep the math signed.
  const std::int64_t header_bytes{sizeof(RawConfig)};
  const std::int64_t float_bytes{sizeof(float)};
  const std::int64_t expected_byte_size =
      header_bytes + (n_floats * float_bytes);

  // Measure the stream by jumping to the end, then return to just after the
  // header so TransformerWeights can start reading there.
  const std::streampos curr_pos{stream.tellg()};
  stream.seekg(0, std::ios::end);
  const std::streampos stream_size{stream.tellg()};
  stream.seekg(curr_pos);

  if (expected_byte_size != stream_size) {
    throw ModelLoadError(std::format("header implies {} bytes but file has {}",
                                     expected_byte_size,
                                     static_cast<std::streamoff>(stream_size)));
  }

  return config;
}
} // namespace

// ReadConfig runs first and leaves the stream at the weights, which
// TransformerWeights then reads in file order.
Transformer::Transformer(std::istream &stream)
    : config_(ReadConfig(stream)), weights_(config_, stream) {}

// Static factory: opens the file, then hands the stream to the constructor.
Transformer Transformer::FromFile(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    throw ModelLoadError("could not open file");
  }

  return Transformer(file);
}

// Returned by const reference so callers can read it without copying it.
const Config &Transformer::GetConfig() const { return config_; }
