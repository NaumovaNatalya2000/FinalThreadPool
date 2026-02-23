#include "ThreadPool.h"

void ThreadPool::start() {
   m_work = true;
   for (int i = 0; i < 4; i++) {
      m_threads.push_back(std::thread(&ThreadPool::threadFunc, this));
   }
}
void ThreadPool::stop() {
   m_work = false;
   m_event_holder.notify_all();
   for (auto& t : m_threads) {
      if (t.joinable()) {
         t.join();
      }
   }
}
void ThreadPool::push_task(task_type task) {
   std::lock_guard<std::mutex> l(m_locker);
   m_task_queue.push(std::move(task));
   m_event_holder.notify_one();
}
void ThreadPool::threadFunc() {
   while (true) {
      task_type task_to_do;
      std::unique_lock<std::mutex> lock(m_locker);
      m_event_holder.wait(lock, [&]() {
         return !m_task_queue.empty() || !m_work;
         });
      if (!m_work && m_task_queue.empty())
         return;
      task_to_do = std::move(m_task_queue.front());
      m_task_queue.pop();
      lock.unlock();
      task_to_do();
   }
}
