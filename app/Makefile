CFLAGS = -Wall -Wextra -O2 -I../include
OBJS = main.o mt_backend.o mt_stats.o mt_print.o

my_threads: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJS): mt_backend.h mt_stats.h mt_print.h ../include/my_threads.h

clean:
	rm -f my_threads $(OBJS)

.PHONY: clean
