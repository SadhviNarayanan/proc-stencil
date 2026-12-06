CC = gcc
# -fno-pie -no-pie : context.c's assembly uses absolute addresses (and HW5 needs it)
# -fcommon         : globals are defined in headers (needed on GCC >= 10)
FLAGS = -Og -g -Wall -fsanitize=address -fno-pie -no-pie -fcommon
# keep GCC from turning the loops in our memset/memcpy into calls to themselves
STRFLAGS = -fno-tree-loop-distribute-patterns
INCLUDE = -I. -Iinclude

SRCS = sys/mem/mem.c sys/disk/disk.c \
       util/spinlock.c util/list.c util/string.c \
       src/slab_allocator.c src/buddy_allocator.c \
       src/proc.c src/kthread.c src/context.c src/sched.c \
       src/svfs.c src/vnode.c src/mobj.c src/namev.c

OBJS = $(patsubst %.c,bin/%.o,$(SRCS))

all: boottest forktest multithreadtest

bin/util/string.o: util/string.c
	@mkdir -p $(dir $@)
	$(CC) $(FLAGS) $(STRFLAGS) $(INCLUDE) -c $< -o $@

bin/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(FLAGS) $(INCLUDE) -c $< -o $@

boottest: $(OBJS)
	$(CC) $(FLAGS) $(INCLUDE) $(OBJS) test/boot_test.c -o bin/boot_test -ldl

forktest: $(OBJS)
	$(CC) $(FLAGS) $(INCLUDE) $(OBJS) test/fork_test.c -o bin/fork_test -ldl

multithreadtest: $(OBJS)
	$(CC) $(FLAGS) $(INCLUDE) $(OBJS) test/multithread_test.c -o bin/multithread_test -ldl

loadshell: $(OBJS)
	$(CC) $(FLAGS) $(INCLUDE) $(OBJS) test/load_shell.c -o bin/load_shell -ldl

shelltest: $(OBJS)
	$(CC) $(FLAGS) -z execstack $(INCLUDE) $(OBJS) test/shell_test.c -o bin/shell_test -ldl

# disk image tools (from fs_maker)
empty-iso:
	dd if=/dev/zero bs=4096 count=161 > sys/empty-fs.iso

fs-maker: src/fs-maker.c include/svfs.h
	@mkdir -p bin
	$(CC) -std=c99 -Wall $(INCLUDE) src/fs-maker.c -o bin/fs-maker

fs: empty-iso fs-maker
	./bin/fs-maker

clean:
	rm -rf bin

.PHONY: all boottest forktest multithreadtest empty-iso fs-maker fs clean
