#ifndef MY_THREADS_H
#define MY_THREADS_H

#include <linux/types.h>
#include <linux/ioctl.h>

#define MT_COMM_LEN 16

struct mt_thread_info {
	__s32 tid;                  // identifikator niti
	__s32 tgid;                 // identifikator grupe niti
	char  comm[MT_COMM_LEN];    // nazi niti
	__u32 state;                // trenutno stanje niti. ASCII slovo stanja: R, S, D, T... 
	__s32 prio;                 // prioritet niti
	__s32 nice;                 // nice vrednost niti
	__u32 policy;               // politika rasporedjivanja
	__s32 cpu;                  // identifikator procesora 
	__u32 reserved;             // popuna, uvek 0
	__u64 cpus_allowed;         // skup procesora na kojima nit moze da se izvrsava
	__u64 utime_ns;             // procesorsko vreme u korisnickom rezimu
	__u64 stime_ns;             // procesorsko vreme u kernel rezimu
	__u64 nvcsw;                // broj dobrovoljnih promena konteksta
	__u64 nivcsw;               // broj nedobrovoljnih promena konteksta
};

struct mt_request {
	__s32 pid;            // ulaz: PID procesa
	__u32 capacity;       // ulaz: broj mesta u baferu
	__u32 count;          // izlaz: ukupan broj niti u procesu
	__u32 flags;          // ulaz: mora biti 0
	__u64 buf;            // ulaz: adresa bafera, kao broj
};

#define MT_IOC_MAGIC   'q'
#define MT_GET_THREADS _IOWR(MT_IOC_MAGIC, 1, struct mt_request)

_Static_assert(sizeof(struct mt_thread_info) == 88, "mt_thread_info: velicina");
_Static_assert(sizeof(struct mt_request) == 24, "mt_request: velicina");

#endif