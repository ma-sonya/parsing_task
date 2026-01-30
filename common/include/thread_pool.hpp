#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#pragma once

/**
 * @brief Fixed-size thread pool for concurrent task execution.
 */
class ThreadPool {
public:
  /**
   * @brief Launches worker threads based on hardware concurrency or default
   * config.
   */
  ThreadPool();
  /**
   * @brief Signals stop request and joins all worker threads.
   * Ensures graceful shutdown by waiting for workers to exit their loops.
   */
  ~ThreadPool();

  /**
   * @brief Submits a task to the execution queue. Signals a worker thread to
   * wake up.
   * @param task Callable object to execute.
   */
  void Push(std::function<void()> task);

  /**
   * @brief Synchronization barrier.
   *
   * Blocks the calling thread until:
   * 1. The task queue is completely empty.
   * 2. All currently executing tasks are finished.
   *
   * This is critical for ensuring the mapping is complete before starting
   * reducing.
   */
  void WaitForAllTasksFinish();

private:
  void ThreadsLoop();

  void ExecuteTask(std::function<void()> &&task);

  std::size_t active_tasks_{0};
  bool is_stop_requested_{false};

  std::mutex queue_mutex_;
  std::condition_variable cv_task_available_;     // Wakes up workers
  std::condition_variable cv_all_tasks_finished_; // Wakes up the main thread

  std::queue<std::function<void()>> tasks_queue_;
  std::vector<std::thread> threads_;
};