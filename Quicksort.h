#include <iostream>
#include <chrono>
#include <random>
#include <atomic>
#include "RequestHandler.h"

const int MIN_ASYNC_LEFT_SIZE = 100000;
bool make_thread{ true };

struct SortContext {
   std::promise<void> done;
   std::atomic<int> tasks_in_progress{ 0 };
};

//функция генерации рандомных чисел
void generatorRandom(std::vector<int>& vec, const int& SIZE) {
   std::mt19937 engine(std::random_device{}());
   std::uniform_int_distribution<> uniformDist(1, 1000);
   std::generate(vec.begin(), vec.end(), [&]() { return uniformDist(engine); });
}
//функция проверки отсортирован ли вектор
void IsSorted(std::vector<int>& vec, long SIZE) {
   bool IsSort = true;
   for (long i = 0; i < SIZE - 1; i++) {
      if (vec[i] > vec[i + 1]) {
         IsSort = false;
      }
   }
   IsSort ? std::cout << "===Sorted===" << std::endl : std::cout << "===Unsorted===" << std::endl;
}
//qsort без async
void qsort(std::vector<int>& vec, int left, int right) {
   if (left >= right) return;
   long left_bound = left;
   long right_bound = right;

   long middle = vec[(left_bound + right_bound) / 2];

   do {
      while (vec[left_bound] < middle) {
         left_bound++;
      }
      while (vec[right_bound] > middle) {
         right_bound--;
      }

      //Меняем элементы местами
      if (left_bound <= right_bound) {
         std::swap(vec[left_bound], vec[right_bound]);
         left_bound++;
         right_bound--;
      }
   } while (left_bound <= right_bound);

   // запускаем обе части синхронно
   qsort(vec, left, right_bound);
   qsort(vec, left_bound, right);
}
//qsort с async
void qsortAsync(std::vector<int>& vec, int left, int right) {
   if (left >= right) return;
   long left_bound = left;
   long right_bound = right;

   long middle = vec[(left_bound + right_bound) / 2];

   do {
      while (vec[left_bound] < middle) {
         left_bound++;
      }
      while (vec[right_bound] > middle) {
         right_bound--;
      }

      //Меняем элементы местами
      if (left_bound <= right_bound) {
         std::swap(vec[left_bound], vec[right_bound]);
         left_bound++;
         right_bound--;
      }
   } while (left_bound <= right_bound);

   if (make_thread && (right_bound - left > MIN_ASYNC_LEFT_SIZE))
   {
      // если элементов в левой части больше чем 10000
      // вызываем асинхронно рекурсию для правой части
      auto f = std::async(std::launch::async, [&]() {
         qsortAsync(vec, left, right_bound);
         });
      qsortAsync(vec, left_bound, right);
   }
   else {
      // запускаем обе части синхронно
      qsortAsync(vec, left, right_bound);
      qsortAsync(vec, left_bound, right);
   }
}
//qsort с async и пулом потоков
void qsortAsyncPoolImpl(RequestHandler& RH, std::shared_ptr<SortContext> ctx, std::vector<int>& vec, int left, int right) {
   if (left >= right) {
      return;
   }
   int left_bound = left;
   int right_bound = right;
   int middle = vec[(left_bound + right_bound) / 2];
   do {
      while (vec[left_bound] < middle) {
         ++left_bound;
      }
      while (vec[right_bound] > middle) {
         --right_bound;
      }
      if (left_bound <= right_bound) {
         std::swap(vec[left_bound], vec[right_bound]);
         ++left_bound;
         --right_bound;
      }
   } while (left_bound <= right_bound);

   // левая часть [left, right_bound]
   int left_size = right_bound - left + 1;
   if (left_size > MIN_ASYNC_LEFT_SIZE && left < right_bound) {
      // большую левую часть отдаём в пул
      ctx->tasks_in_progress.fetch_add(1);
      RH.pushRequest([&RH, ctx, &vec, left, right_bound]() {
         qsortAsyncPoolImpl(RH, ctx, vec, left, right_bound);
         // эта задача завершилась
         if (ctx->tasks_in_progress.fetch_sub(1) == 1) {
            ctx->done.set_value();
         }
         });
   }
   else if (left < right_bound) {
      qsortAsyncPoolImpl(RH, ctx, vec, left, right_bound);
   }
   if (left_bound < right) {
      qsortAsyncPoolImpl(RH, ctx, vec, left_bound, right);
   }
}
std::future<void> qsortAsyncPool(RequestHandler& RH, std::vector<int>& vec, int left, int right)
{
   auto ctx = std::make_shared<SortContext>();
   ctx->tasks_in_progress = 1;                 // считаем корневую задачу
   std::future<void> fut = ctx->done.get_future();

   // запускаем корневую задачу через пул
   RH.pushRequest([&RH, ctx, &vec, left, right]() {
      qsortAsyncPoolImpl(RH, ctx, vec, left, right);
      // корневая задача завершена
      if (ctx->tasks_in_progress.fetch_sub(1) == 1) {
         ctx->done.set_value();
      }
      });

   return fut;
}