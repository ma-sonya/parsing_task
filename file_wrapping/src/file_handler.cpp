#include <file_wrapping/include/file_handler.hpp>

#include <fcntl.h>
#include <iostream>
#include <optional>
#include <sys/stat.h>

FileHandler::FileHandler(FileHandler &&other) noexcept
    : file_descriptor_(std::exchange(other.file_descriptor_, -1)),
      filename_(std::exchange(other.filename_, "")) {}

FileHandler::FileHandler(int file_descriptor, std::string_view filename)
    : file_descriptor_(file_descriptor), filename_(filename) {}

FileHandler::~FileHandler() {
  if (file_descriptor_ != -1) {
    if (close(file_descriptor_) == -1) {
      std::cerr << "ERROR: FileHandler close has failed\n";
    }
  }
}

std::optional<FileHandler> FileHandler::CreateReadOnly(const char *filepath) {
  int provided_file_descriptor = open(filepath, O_RDONLY);
  if (provided_file_descriptor == -1) {
    return std::nullopt;
  }

  return FileHandler(provided_file_descriptor, filepath);
}

int FileHandler::GetFileDescriptor() const { return file_descriptor_; }

std::string_view FileHandler::GetFileName() const { return filename_; }

std::optional<Bytes> FileHandler::GetFileSize() const {
  if (file_descriptor_ == -1) {
    std::cerr << __func__ << ": invalid file descriptor:" << file_descriptor_
              << ".\n";
    return std::nullopt;
  }

  struct stat statistic_buffer;
  // Fill statistic buffer
  if (fstat(file_descriptor_, &statistic_buffer) == -1) {
    perror("fstat");
    return std::nullopt;
  }

  // Check that file descriptor is for the file, not for dir, etc
  if (!S_ISREG(statistic_buffer.st_mode)) {
    std::cerr << filename_
              << " is not a regular file (it might be a directory).\n";
    return std::nullopt;
  }

  return static_cast<Bytes>(statistic_buffer.st_size);
}