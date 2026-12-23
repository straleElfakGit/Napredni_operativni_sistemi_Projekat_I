#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "my_threads.h"
#include "mt_backend.h"
#include "mt_stats.h"
#include "mt_print.h"

typedef int (*fetch_fn)(int, struct mt_thread_info **, unsigned int *);

static void usage(const char *prog)
{
	fprintf(stderr, "upotreba: %s (--syscall | --module) PID [--sort tid|cpu|ctx]\n", prog);
}

static int parse_pid(const char *s, int *pid)
{
	char *end;
	long v;

	errno = 0;
	v = strtol(s, &end, 10);
	if (errno || end == s || *end != '\0' || v <= 0 || v > INT_MAX)
		return -1;
	*pid = (int)v;
	return 0;
}

int main(int argc, char **argv)
{
	fetch_fn fetch = NULL;
	const char *what = NULL;
	enum mt_sort_key key = MT_SORT_TID;
	struct mt_thread_info *v = NULL;
	struct mt_summary s;
	unsigned int n = 0;
	int pid = 0, have_pid = 0, i, ret;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--syscall")) {
			fetch = mt_fetch_syscall;
			what = "sistemski poziv";
		} else if (!strcmp(argv[i], "--module")) {
			fetch = mt_fetch_module;
			what = "modul";
		} else if (!strcmp(argv[i], "--sort")) {
			if (i + 1 >= argc ||
			    mt_parse_sort_key(argv[++i], &key)) {
				usage(argv[0]);
				return 1;
			}
		} else if (!have_pid && parse_pid(argv[i], &pid) == 0) {
			have_pid = 1;
		} else {
			fprintf(stderr, "neispravan argument: %s\n", argv[i]);
			usage(argv[0]);
			return 1;
		}
	}
	if (!fetch || !have_pid) {
		usage(argv[0]);
		return 1;
	}

	ret = fetch(pid, &v, &n);
	if (ret < 0) {
		mt_report_error(what, -ret);
		return 1;
	}
	if (n == 0) {
		printf("proces %d nema niti (mozda se upravo zavrsava)\n", pid);
		free(v);
		return 0;
	}

	mt_compute_summary(v, n, &s);
	mt_sort(v, n, key);

	printf("Proces %d (nacin: %s)\n\n", pid, what);
	mt_print_table(v, n);
	printf("\n");
	mt_print_summary(&s);

	free(v);
	return 0;
}