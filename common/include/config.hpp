#include <cstdint>
#include <sys/sysinfo.h>
#include <unistd.h>

#pragma once

using Bytes = std::size_t;

constexpr Bytes MB_16 = 16ULL * 1024 * 1024;
constexpr Bytes KB_64 = 64ULL * 1024;

constexpr std::size_t NUM_SHARDS = 256;

#ifdef __cpp_lib_hardware_interference_size
constexpr Bytes CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
#else
constexpr Bytes CACHE_LINE_SIZE = 64;
#endif