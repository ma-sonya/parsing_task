#include <common/include/config.hpp>
#include <common/include/thread_pool.hpp>

#include <atomic>
#include <fstream>

#pragma once

/**
 * @brief Manages data sharding, temporary storage, and the reduction phase.
 *
 * Implements a Sharding strategy to minimize lock contention during the
 * mapping, specifically:
 * - Distributes words into NUM_SHARDS partitions based on hash.
 * - Manages the lifecycle of temporary files and the directory.
 * - Handles error propagation from worker threads.
 */
class ShardedWordsManager {
public:
  ShardedWordsManager();
  ~ShardedWordsManager();

  /**
   * @brief Thread-safe insertion of a serialized word batch.
   * Acquires a shard-specific lock, allowing high concurrency across different
   * shards.
   *
   * @param shard_id Target shard index [0 ; NUM_SHARDS).
   * @param data Pointer to the serialized buffer.
   * @param size Buffer size in bytes.
   */
  void InsertBunch(std::size_t shard_id, const char *data, Bytes size);

  /**
   * @brief Counts unique words across all shards.
   * Uses Polymorphic Memory Resource for allocation-free parsing within tasks.
   *
   * @param pool Thread pool for parallel execution.
   * @return Total count of unique words.
   */
  std::size_t GetNumberOfUniqueWords(ThreadPool &pool);

  /**
   * @brief Checks for critical disk errors (e.g., ENOSPC) flag set by workers.
   * Used for early termination of the pipeline.
   *
   * @return True in case if critical disk error has occured.
   */
  bool HasOutOfDiskSpaceError() const;

  /**
   * @brief Captures the first exception occurred in worker threads.
   *
   * @param exception Exception to store.
   */
  void SaveException(const std::exception_ptr &exception);

  /**
   * @brief Re-throws captured exception in the main thread.
   */
  void RethrowIfException();

private:
  // Aligned to cache line to prevent False Sharing between mutexes of adjacent
  // shards.
  struct alignas(CACHE_LINE_SIZE) Shard {
    std::mutex mutex_;
    std::ofstream file_;
    std::string path_;

    Shard() = default;
  };

private:
  void ProcessSingleShard(int shard_id, std::vector<std::size_t> &results);

  inline std::size_t CountUniqueInShard(const char *shard_data,
                                        Bytes mapped_shard_size);

  std::unique_ptr<Shard[]> shards_;
  std::string temp_dir_;

  std::atomic<bool> has_out_of_disk_space_error_{false};
  std::exception_ptr exception_ = nullptr;
  std::mutex err_mutex_;
};