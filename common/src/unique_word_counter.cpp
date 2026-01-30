#include <common/include/heplers.hpp>
#include <common/include/unique_word_counter.hpp>
#include <file_wrapping/include/mapped_file.hpp>
#include <sharding/include/shard_helpers.hpp>
#include <sharding/include/sharded_words_manager.hpp>

UniqueWordCounter::UniqueWordCounter()
    : thread_pool_(std::make_unique<ThreadPool>()) {}

std::size_t UniqueWordCounter::CountInFile(const std::string &filepath) {
  auto mapped_file = MappedFile::Create(filepath.c_str());

  if (!mapped_file) {
    if (IsFileValidAndEmpty(filepath.c_str())) {
      return 0;
    }
    throw std::runtime_error("Failed to map file: " + filepath);
  }

  ShardedWordsManager word_set;

  ProcessWindow(mapped_file->GetData(), mapped_file->GetFileSize(),
                *thread_pool_, word_set);

  word_set.RethrowIfException();

  return word_set.GetNumberOfUniqueWords(*thread_pool_);
}