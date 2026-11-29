#pragma once
#include "config.h"
#include "model-load-error.h"
#include "tensor.h"
#include <cstdlib>
#include <format>
#include <istream>

struct TransformerWeights {
  // token embedding table
  Tensor<float> token_embedding_table; // (vocab_size, dim)
  // weights for rmsnorms
  Tensor<float> rms_att_weight; // (layer, dim) rmsnorm weights
  Tensor<float> rms_ffn_weight; // (layer, dim)
  // weights for matmuls. note dim = n_heads * head_size
  Tensor<float> wq; // (layer, dim, n_heads * head_size) query projection
  Tensor<float> wk; // (layer, dim, n_kv_heads * head_size) key projection
  Tensor<float> wv; // (layer, dim, n_kv_heads * head_size) value projection
  Tensor<float> wo; // (layer, n_heads * head_size, dim) attention output
  // weights for ffn
  Tensor<float> w1; // (layer, hidden_dim, dim)
  Tensor<float> w2; // (layer, dim, hidden_dim)
  Tensor<float> w3; // (layer, hidden_dim, dim)
  // final rmsnorm
  Tensor<float> rms_final_weight; // (dim)
  // (optional) classifier weights for the logits, on the last layer.
  Tensor<float> wcls; // (vocab_size, dim)

  TransformerWeights(const Config &c, std::istream &s)
      : token_embedding_table(std::abs(c.vocab_size), c.dim),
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
        wcls(c.vocab_size < 0 ? std::abs(c.vocab_size) : 0,
             c.vocab_size < 0 ? c.dim : 0) {
    std::streampos curr_pos = s.tellg();
    s.seekg(0, std::ios::end);
    std::streampos stream_size = s.tellg();
    s.seekg(curr_pos);
    token_embedding_table.Fill(s);
    rms_att_weight.Fill(s);
    wq.Fill(s);
    wk.Fill(s);
    wv.Fill(s);
    wo.Fill(s);
    rms_ffn_weight.Fill(s);
    w1.Fill(s);
    w2.Fill(s);
    w3.Fill(s);
    rms_final_weight.Fill(s);
    s.seekg(((c.seq_len * c.HeadSize()) / 2) * sizeof(float), std::ios::cur);
    s.seekg(((c.seq_len * c.HeadSize()) / 2) * sizeof(float), std::ios::cur);
    wcls.Fill(s);
    std::streampos end_pos = s.tellg();
    if (end_pos != stream_size) {
      throw ModelLoadError(std::format(
          "file size does not match the header (expected {} bytes, got {})",
          static_cast<std::streamoff>(end_pos),
          static_cast<std::streamoff>(stream_size)));
    }
  }
};
