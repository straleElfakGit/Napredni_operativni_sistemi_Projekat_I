#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "mt_print.h"

static const char *policy_name(unsigned int p)
{
	switch (p) {
        case 0: return "OTHER";
        case 1: return "FIFO";
        case 2: return "RR";
        case 3: return "BATCH";
        case 5: return "IDLE";
        case 6: return "DEADLINE";
        default: return "?";
	}
}

static const char *state_name(int c)
{
	switch (c) {
        case 'R': return "radi ili ceka procesor";
        case 'S': return "spava";
        case 'D': return "neprekidivo cekanje";
        case 'T': return "zaustavljena";
        case 't': return "zaustavljena (debager)";
        case 'X': return "mrtva";
        case 'Z': return "zombi";
        case 'P': return "parkirana";
        case 'I': return "idle";
        default:  return "nepoznato";
	}
}

static void fmt_ms(char *out, size_t sz, unsigned long long ns)
{
	snprintf(out, sz, "%llu.%03llu",
		 ns / 1000000ULL, (ns / 1000ULL) % 1000ULL);
}

void mt_print_table(const struct mt_thread_info *v, unsigned int n)
{
	char ut[32], st[32];
	unsigned int i;

	printf("%6s %6s %-16s %s %4s %4s %-8s %3s %-8s %12s %12s %8s %8s\n",
	       "TID", "TGID", "NAME", "S", "PRIO", "NICE", "POLICY", "CPU",
	       "AFFINITY", "UTIME[ms]", "STIME[ms]", "VOL", "INVOL");
	for (i = 0; i < n; i++) {
		fmt_ms(ut, sizeof(ut), v[i].utime_ns);
		fmt_ms(st, sizeof(st), v[i].stime_ns);
		printf("%6d %6d %-16s %c %4d %4d %-8s %3d 0x%-6llx %12s %12s %8llu %8llu\n",
		       v[i].tid, v[i].tgid, v[i].comm, (char)v[i].state,
		       v[i].prio, v[i].nice, policy_name(v[i].policy), v[i].cpu,
		       (unsigned long long)v[i].cpus_allowed, ut, st,
		       (unsigned long long)v[i].nvcsw,
		       (unsigned long long)v[i].nivcsw);
	}
}

void mt_print_summary(const struct mt_summary *s)
{
	char a[32], b[32], c[32];
	int ch;

	printf("=== Zbirni podaci ===\n");
	printf("Ukupan broj niti: %u\n", s->total);
	printf("Niti po stanju:\n");
	for (ch = 1; ch < 256; ch++)
		if (s->by_state[ch])
			printf("  %c (%s): %u\n", ch, state_name(ch),
			       s->by_state[ch]);

	fmt_ms(a, sizeof(a), s->utime_ns);
	fmt_ms(b, sizeof(b), s->stime_ns);
	fmt_ms(c, sizeof(c), s->utime_ns + s->stime_ns);
	printf("Procesorsko vreme: user %s ms, system %s ms, ukupno %s ms\n",
	       a, b, c);
	printf("Promene konteksta: dobrovoljne %llu, nedobrovoljne %llu, ukupno %llu\n",
	       s->nvcsw, s->nivcsw, s->nvcsw + s->nivcsw);

	fmt_ms(a, sizeof(a), s->cpu_top_ns);
	printf("Najvise CPU vremena: TID %d (%s), %s ms\n",
	       s->cpu_top_tid, s->cpu_top_comm, a);
	printf("Najvise promena konteksta: TID %d (%s), %llu\n",
	       s->ctx_top_tid, s->ctx_top_comm, s->ctx_top);
}

void mt_report_error(const char *what, int err)
{
	switch (err) {
	case ENOENT:
		fprintf(stderr, "%s: uredjaj ne postoji (da li je modul ucitan?)\n", what);
		break;
	case EACCES:
		fprintf(stderr, "%s: nemate pravo pristupa uredjaju\n", what);
		break;
	case ENOSYS:
		fprintf(stderr, "%s: nije dostupno (nije implementirano ili ga kernel nema)\n", what);
		break;
	case ESRCH:
		fprintf(stderr, "%s: proces sa tim PID-om ne postoji\n", what);
		break;
	case EPERM:
		fprintf(stderr, "%s: nemate pravo da citate taj proces (probajte sudo)\n", what);
		break;
	case EINVAL:
		fprintf(stderr, "%s: neispravan argument\n", what);
		break;
	case E2BIG:
		fprintf(stderr, "%s: trazeni kapacitet je veci od dozvoljenog\n", what);
		break;
	case EFAULT:
		fprintf(stderr, "%s: neispravna adresa bafera\n", what);
		break;
	case ENOMEM:
		fprintf(stderr, "%s: nestalo je memorije\n", what);
		break;
	case EAGAIN:
		fprintf(stderr, "%s: broj niti se stalno menja, pokusajte ponovo\n", what);
		break;
	default:
		fprintf(stderr, "%s: %s\n", what, strerror(err));
		break;
	}
}