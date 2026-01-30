#include <common/include/config.hpp>

#include <optional>

#pragma once

/**
 * @brief RAII wrapper for POSIX file descriptors.
 * Ensures strict ownership and automatic closure of the file descriptor (via
 * close()) on destruction.
 */
class FileHandler {
public:
  FileHandler(FileHandler &&other) noexcept;

  // Closes the managed file descriptor if valid.
  ~FileHandler();

  /**
   * @brief Factory method to open a file in Read-Only mode (O_RDONLY).
   *
   * @param path Path to the file.
   * @return std::optional containing FileHandler on success, or std::nullopt on
   * failure (e.g., file not found).
   */
  static std::optional<FileHandler> CreateReadOnly(const char *path);

  /**
   * @brief Returns the raw POSIX file descriptor.
   * @return Integer file descriptor.
   */
  int GetFileDescriptor() const;

  /**
   * @brief Returns the filename associated with this handler.
   * @return string_view of the filename.
   */
  std::string_view GetFileName() const;

  /**
   * @brief Returns the cached file size.
   * @return Size in bytes, or std::nullopt if stat() failed during
   * initialization.
   */
  std::optional<Bytes> GetFileSize() const;

private:
  FileHandler(int file_descriptor, std::string_view filename);

  int file_descriptor_;
  std::string_view filename_;
  std::optional<Bytes> file_size_;
};