#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include "mt_backend.h"

#ifndef __NR_my_threads
#define __NR_my_threads 455
#endif

int mt_fetch_module(int pid, struct mt_thread_info **out, unsigned int *count)
{
	struct mt_request req;
	struct mt_thread_info *buf = NULL;
	unsigned int cap = 0;
	int fd, attempt, err;

	fd = open(MT_DEVICE_PATH, O_RDWR);
	if (fd < 0)
		return -errno;

	for (attempt = 0; attempt < 5; attempt++) {
		memset(&req, 0, sizeof(req));
		req.pid = pid;
		req.capacity = cap;
		req.buf = (__u64)(uintptr_t)buf;

		if (ioctl(fd, MT_GET_THREADS, &req) < 0) {
			err = -errno;
			goto fail;
		}
		if (req.count <= cap) {
			close(fd);
			*out = buf;
			*count = req.count;
			return 0;
		}

		free(buf);
		cap = req.count + 16;
		buf = calloc(cap, sizeof(*buf));
		if (!buf) {
			err = -ENOMEM;
			goto fail;
		}
	}
	err = -EAGAIN;

fail:
	free(buf);
	close(fd);
	return err;
}

int mt_fetch_syscall(int pid, struct mt_thread_info **out, unsigned int *count)
{
	struct mt_thread_info *buf = NULL;
	unsigned int cap = 0;
	long ret;
	int attempt, err;

	for (attempt = 0; attempt < 5; attempt++) {
		ret = syscall(__NR_my_threads, pid, buf, cap);
		if (ret < 0) {
			err = -errno;
			goto fail;
		}
		if ((unsigned long)ret <= cap) {
			*out = buf;
			*count = (unsigned int)ret;
			return 0;
		}

		free(buf);
		cap = (unsigned int)ret + 16;
		buf = calloc(cap, sizeof(*buf));
		if (!buf) {
			err = -ENOMEM;
			goto fail;
		}
	}
	err = -EAGAIN;

fail:
	free(buf);
	return err;
}