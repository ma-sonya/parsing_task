#include <file_wrapping/include/mmap_handler.hpp>

#include <optional>
#include <sys/mman.h>

MmapHandler::MmapHandler(MmapHandler &&other) noexcept
    : addr_(std::exchange(other.addr_, nullptr)),
      size_(std::exchange(other.size_, 0)) {}

MmapHandler::~MmapHandler() {
  if (addr_ != nullptr && addr_ != MAP_FAILED) {
    if (munmap(const_cast<char *>(addr_), size_)) {
      perror("munmap failed");
    }
  }
}

std::optional<MmapHandler> MmapHandler::CreateSequential(int file_descriptor,
                                                         Bytes file_size) {
  if (file_size == 0) {
    return std::nullopt;
  }

  void *mapped =
      mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, file_descriptor, 0);
  if (mapped == MAP_FAILED) {
    return std::nullopt;
  }

  madvise(mapped, file_size, MADV_SEQUENTIAL);

  return MmapHandler(mapped, file_size);
}

const char *MmapHandler::GetAddress() const { return addr_; }
Bytes MmapHandler::GetSize() const { return size_; }

MmapHandler::MmapHandler(void *addr, Bytes size)
    : addr_(static_cast<const char *>(addr)), size_(size) {}

// здається наче мені не треба size_