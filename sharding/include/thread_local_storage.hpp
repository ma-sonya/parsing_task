#include <sharding/include/sharded_words_manager.hpp>

#include <cstring>

#pragma once

/**
 * @brief Thread-local buffer mechanism for batching write operations.
 * Accumulates words in local memory before flushing them to the shared
 * ShardedWordsManager. Designed to minimize mutex locking frequency.
 */
class ThreadLocalStorage {
public:
  ThreadLocalStorage();

  /**
   * @brief Resets the internal offsets for reuse.
   * Must be called before starting a new task processing cycle in the same
   * thread.
   */
  inline void Reset() { std::fill(offsets_.begin(), offsets_.end(), 0); }

  /**
   * @brief Serializes and appends a word to the specific shard buffer.
   * Automatically flushes the buffer to disk via @p manager if the size exceeds
   * KB_64.
   *
   * @param shard_id Target shard index [0 ; NUM_SHARDS).
   * @param word Word to append.
   * @param manager Reference to the shared manager used for flushing data when
   * buffer is full.
   */
  void AppendWord(std::size_t shard_id, std::string_view word,
                  ShardedWordsManager &manager);

  /**
   * @brief Flushes all remaining data in non-empty buffers to the shared
   * storage.
   * @note Must be called at the end of the chunk processing.
   *
   * @param manager Reference to the shared manager to receive the data.
   */
  void AppendRest(ShardedWordsManager &manager);

private:
  inline void WriteWordToBuffer(std::vector<char> &buffer, Bytes offset,
                                std::string_view word, Bytes word_len) {
    uint32_t len_u32 = static_cast<uint32_t>(word_len);

    std::memcpy(buffer.data() + offset, &len_u32, sizeof(len_u32));
    std::memcpy(buffer.data() + offset + sizeof(len_u32), word.cbegin(),
                word_len);
  }

  void AppendBuffer(std::size_t shard_id, std::vector<char> &buffer,
                    Bytes offset, ShardedWordsManager &manager);

  std::vector<std::vector<char>> buffers_;
  std::vector<Bytes> offsets_;
};