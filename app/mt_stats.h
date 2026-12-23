#ifndef MT_STATS_H
#define MT_STATS_H

#include "my_threads.h"

enum mt_sort_key { MT_SORT_TID, MT_SORT_CPU, MT_SORT_CTX };

struct mt_summary {
	unsigned int total;
	unsigned int by_state[256];
	unsigned long long utime_ns;
	unsigned long long stime_ns;
	unsigned long long nvcsw;
	unsigned long long nivcsw;
	int cpu_top_tid;
	char cpu_top_comm[MT_COMM_LEN];
	unsigned long long cpu_top_ns;
	int ctx_top_tid;
	char ctx_top_comm[MT_COMM_LEN];
	unsigned long long ctx_top;
};

void mt_compute_summary(const struct mt_thread_info *v, unsigned int n, struct mt_summary *s);
void mt_sort(struct mt_thread_info *v, unsigned int n, enum mt_sort_key key);
int mt_parse_sort_key(const char *s, enum mt_sort_key *key);

#endif