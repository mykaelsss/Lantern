#include "hardware.h"
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <sys/sysctl.h>

std::uint64_t hardware::TotalRamBytes() {
  std::uint64_t bytes{0};
  std::size_t size{sizeof(bytes)};
  // hw.memsize is macOS's name for the physical memory size. sysctlbyname
  // writes it into `bytes` and returns nonzero (setting errno) on failure.
  if (sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) != 0) {
    throw HardwareError(std::format("could not read this computer's memory: {}",
                                    std::strerror(errno)));
  }
  return bytes;
}
