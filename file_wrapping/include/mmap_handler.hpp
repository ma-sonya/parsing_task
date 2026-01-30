#include <common/include/config.hpp>
#include <optional>

#pragma once

/**
 * @brief Low-level RAII wrapper for POSIX mmap/munmap operations.
 * Manages the lifetime of a memory mapped region.
 */
class MmapHandler {
public:
  MmapHandler(MmapHandler &&other) noexcept;

  /**
   * @brief Unmaps the memory region via munmap().
   */
  ~MmapHandler();

  /**
   * @brief Creates a memory mapping for sequential access (optimization hint).
   *
   * @param file_descriptor Open file descriptor to map.
   * @param file_size Size of the mapping in bytes.
   * @return std::optional<MmapHandler> Instance on success, std::nullopt on
   * mmap failure.
   */
  static std::optional<MmapHandler> CreateSequential(int file_descriptor,
                                                     Bytes file_size);

  /**
   * @brief Gets the start address of the mapping.
   * @return Const pointer to the memory block.
   */
  const char *GetAddress() const;

  /**
   * @brief Gets the total size of the mapping.
   * @return Size in bytes.
   */
  Bytes GetSize() const;

private:
  MmapHandler(void *addr, Bytes size);

  const char *addr_;
  Bytes size_;
};