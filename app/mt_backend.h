#ifndef MT_BACKEND_H
#define MT_BACKEND_H

#include "my_threads.h"

#define MT_DEVICE_PATH "/dev/my_threads"

int mt_fetch_module(int pid, struct mt_thread_info **out, unsigned int *count);
int mt_fetch_syscall(int pid, struct mt_thread_info **out, unsigned int *count);

#endif