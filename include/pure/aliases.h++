
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <cstddef>
#include <memory>
#include <new>

#define FFF_DEFAULT_CACHE_LINE std::hardware_destructive_interference_size

class Task;

template<typename T, size_t Alignment>
class ChaseLevDeque;

using TaskRawPtr = Task*;
using TaskOwnerPtr = std::unique_ptr<Task>;

using WorkerTaskQueue = ChaseLevDeque<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;




#endif //CONCAL_ALIASES_H
