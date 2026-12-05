
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <cstddef>

class Task;

template<typename T, size_t Alignment>
class ChaseLevDeque;

using TaskRawPtr = Task*;

using WorkerTaskQueue = ChaseLevDeque<TaskRawPtr>;

#endif //CONCAL_ALIASES_H
