#pragma once
#include <cstdint>
#include <stdexcept>

// Thrown when the computer's hardware details can't be read.
class HardwareError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

namespace hardware {
// The computer's total memory (RAM) in bytes. Throws HardwareError if it
// can't be read.
std::uint64_t TotalRamBytes();
} // namespace hardware
