// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/sched/cputime.h>
#include <linux/pid.h>
#include <linux/rcupdate.h>
#include <linux/cred.h>
#include <linux/capability.h>
#include <linux/cpumask.h>
#include "my_threads.h"

#define MT_MAX_CAPACITY 4096

static bool mythr_may_access(struct task_struct *task)
{
	const struct cred *tc;
	kuid_t me = current_euid();
	bool ok;

	if (capable(CAP_SYS_PTRACE))
		return true;

	rcu_read_lock();
	tc = __task_cred(task);
	ok = uid_eq(me, tc->euid) && uid_eq(me, tc->suid) &&
	     uid_eq(me, tc->uid);
	rcu_read_unlock();
	return ok;
}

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

static long mythr_collect(struct mt_request *req)
{
	struct mt_thread_info *kbuf = NULL;
	struct task_struct *task, *t;
	unsigned int total = 0, filled = 0;
	long ret = 0;

	if (req->capacity) {
		kbuf = kvcalloc(req->capacity, sizeof(*kbuf), GFP_KERNEL);
		if (!kbuf)
			return -ENOMEM;
	}

	rcu_read_lock();
	task = get_pid_task(find_vpid(req->pid), PIDTYPE_PID);
	rcu_read_unlock();
	
	if (!task) {
		ret = -ESRCH;
		goto out;
	}

	if (!mythr_may_access(task)) {
		ret = -EPERM;
		goto out_put;
	}

	rcu_read_lock();
	for_each_thread(task, t) {
		if (filled < req->capacity)
			mythr_fill(&kbuf[filled++], t);
		total++;
	}
	rcu_read_unlock();

	if (filled &&
	    copy_to_user(u64_to_user_ptr(req->buf), kbuf,
			 filled * sizeof(*kbuf))) {
		ret = -EFAULT;
		goto out_put;
	}
	req->count = total;

out_put:
	put_task_struct(task);
out:
	kvfree(kbuf);
	return ret;
}


static int mythr_open(struct inode *inode, struct file *file)
{
	pr_debug("my_threads_mod: open\n");
	return 0;
}

static int mythr_release(struct inode *inode, struct file *file)
{
	pr_debug("my_threads_mod: release\n");
	return 0;
}

static long mythr_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct mt_request req;
	long ret;

	if (cmd != MT_GET_THREADS)
		return -ENOTTY;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;

	if (req.flags != 0 || req.pid <= 0)
		return -EINVAL;
	
	if (req.capacity > MT_MAX_CAPACITY)
		return -E2BIG;
	
	if (req.capacity > 0 && req.buf == 0)
		return -EINVAL;

	req.count = 0;
	ret = mythr_collect(&req);
	if (ret)
		return ret;

	if (put_user(req.count, &((struct mt_request __user *)arg)->count))
		return -EFAULT;
	return 0;
}


static const struct file_operations mythr_fops = {
	.owner = THIS_MODULE,
	.open = mythr_open,
	.release = mythr_release,
	.unlocked_ioctl = mythr_ioctl,
};

static struct miscdevice mythr_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "my_threads",
	.fops = &mythr_fops,
	.mode = 0666,
};

static int __init mythr_init(void)
{
	int ret = misc_register(&mythr_misc);

	if (ret) {
        pr_err("my_threads_mod: misc_register nije uspeo: (%d)\n", ret);
        return ret;
    }
	pr_info("my_threads_mod: registrovan /dev/%s (minor %d)\n", mythr_misc.name, mythr_misc.minor);
	return 0;
}

static void __exit mythr_exit(void)
{
	misc_deregister(&mythr_misc);
	pr_info("my_threads_mod: uklonjen\n");
}

module_init(mythr_init);
module_exit(mythr_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Strahinja Djordjevic");
MODULE_DESCRIPTION("my_threads kernel modul");
