#include <sharding/include/shard_helpers.hpp>
#include <sharding/include/thread_local_storage.hpp>

#include <cstring>

namespace {
inline Bytes FindSafeChunkEnd(const char *mapped_ptr, const Bytes &offset,
                              const Bytes &window_size) {
  const Bytes task_chunk_size{MB_16};

  Bytes chunk_end = std::min(offset + task_chunk_size, window_size);

  if (chunk_end < window_size) {
    const Bytes original_end = chunk_end;
    while (chunk_end > offset && !std::isspace(static_cast<unsigned char>(
                                     mapped_ptr[chunk_end - 1]))) {
      chunk_end--;
    }

    // Handling a case if the complete chunk is a part of some huge word
    if (chunk_end == offset) {
      chunk_end = original_end;
    }
  }
  return chunk_end;
}

inline bool ParseNextWord(const char *&ptr, const char *end,
                          std::string_view &out_word) {
  while (ptr < end && std::isspace(static_cast<unsigned char>(*ptr))) {
    ptr++;
  }
  if (ptr == end)
    return false;

  const char *word_start = ptr;
  while (ptr < end && !std::isspace(static_cast<unsigned char>(*ptr))) {
    ptr++;
  }

  out_word = std::string_view(word_start, ptr - word_start);
  return true;
}
} // namespace

void ProcessWindow(const char *mapped_ptr, Bytes window_size, ThreadPool &pool,
                   ShardedWordsManager &word_set) {
  Bytes offset = 0;

  while (offset < window_size) {
    Bytes chunk_end = FindSafeChunkEnd(mapped_ptr, offset, window_size);
    Bytes current_chunk_len = chunk_end - offset;

    std::string_view chunk(mapped_ptr + offset, current_chunk_len);

    pool.Push(
        [_chunk = chunk, &word_set]() { ProcessChunk(_chunk, word_set); });

    offset = chunk_end;
  }

  pool.WaitForAllTasksFinish();
}

void ProcessChunk(std::string_view chunk, ShardedWordsManager &word_set) {
  if (word_set.HasOutOfDiskSpaceError()) {
    return;
  }

  static thread_local ThreadLocalStorage thread_local_storage;
  thread_local_storage.Reset();

  const char *ptr = chunk.cbegin();
  const char *end = chunk.cend();

  std::string_view parsed_word;

  try {
    while (ParseNextWord(ptr, end, parsed_word)) {
      if (parsed_word.empty()) {
        continue;
      }

      std::size_t hash = std::hash<std::string_view>{}(parsed_word);
      std::size_t shard_id = hash % NUM_SHARDS;

      thread_local_storage.AppendWord(shard_id, parsed_word, word_set);
    }

    thread_local_storage.AppendRest(word_set);

  } catch (const std::exception &error) {
    word_set.SaveException(std::current_exception());
    return;
  }
}