#include <common/include/thread_pool.hpp>

#include <string>

#pragma once

/**
 * @brief High-level service for counting unique words in large files.
 *
 * This class orchestrates the entire pipeline:
 * 1. Validates and maps the input file.
 * 2. Distributes chunks to a thread pool.
 * 3. Aggregates results from shards.
 */
class UniqueWordCounter {
public:
  /**
   * @brief Initializes the counter with a dedicated thread pool.
   */
  explicit UniqueWordCounter();

  /**
   * @brief Executes the counting pipeline for a specific file.
   *
   * @param file Path to the input file.
   * @return Total count of unique words.
   * @throws std::runtime_error If file cannot be opened or fatal processing
   * error occurs.
   */
  std::size_t CountInFile(const std::string &file);

private:
  std::unique_ptr<ThreadPool> thread_pool_;
};