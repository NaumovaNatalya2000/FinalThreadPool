#include "RequestHandler.h"
#include "Quicksort.h"

int main() {
   const int SIZE = 1000000;
   //вектор рандомных значений
   std::vector<int> randValues(SIZE);
   //генератор рандомных чисел
   generatorRandom(randValues, SIZE);
   /*======================================================================*/
   std::cout << "======qsort not async======" << std::endl;
   auto sta = std::chrono::system_clock::now();
   //qsort без async
   qsort(randValues, 0, SIZE - 1);
   std::chrono::duration<double> dur = std::chrono::system_clock::now() - sta;
   std::cout << "Time for sorted " << dur.count() << " seconds" << std::endl;
   //проверка сортировки
   IsSorted(randValues, SIZE);
   /*======================================================================*/
   std::cout << "======qsort with async======" << std::endl;
   //qsort с async
   generatorRandom(randValues, SIZE);
   sta = std::chrono::system_clock::now();
   qsortAsync(randValues, 0, SIZE - 1);
   dur = std::chrono::system_clock::now() - sta;
   std::cout << "Time for sorted " << dur.count() << " seconds" << std::endl;
   //проверка сортировки
   IsSorted(randValues, SIZE);

   /*======================================================================*/
   RequestHandler RH;
   std::cout << "======qsort with async and pool======" << std::endl;
   //qsort с async
   generatorRandom(randValues, SIZE);
   sta = std::chrono::system_clock::now();
   auto f = qsortAsyncPool(RH, randValues, 0, SIZE - 1);
   f.wait();
   dur = std::chrono::system_clock::now() - sta;
   std::cout << "Time for sorted " << dur.count() << " seconds" << std::endl;
   //проверка сортировки
   IsSorted(randValues, SIZE);
}