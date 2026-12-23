// SPDX-License-Identifier: GPL-2.0

#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/errno.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/sched/cputime.h>
#include <linux/pid.h>
#include <linux/ptrace.h>
#include <linux/rcupdate.h>
#include <linux/cpumask.h>
#include <linux/my_threads.h>

#define MT_MAX_CAPACITY 4096

static void mythr_fill(struct mt_thread_info *e, struct task_struct *t)
{
	u64 ut, st;

	memset(e, 0, sizeof(*e));
	e->tid = task_pid_vnr(t);
	e->tgid = task_tgid_vnr(t);
	get_task_comm(e->comm, t);
	e->state = (unsigned char)task_state_to_char(t);
	e->prio = t->prio;
	e->nice = task_nice(t);
	e->policy = t->policy;
	e->cpu = task_cpu(t);
	e->cpus_allowed = (u64)cpumask_bits(&t->cpus_mask)[0];
	task_cputime_adjusted(t, &ut, &st);
	e->utime_ns = ut;
	e->stime_ns = st;
	e->nvcsw = t->nvcsw;
	e->nivcsw = t->nivcsw;
}

SYSCALL_DEFINE3(my_threads, pid_t, pid, struct mt_thread_info __user *, buf, unsigned int, capacity)
{
	struct mt_thread_info *kbuf = NULL;
	struct task_struct *task, *t;
	unsigned int total = 0, filled = 0;
	long ret;

	if (pid <= 0)
		return -EINVAL;
	if (capacity > MT_MAX_CAPACITY)
		return -E2BIG;
	if (capacity) {
		if (!buf || !access_ok(buf, (size_t)capacity * sizeof(*buf)))
			return -EFAULT;

		kbuf = kvcalloc(capacity, sizeof(*kbuf), GFP_KERNEL);
		if (!kbuf)
			return -ENOMEM;
	}

	rcu_read_lock();
	task = get_pid_task(find_vpid(pid), PIDTYPE_PID);
	rcu_read_unlock();
	if (!task) {
		ret = -ESRCH;
		goto out;
	}

	if (!ptrace_may_access(task, PTRACE_MODE_READ_REALCREDS)) {
		ret = -EPERM;
		goto out_put;
	}

	rcu_read_lock();
	for_each_thread(task, t) {
		if (filled < capacity)
			mythr_fill(&kbuf[filled++], t);
		total++;
	}
	rcu_read_unlock();

	if (filled &&
	    copy_to_user(buf, kbuf, filled * sizeof(*kbuf))) {
		ret = -EFAULT;
		goto out_put;
	}
	ret = total;

out_put:
	put_task_struct(task);
out:
	kvfree(kbuf);
	return ret;
}