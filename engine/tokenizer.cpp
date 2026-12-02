#include "tokenizer.h"
#include "tokenizer-load-error.h"
#include <charconv>
#include <cmath>
#include <cstddef>
#include <format>
#include <fstream>
#include <istream>
#include <stdexcept>
#include <string>
#include <utility>

// Static factory: opens the file, then hands the stream to the constructor.
Tokenizer Tokenizer::FromFile(const std::string &path,
                              const std::int32_t vocab_size) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    throw TokenizerLoadError("could not open file");
  }

  return Tokenizer(file, vocab_size);
}

// tokenizer.bin layout:
//   int32 max_token_length
//   then vocab_size times: float score, int32 len, len bytes of text
// The text has no '\0' terminator, so `len` is the only way to know where each
// token ends and the next one begins.
Tokenizer::Tokenizer(std::istream &stream, const std::int32_t vocab_size) {
  // Checked before resizing: a negative size would convert to a huge size_t.
  if (vocab_size <= 0) {
    throw TokenizerLoadError(std::format("invalid vocab size {}", vocab_size));
  }
  vocab_.resize(vocab_size);
  vocab_scores_.resize(vocab_size, 0.0f);

  // Measure the stream by jumping to the end, then return to where we were.
  const std::streampos curr_pos{stream.tellg()};
  stream.seekg(0, std::ios::end);
  const std::streampos stream_size{stream.tellg()};
  stream.seekg(curr_pos);

  // read() takes raw bytes, so view the int as a char buffer.
  stream.read(reinterpret_cast<char *>(&max_tkn_len_), sizeof(max_tkn_len_));
  if (!stream) {
    throw TokenizerLoadError(
        "unexpected end of stream while reading max token length");
  }
  if (max_tkn_len_ <= 0) {
    throw TokenizerLoadError(std::format(
        "max token length expected to be greater than 0: max token length: {}",
        max_tkn_len_));
  }

  // Loop by count, not eof(): eof is only set after a read has already failed.
  for (int i{0}; i < vocab_size; ++i) {
    float score{};
    ReadScore(stream, score, i);
    std::int32_t len{};
    ReadLen(stream, len, i);
    // Size the string first, then read directly into its character buffer.
    std::string tkn;
    tkn.resize(len);
    stream.read(tkn.data(), tkn.size());
    if (!stream) {
      throw TokenizerLoadError(std::format(
          "unexpected end of stream while reading token at position {}", i));
    }
    vocab_[i] = std::move(tkn);
    vocab_scores_[i] = score;
  }

  // Every byte must belong to a token. Leftovers mean the file and the model's
  // vocab_size disagree.
  const std::streampos end_pos{stream.tellg()};

  if (end_pos != stream_size) {
    throw TokenizerLoadError(
        std::format("file size does not match total vocab bytes (expected {} "
                    "bytes, got {})",
                    static_cast<std::streamoff>(end_pos),
                    static_cast<std::streamoff>(stream_size)));
  }
}

// Reads a 4-byte float score and rejects NaN and infinity.
void Tokenizer::ReadScore(std::istream &stream, float &score, int idx) {
  stream.read(reinterpret_cast<char *>(&score), sizeof(score));
  if (!stream) {
    throw TokenizerLoadError(std::format(
        "unexpected end of stream while reading score at position {}", idx));
  }
  if (!std::isfinite(score)) {
    throw TokenizerLoadError(std::format(
        "score must be a valid number: score: {}, position {}", score, idx));
  }
}

// Reads a 4-byte token length and checks it against the header's maximum.
void Tokenizer::ReadLen(std::istream &stream, std::int32_t &len,
                        int idx) const {
  stream.read(reinterpret_cast<char *>(&len), sizeof(len));
  if (!stream) {
    throw TokenizerLoadError(std::format(
        "unexpected end of stream while reading len at position {}", idx));
  }
  if (len < 0) {
    throw TokenizerLoadError(std::format(
        "len must not be negative: len: {}, position: {}", len, idx));
  }
  if (len > max_tkn_len_) {
    throw TokenizerLoadError(std::format("len cannot be greater than max token "
                                         "length, len: {}, position: {} max "
                                         "token length: {}",
                                         len, idx, max_tkn_len_));
  }
}

// Looks up the token's text, then applies the two llama2.c decoding rules:
// byte tokens and the leading space after BOS.
std::string Tokenizer::Decode(const int prev_tkn, const int tkn) const {
  if (tkn < 0 || static_cast<std::size_t>(tkn) >= vocab_.size()) {
    throw std::out_of_range(std::format(
        "token id {} out of range for vocabulary of {}", tkn, vocab_.size()));
  }
  if (prev_tkn < 0 || static_cast<std::size_t>(prev_tkn) >= vocab_.size()) {
    throw std::out_of_range(
        std::format("previous token id {} out of range for vocabulary of {}",
                    prev_tkn, vocab_.size()));
  }
  const std::string &entry = vocab_[tkn];
  // Byte tokens are written as "<0xNN>". Parse the two hex digits (positions
  // 3 and 4) and return that single byte instead of the literal text.
  if (entry.size() == 6 && entry.starts_with("<0x") && entry.ends_with(">")) {
    unsigned char res{};
    auto [ptr, ec] =
        std::from_chars(entry.data() + 3, entry.data() + 5, res, 16);

    // Only accept it if both characters were valid hex digits.
    if (ec == std::errc{} && ptr == entry.data() + 5) {

      return std::string{static_cast<char>(res)};
    }
  }
  // Words are stored with a leading space (" Once"). The first word after BOS
  // starts the text, so it shouldn't have one.
  return (prev_tkn == kBosId && entry.starts_with(' ')) ? entry.substr(1)
                                                        : entry;
}
