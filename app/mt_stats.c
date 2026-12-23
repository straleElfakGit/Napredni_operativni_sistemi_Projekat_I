#include <stdlib.h>
#include <string.h>
#include "mt_stats.h"

static unsigned long long cpu_of(const struct mt_thread_info *t)
{
	return t->utime_ns + t->stime_ns;
}

static unsigned long long ctx_of(const struct mt_thread_info *t)
{
	return t->nvcsw + t->nivcsw;
}

void mt_compute_summary(const struct mt_thread_info *v, unsigned int n, struct mt_summary *s)
{
	unsigned int i;

	memset(s, 0, sizeof(*s));
	s->total = n;

	for (i = 0; i < n; i++) {
		const struct mt_thread_info *t = &v[i];

		s->by_state[(unsigned char)t->state]++;
		s->utime_ns += t->utime_ns;
		s->stime_ns += t->stime_ns;
		s->nvcsw += t->nvcsw;
		s->nivcsw += t->nivcsw;

		if (i == 0 || cpu_of(t) > s->cpu_top_ns) {
			s->cpu_top_tid = t->tid;
			s->cpu_top_ns = cpu_of(t);
			memcpy(s->cpu_top_comm, t->comm, MT_COMM_LEN);
			s->cpu_top_comm[MT_COMM_LEN - 1] = '\0';
		}
		if (i == 0 || ctx_of(t) > s->ctx_top) {
			s->ctx_top_tid = t->tid;
			s->ctx_top = ctx_of(t);
			memcpy(s->ctx_top_comm, t->comm, MT_COMM_LEN);
			s->ctx_top_comm[MT_COMM_LEN - 1] = '\0';
		}
	}
}

static int cmp_tid(const void *a, const void *b)
{
	const struct mt_thread_info *x = a, *y = b;

	return (x->tid > y->tid) - (x->tid < y->tid);
}

static int cmp_cpu(const void *a, const void *b)
{
	unsigned long long x = cpu_of(a), y = cpu_of(b);

	if (x == y)
		return cmp_tid(a, b);
	return (x < y) - (x > y);
}

static int cmp_ctx(const void *a, const void *b)
{
	unsigned long long x = ctx_of(a), y = ctx_of(b);

	if (x == y)
		return cmp_tid(a, b);
	return (x < y) - (x > y);
}

void mt_sort(struct mt_thread_info *v, unsigned int n, enum mt_sort_key key)
{
	int (*cmp)(const void *, const void *) = cmp_tid;

	if (key == MT_SORT_CPU)
		cmp = cmp_cpu;
	else if (key == MT_SORT_CTX)
		cmp = cmp_ctx;
	qsort(v, n, sizeof(*v), cmp);
}

int mt_parse_sort_key(const char *s, enum mt_sort_key *key)
{
	if (!strcmp(s, "tid"))
		*key = MT_SORT_TID;
	else if (!strcmp(s, "cpu"))
		*key = MT_SORT_CPU;
	else if (!strcmp(s, "ctx"))
		*key = MT_SORT_CTX;
	else
		return -1;
	return 0;
}