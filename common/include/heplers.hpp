#include <file_wrapping/include/file_handler.hpp>

#include <iostream>

#pragma once

/**
 * @brief Checks file accessibility and content status.
 *
 * Uses a non-throwing approach to check if the file exists and is readable.
 * @param file_path Path to the target file.
 * @return true ONLY if the file exists, is accessible, AND has a size of 0
 * bytes, false if the file is missing, inaccessible, or contains data.
 */
inline bool IsFileValidAndEmpty(const char *file_path) {
  auto file = FileHandler::CreateReadOnly(file_path);

  return !file ? false : (file->GetFileSize() == 0);
}

/**
 * @brief Formats and writes the final aggregation result to stdout.
 * @param number_of_unique_words The calculated count to display.
 */
inline void PrintResult(int number_of_unique_words) {
  std::cout << "Unique words: " << number_of_unique_words << "\n";
}