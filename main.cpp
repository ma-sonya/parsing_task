#include <common/include/heplers.hpp>
#include <common/include/unique_word_counter.hpp>

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "No filename provided.\n";
    return 1;
  }

  try {
    UniqueWordCounter word_counter;

    std::size_t number_of_unique_words = word_counter.CountInFile(argv[1]);
    PrintResult(number_of_unique_words);

  } catch (const std::exception &error) {
    std::cerr << "Process termination: " << error.what();
    return 1;
  }

  return 0;
}