#include <common/include/thread_pool.hpp>

#include <exception>
#include <iostream>
#include <mutex>

ThreadPool::ThreadPool() {
  std::uint8_t number_of_threads = std::thread::hardware_concurrency();
  if (number_of_threads < 4) {
    number_of_threads = 4;
  }

  threads_.reserve(number_of_threads);
  for (std::uint8_t i = 0; i < number_of_threads; ++i) {
    threads_.emplace_back(std::thread(&ThreadPool::ThreadsLoop, this));
  }
}

ThreadPool::~ThreadPool() {
  {
    std::unique_lock<std::mutex> lock(queue_mutex_);
    is_stop_requested_ = true;
  }

  cv_task_available_.notify_all();
  for (auto &thread : threads_) {
    if (thread.joinable()) {
      thread.join();
    }
  }
}

void ThreadPool::ThreadsLoop() {
  while (true) {
    std::function<void()> task;
    {
      std::unique_lock<std::mutex> lock(queue_mutex_);
      cv_task_available_.wait(
          lock, [this] { return is_stop_requested_ || !tasks_queue_.empty(); });

      if (is_stop_requested_ && tasks_queue_.empty())
        return;

      task = std::move(tasks_queue_.front());
      tasks_queue_.pop();
    }

    ExecuteTask(std::move(task));

    {
      std::lock_guard<std::mutex> lock(queue_mutex_);
      active_tasks_--;
      if (active_tasks_ == 0 && tasks_queue_.empty()) {
        cv_all_tasks_finished_.notify_all();
      }
    }
  }
}

void ThreadPool::ExecuteTask(std::function<void()> &&task) {
  try {
    task();
  } catch (const std::exception &e) {
    std::cerr << __func__
              << "Exception is thrown during the task execution:" << e.what();
  }
}

void ThreadPool::Push(std::function<void()> task) {
  {
    std::unique_lock<std::mutex> lock(queue_mutex_);
    tasks_queue_.push(std::move(task));
    active_tasks_++;
  }

  cv_task_available_.notify_one();
}

void ThreadPool::WaitForAllTasksFinish() {
  std::unique_lock<std::mutex> lock(queue_mutex_);
  cv_all_tasks_finished_.wait(
      lock, [this] { return active_tasks_ == 0 && tasks_queue_.empty(); });
}