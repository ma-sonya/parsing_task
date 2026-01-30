#include <common/include/config.hpp>
#include <sharding/include/thread_local_storage.hpp>

ThreadLocalStorage::ThreadLocalStorage() {
  buffers_.resize(NUM_SHARDS);
  offsets_.resize(NUM_SHARDS, 0);
  for (auto &buffer : buffers_) {
    buffer.reserve(KB_64);
  }
}

void ThreadLocalStorage::AppendRest(ShardedWordsManager &manager) {
  for (std::size_t shard_id = 0; shard_id < NUM_SHARDS; shard_id++) {
    if (offsets_[shard_id] > 0) {
      AppendBuffer(shard_id, buffers_[shard_id], offsets_[shard_id], manager);
    }
  }
}

void ThreadLocalStorage::AppendBuffer(std::size_t shard_id,
                                      std::vector<char> &buffer, Bytes offset,
                                      ShardedWordsManager &manager) {
  try {
    manager.InsertBunch(shard_id, buffer.data(), offset);
  } catch (const std::exception &error) {
    manager.SaveException(std::current_exception());
    throw;
  }
}

void ThreadLocalStorage::AppendWord(std::size_t shard_id, std::string_view word,
                                    ShardedWordsManager &manager) {
  Bytes &offset = offsets_[shard_id];
  auto &buffer = buffers_[shard_id];

  Bytes word_len = word.size();
  Bytes needed_space = sizeof(uint32_t) + word_len;

  if (offset + needed_space > KB_64) {
    AppendBuffer(shard_id, buffer, offset, manager);
    offset = 0;
  }

  WriteWordToBuffer(buffer, offset, word, word_len);

  offset += needed_space;
}