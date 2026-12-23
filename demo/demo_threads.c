// SPDX-License-Identifier: GPL-2.0
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <sys/resource.h>

static volatile sig_atomic_t stop;

static void on_sigint(int sig)
{
	(void)sig;
	stop = 1;
}

static long long now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static void sleep_ms(int ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };

	nanosleep(&ts, NULL);
}

static void burn_ms(int ms)
{
	long long end = now_ms() + ms;
	volatile unsigned long x = 0;

	while (now_ms() < end)
		x++;
	(void)x;
}

static void role_sleeper(void)
{
	while (!stop)
		sleep_ms(200);
}

static void role_cpu_user(void)
{
	volatile unsigned long x = 0;

	while (!stop)
		x++;
	(void)x;
}

static void role_cpu_sys(void)
{
	while (!stop)
		syscall(SYS_getppid);
}

static void role_light(void)
{
	while (!stop) {
		burn_ms(100);
		sleep_ms(100);
	}
}

static void role_short(void)
{
	int i;

	for (i = 0; i < 150 && !stop; i++)
		sleep_ms(100);
}

struct worker {
	const char *name;
	void (*run)(void);
	int cpu;        /* -1 = bez vezivanja za jezgro */
	int nice;       /* 0 = bez promene */
	int policy;     /* -1 = bez promene */
	pid_t tid;
};

static struct worker workers[] = {
	/* ime           uloga          cpu nice policy */
	{ "sleeper",     role_sleeper,  -1,  0, -1,          0 },
	{ "cpu-user",    role_cpu_user, -1,  0, -1,          0 },
	{ "cpu-sys",     role_cpu_sys,  -1,  0, -1,          0 },
	{ "pin-a",       role_cpu_user,  1,  0, -1,          0 },
	{ "pin-b",       role_cpu_user,  1,  0, -1,          0 },
	{ "nice-10",     role_light,    -1, 10, -1,          0 },
	{ "batch",       role_light,    -1,  0, SCHED_BATCH, 0 },
	{ "short-lived", role_short,    -1,  0, -1,          0 },
};

#define NWORKERS (sizeof(workers) / sizeof(workers[0]))

static void *thread_main(void *arg)
{
	struct worker *w = arg;
	int err;

	w->tid = syscall(SYS_gettid);
	pthread_setname_np(pthread_self(), w->name);

	if (w->cpu >= 0) {
		cpu_set_t set;

		CPU_ZERO(&set);
		CPU_SET(w->cpu, &set);
		err = pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
		if (err)
			fprintf(stderr, "[%s] affinity: %s\n", w->name, strerror(err));
	}

	if (w->nice && setpriority(PRIO_PROCESS, w->tid, w->nice) < 0)
		perror(w->name);

	if (w->policy >= 0) {
		struct sched_param sp = { 0 };

		err = pthread_setschedparam(pthread_self(), w->policy, &sp);
		if (err)
			fprintf(stderr, "[%s] policy: %s\n", w->name, strerror(err));
	}

	w->run();
	return NULL;
}

int main(int argc, char **argv)
{
	pthread_t th[NWORKERS];
	size_t i, created = 0;
	int duration = 60, t, err;

	if (argc > 1)
		duration = atoi(argv[1]);
	if (duration <= 0) {
		fprintf(stderr, "upotreba: %s [trajanje_u_sekundama]\n", argv[0]);
		return 1;
	}

	signal(SIGINT, on_sigint);

	printf("PID procesa: %d (trajanje %d s, Ctrl+C prekida)\n",
	       getpid(), duration);
	printf("U drugom terminalu pokreni: ./test_mt %d\n\n", getpid());

	for (i = 0; i < NWORKERS; i++) {
		err = pthread_create(&th[i], NULL, thread_main, &workers[i]);
		if (err) {
			fprintf(stderr, "pthread_create(%s): %s\n",
				workers[i].name, strerror(err));
			stop = 1;
			break;
		}
		created++;
	}

	sleep(1);
	printf("%-12s %s\n", "NIT", "TID");
	printf("%-12s %d (glavna nit, TID je jednak PID-u)\n", "main", getpid());
	for (i = 0; i < created; i++)
		printf("%-12s %d\n", workers[i].name, workers[i].tid);
	printf("\n");

	for (t = 1; t <= duration && !stop; t++) {
		sleep(1);
		if (t % 5 == 0)
			printf("[main] t=%ds\n", t);
	}

	stop = 1;
	for (i = 0; i < created; i++)
		pthread_join(th[i], NULL);
	printf("[main] kraj\n");
	return 0;
}