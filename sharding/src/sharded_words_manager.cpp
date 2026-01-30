#include <common/include/config.hpp>
#include <file_wrapping/include/mapped_file.hpp>
#include <numeric>
#include <sharding/include/sharded_words_manager.hpp>

#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory_resource>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_set>

using namespace std::filesystem;

namespace {
double kEstimatedUniqueWordsPercentage{6.25};
Bytes kEstimatedAverageWordSize{10};

inline Bytes GetEstimatedBufferSizeBasedOnShard(Bytes mapped_shard_size) {
  return mapped_shard_size / kEstimatedUniqueWordsPercentage;
};
} // namespace

ShardedWordsManager::ShardedWordsManager() {

  temp_dir_ = "temp_" + std::to_string(getpid());

  remove_all(temp_dir_);

  if (std::error_code error_code; !create_directory(temp_dir_, error_code)) {
    if (error_code) {
      throw std::runtime_error("Error: Could not create directory: " +
                               temp_dir_);
    }
  }

  shards_ = std::make_unique<Shard[]>(NUM_SHARDS);
  try {
    for (std::size_t i = 0; i < NUM_SHARDS; ++i) {
      shards_[i].path_ = temp_dir_ + "/shard_" + std::to_string(i) + ".bin";
      shards_[i].file_.open(shards_[i].path_,
                            std::ios::binary | std::ios::out | std::ios::trunc);

      if (!shards_[i].file_.is_open()) {
        throw std::runtime_error("Failed to open temp shard file: " +
                                 shards_[i].path_);
      }
    }
  } catch (...) {
    remove_all(temp_dir_);
    throw;
  }
}

ShardedWordsManager::~ShardedWordsManager() {
  for (std::size_t i = 0; i < NUM_SHARDS; ++i) {
    if (shards_[i].file_.is_open()) {
      shards_[i].file_.close();
    }
  }

  remove_all(temp_dir_);
}

void ShardedWordsManager::InsertBunch(std::size_t shard_id, const char *data,
                                      Bytes size) {
  if (size == 0) {
    return;
  }

  Shard &shard = shards_[shard_id];

  {
    std::lock_guard<std::mutex> lock(shard.mutex_);
    shard.file_.write(data, size);

    if (shard.file_.fail()) {
      has_out_of_disk_space_error_.store(true);
      throw std::system_error(errno, std::generic_category(),
                              "Failed to write to the shard: " + shard.path_);
    }
  }
}

std::size_t ShardedWordsManager::GetNumberOfUniqueWords(ThreadPool &pool) {
  std::vector<std::size_t> shard_results(NUM_SHARDS, 0);

  for (int i = 0; i < static_cast<int>(NUM_SHARDS); i++) {
    pool.Push(
        [this, i, &shard_results]() { ProcessSingleShard(i, shard_results); });
  }

  pool.WaitForAllTasksFinish();

  return std::accumulate(shard_results.begin(), shard_results.end(),
                         std::size_t{0});
}

void ShardedWordsManager::ProcessSingleShard(
    int i, std::vector<std::size_t> &results) {
  auto &shard = shards_[i];

  {
    std::lock_guard<std::mutex> lock(shard.mutex_);
    if (shard.file_.is_open()) {
      shard.file_.close();
    }
  }

  auto mapped_file = MappedFile::Create(shard.path_.c_str());
  if (!mapped_file) {
    return;
  }

  const auto file_size = mapped_file->GetFileSize();
  if (file_size == 0) {
    return;
  }

  results[i] = CountUniqueInShard(mapped_file->GetData(), file_size);
}

inline std::size_t
ShardedWordsManager::CountUniqueInShard(const char *shard_data,
                                        Bytes mapped_shard_size) {
  Bytes initial_buffer = std::max<Bytes>(
      KB_64, GetEstimatedBufferSizeBasedOnShard(mapped_shard_size));

  std::pmr::monotonic_buffer_resource memory_arena(initial_buffer);
  std::pmr::unordered_set<std::string_view> unique_words(&memory_arena);

  unique_words.reserve(mapped_shard_size / kEstimatedAverageWordSize);

  const char *end = shard_data + mapped_shard_size;
  while (shard_data + sizeof(std::uint32_t) <= end) {
    std::uint32_t len;
    std::memcpy(&len, shard_data, sizeof(std::uint32_t));
    shard_data += sizeof(std::uint32_t);

    if (shard_data + len > end) {
      break;
    }

    unique_words.emplace(shard_data, len);
    shard_data += len;
  }

  return unique_words.size();
}

bool ShardedWordsManager::HasOutOfDiskSpaceError() const {
  return has_out_of_disk_space_error_.load(std::memory_order_relaxed);
}

void ShardedWordsManager::SaveException(const std::exception_ptr &exception) {
  has_out_of_disk_space_error_.store(true, std::memory_order_relaxed);

  {
    std::lock_guard<std::mutex> lock(err_mutex_);
    if (!exception_) {
      exception_ = exception;
    }
  }
}

void ShardedWordsManager::RethrowIfException() {
  if (has_out_of_disk_space_error_.load()) {
    std::lock_guard<std::mutex> lock(err_mutex_);
    if (exception_) {
      std::rethrow_exception(exception_);
    }
  }
}