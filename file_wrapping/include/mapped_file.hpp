#include <common/include/config.hpp>
#include <file_wrapping/include/mmap_handler.hpp>

#include <optional>

#pragma once

/**
 * @brief High-level facade for a memory-mapped file (Read-Only).
 * Encapsulates the creation and ownership of the underlying memory mapping.
 */
class MappedFile {
public:
  /**
   * @brief Opens the file at @p path and maps it entirely into memory.
   *
   * @param path Path to the source file.
   * @return std::optional<MappedFile> Valid instance on success, std::nullopt
   * on error.
   */
  static std::optional<MappedFile> Create(const char *path);

  /**
   * @brief Provides read-only access to the mapped memory region.
   * @return Pointer to the beginning of the file in memory.
   */
  const char *GetData() const;

  /**
   * @brief Returns the size of the mapped region.
   * @return Size in bytes.
   */
  Bytes GetFileSize() const;

private:
  explicit MappedFile(MmapHandler &&handler);
  MmapHandler handler_;
};