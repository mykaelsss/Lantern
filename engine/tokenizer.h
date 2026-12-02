#pragma once
#include <cstddef>
#include <cstdint>
#include <istream>
#include <string>
#include <vector>

// Maps token ids to text for the llama2.c tokenizer.bin format.
// Holds one string and one BPE merge score per token id.
class Tokenizer {
public:
  // Opens the tokenizer file at `path` in binary mode and loads it.
  // `vocab_size` must come from the model's Config, since tokenizer.bin does
  // not store its own vocabulary size.
  // Throws TokenizerLoadError if the file can't be opened or is malformed.
  static Tokenizer FromFile(const std::string &path,
                            const std::int32_t vocab_size);

  // Reads `vocab_size` tokens from `stream`, which must be positioned at the
  // start of the tokenizer data and consumed exactly to its end.
  // Throws TokenizerLoadError on a bad size, a short read, or leftover bytes.
  Tokenizer(std::istream &stream, const std::int32_t vocab_size);

  // Returns the text for token `tkn`, given the token that came before it.
  // Byte tokens like "<0x0A>" become the single raw byte they name, and the
  // leading space is dropped from the first word after BOS.
  // Throws std::out_of_range if either id is outside the vocabulary.
  std::string Decode(const int prev_tkn, const int tkn) const;

private:
  std::vector<std::string> vocab_; // Token text, indexed by token id
  std::vector<float> vocab_scores_; // BPE merge priority, used by encoding
  std::int32_t max_tkn_len_{}; // Longest token in bytes, from the file header

  // Token id of BOS (Beginning Of Sequence) in the llama2.c tokenizer format.
  constexpr static int kBosId{1};

  // Reads one token's score into `score`. `idx` is the token id, used only in
  // error messages. Throws on a short read or a score that is NaN or infinite.
  static void ReadScore(std::istream &stream, float &score, int idx);

  // Reads one token's byte length into `len`. `idx` is the token id, used only
  // in error messages. Throws on a short read or a length outside
  // [0, max_tkn_len_].
  void ReadLen(std::istream &stream, std::int32_t &len, int idx) const;
};
