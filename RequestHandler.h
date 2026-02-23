#pragma once
#include "ThreadPool.h"

class RequestHandler {
public:
   RequestHandler();
   ~RequestHandler();
   // отправка запроса на выполнение
   void pushRequest(task_type task);
private:
   // пул потоков
   ThreadPool m_tpool;
};