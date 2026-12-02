#pragma once
#include "config.h"
#include "model-load-error.h"
#include "tensor.h"
#include <format>
#include <istream>

// All trained weights of a llama2.c model.
//
// Tensor is 2D, so per-layer weights use one row per layer, and each row holds
// that layer's matrix flattened in row-major order. Matrix shapes are written
// as (out, in), the layout ops::MatMul expects: it multiplies an (out, in)
// matrix by an `in`-long vector to produce an `out`-long vector.
struct TransformerWeights {
  // One learned vector per token: row `id` is the embedding of token `id`.
  Tensor<float> token_embedding_table; // (vocab_size, dim)

  // RMSNorm scale factors, applied before attention and before the FFN.
  Tensor<float> rms_att_weight; // (n_layers, dim)
  Tensor<float> rms_ffn_weight; // (n_layers, dim)

  // Attention projections. Each row is one layer's matrix.
  Tensor<float> wq; // (n_layers, dim * dim): (dim, dim) queries
  Tensor<float> wk; // (n_layers, kv_dim * dim): (kv_dim, dim) keys
  Tensor<float> wv; // (n_layers, kv_dim * dim): (kv_dim, dim) values
  Tensor<float> wo; // (n_layers, dim * dim): (dim, dim) attention output

  // Feed-forward network (SwiGLU): w2(SiLU(w1 x) * w3 x).
  Tensor<float> w1; // (n_layers, hidden_dim * dim): (hidden_dim, dim)
  Tensor<float> w2; // (n_layers, dim * hidden_dim): (dim, hidden_dim)
  Tensor<float> w3; // (n_layers, hidden_dim * dim): (hidden_dim, dim)

  // RMSNorm scale applied once after the last layer.
  Tensor<float> rms_final_weight; // (1, dim)

  // Classifier: turns the final vector into one score (logit) per token.
  // Only stored when has_own_classifier is true. Otherwise it stays empty
  // (0, 0) and token_embedding_table is used as the classifier instead.
  Tensor<float> wcls; // (vocab_size, dim) or (0, 0)

  // Allocates every tensor from the Config's shapes, then reads them from
  // `stream`, which must be positioned just after the 28-byte header.
  // Throws ModelLoadError on a short read, or if the bytes read don't end
  // exactly at the end of the file.
  TransformerWeights(const Config &c, std::istream &stream)
      : token_embedding_table(c.vocab_size, c.dim),
        rms_att_weight(c.n_transformer_layers, c.dim),
        rms_ffn_weight(c.n_transformer_layers, c.dim),
        wq(c.n_transformer_layers, c.dim * c.dim),
        wk(c.n_transformer_layers, c.dim * c.KvDim()),
        wv(c.n_transformer_layers, c.dim * c.KvDim()),
        wo(c.n_transformer_layers, c.dim * c.dim),
        w1(c.n_transformer_layers, c.hidden_dim * c.dim),
        w2(c.n_transformer_layers, c.dim * c.hidden_dim),
        w3(c.n_transformer_layers, c.hidden_dim * c.dim),
        rms_final_weight(1, c.dim),
        wcls(c.has_own_classifier ? c.vocab_size : 0,
             c.has_own_classifier ? c.dim : 0) {
    // Measure the stream by jumping to the end, then return to the weights.
    const std::streampos curr_pos{stream.tellg()};
    stream.seekg(0, std::ios::end);
    const std::streampos stream_size{stream.tellg()};
    stream.seekg(curr_pos);

    // These must be read in the file's order, which differs from the
    // declaration order above (rms_ffn_weight comes after wo in the file).
    token_embedding_table.Fill(stream);
    rms_att_weight.Fill(stream);
    wq.Fill(stream);
    wk.Fill(stream);
    wv.Fill(stream);
    wo.Fill(stream);
    rms_ffn_weight.Fill(stream);
    w1.Fill(stream);
    w2.Fill(stream);
    w3.Fill(stream);
    rms_final_weight.Fill(stream);
    // Skip freq_cis_real and freq_cis_imag: precomputed RoPE tables of
    // seq_len * head_size / 2 floats each. Legacy files still contain them,
    // but RoPE is computed directly during the forward pass instead.
    stream.seekg(((c.seq_len * c.HeadSize()) / 2) * sizeof(float),
                 std::ios::cur);
    stream.seekg(((c.seq_len * c.HeadSize()) / 2) * sizeof(float),
                 std::ios::cur);
    // Reads nothing when the classifier is shared (wcls is empty).
    wcls.Fill(stream);

    // ReadConfig already checked the file size, so a mismatch here means the
    // reads above and ReadConfig's size formula have drifted apart.
    const std::streampos end_pos{stream.tellg()};

    if (end_pos != stream_size) {
      throw ModelLoadError(
          std::format("loader read {} bytes but the file has {} - ReadConfig's "
                      "size formula "
                      "and TransformerWeights disagree",
                      static_cast<std::streamoff>(end_pos),
                      static_cast<std::streamoff>(stream_size)));
    }
  }
};
