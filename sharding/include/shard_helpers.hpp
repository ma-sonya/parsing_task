#include <common/include/thread_pool.hpp>
#include <sharding/include/sharded_words_manager.hpp>

#pragma once

/**
 * @brief Splits the memory-mapped file into chunks and submits tasks to the
 * thread pool. Adjusts chunk boundaries to ensure no word is split across
 * tasks.
 * @note Blocks until all chunks are processed.
 *
 * @param mapped_ptr Pointer to the start of the memory-mapped file (Read-Only).
 * @param window_size Total size of the mapped region in bytes.
 * @param pool Thread pool for parallel execution.
 * @param word_set Shared data manager.
 */
void ProcessWindow(const char *mapped_ptr, Bytes window_size, ThreadPool &pool,
                   ShardedWordsManager &word_set);

/**
 * @brief Parses a memory chunk and distributes words to shards.
 *
 * Uses Thread Local Storage to batch writes before flushing to the shared
 * manager. Handles exceptions internally to prevent thread termination.
 *
 * @param chunk View of the memory region to process.
 * @note Must contain complete words only.
 * @param word_set Shared data manager.
 */
void ProcessChunk(std::string_view chunk, ShardedWordsManager &word_set);