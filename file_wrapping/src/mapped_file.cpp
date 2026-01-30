#include <file_wrapping/include/file_handler.hpp>
#include <file_wrapping/include/mapped_file.hpp>

#include <optional>

MappedFile::MappedFile(MmapHandler &&handler) : handler_(std::move(handler)) {}

std::optional<MappedFile> MappedFile::Create(const char *filepath) {
  auto file_handler = FileHandler::CreateReadOnly(filepath);
  if (!file_handler) {
    return std::nullopt;
  }

  auto file_size = file_handler->GetFileSize();

  if (!file_size || *file_size == 0) {
    return std::nullopt;
  }

  auto mmap_handler = MmapHandler::CreateSequential(
      file_handler->GetFileDescriptor(), *file_size);
  if (!mmap_handler) {
    return std::nullopt;
  }

  return MappedFile(std::move(*mmap_handler));
}

const char *MappedFile::GetData() const { return handler_.GetAddress(); }

Bytes MappedFile::GetFileSize() const { return handler_.GetSize(); }