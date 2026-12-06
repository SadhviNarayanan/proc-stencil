#include "kthread.h"
#include "proc.h"
#include "sched.h"
#include "buddy_allocator.h"
#include "svfs.h"
#include <stdio.h>

// Note: most of this code is reused from our boot_test.c in process assignment

// declared by hand: <stdlib.h> would clash with our pid_t in util/ktypes.h
void *malloc(unsigned long size);
void free(void *ptr);
int strcmp(const char *s1, const char *s2);

const int NUM_INITS = 7;

typedef void (*init_func_t)();
init_func_t init_funcs[] = {
    mem_init,
    buddy_init, // was slab_init; buddy_init calls slab_init itself
    svfs_init,  // mount the disk, so init can find /shell
    proc_init,
    kthread_init,
    sched_init,
    proc_idleproc_init
};

static context_t bootstrap_ctx;

void *start_initproc(long arg1, void *arg2) {
    // the shell has to be in memory before we make init's thread,
    // since init's thread starts running at the shell's main
    kthread_func_t shell_main = proc_shell_start();
    if (shell_main == NULL) {
        fprintf(stderr, "Could not load the shell from the disk.\n");
        return NULL;
    }

    proc_initproc = proc_create("init");
    kthread_t *init_thread = kthread_create(proc_initproc, shell_main, 0, NULL);

    // bc our system only really handles one at a time, we set this here
    curproc = proc_initproc;
    curthr = init_thread;

    // we're bypassing the scheduler, so pull init off the run queue ourselves:
    // sched_switch assumes the running thread is never on kt_runq
    spinlock_lock(&kt_runq.tq_lock);
    list_remove_front(&kt_runq.tq_list);
    spinlock_unlock(&kt_runq.tq_lock);
    init_thread->kt_state = KT_ON_CPU;

    context_make_active(&init_thread->kt_ctx);

    return NULL;
}

int main(int argc, char **argv) {
    // initialize subsystems
    for (int i = 0; i < NUM_INITS; i++) {
        init_funcs[i]();
    }

    // start_initproc loads the shell from the disk, and the file system puts
    // whole 4KB disk blocks on the stack -- one page is not enough
    void *bootstrap_stack = page_alloc_n(DEFAULT_STACK_SIZE_PAGES);
    if (bootstrap_stack == NULL) {
        return -1;
    }

    context_setup(&bootstrap_ctx, start_initproc, 0, NULL, bootstrap_stack,
                  DEFAULT_STACK_SIZE_PAGES * PAGE_SIZE, NULL);
    context_switch(&bios_ctx, &bootstrap_ctx); // saves this as the place where bios ctx will restore

    // check if process is running
    if (strcmp(curproc->p_name, "init") != 0) {
        fprintf(stderr, "Current process should be init, have %s", curproc->p_name);
    }

    // check if there is only one process
    if (proc_list.size != 1) {
        fprintf(stderr, "There should be one process running, there are %ld.\n", proc_list.size);
    }

    // finish initproc and clean up
    initproc_finish();
    proc_cleanup();

    // all processes should be gone!
    if (proc_list.size != 0) {
        fprintf(stderr, "There should be no process running, there are %ld.\n", proc_list.size);
    }

    return 0;
}