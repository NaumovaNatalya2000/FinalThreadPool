#pragma once
#include <queue>
#include <future>
#include <condition_variable>
#include <vector>
#include <mutex>
#include <thread>
#include <functional>
#include <utility>

// удобное определение для сокращения кода
typedef std::function<void()> task_type;
// тип указатель на функцию, которая является эталоном для функций задач
typedef void (*FuncType) (std::vector<int>&, int, int);
// пул потоков

class ThreadPool {
public:
   // запуск
   void start();
   // остановка
   void stop();
   // проброс задач
   void push_task(task_type task);
   // функция входа для потока
   void threadFunc();
private:
   // потоки
   std::vector<std::thread> m_threads;
   // поддержка синхронизации очереди
   std::mutex m_locker;
   // очередь задач
   std::queue<task_type> m_task_queue;
   // для синхронизации работы потоков
   std::condition_variable m_event_holder;
   // флаг для остановки работы потоков
   volatile bool m_work{ false };
};