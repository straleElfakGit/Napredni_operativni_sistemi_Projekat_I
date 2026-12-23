#ifndef MT_PRINT_H
#define MT_PRINT_H

#include "my_threads.h"
#include "mt_stats.h"

void mt_print_table(const struct mt_thread_info *v, unsigned int n);
void mt_print_summary(const struct mt_summary *s);
void mt_report_error(const char *what, int err);

#endif