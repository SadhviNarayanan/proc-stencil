#include "proc.h"
#include "vfs.h"
#include "vnode.h"
#include <stdio.h>
#include <dlfcn.h>    // dlsym, to find libc's functions for the shell --> had to look online for this

proc_t *curproc;

void proc_init()
{
    // initialize global variables
    list_init(&proc_list);
    spinlock_init(&proc_list_lock);
    next_pid = 0;
    slab_allocator_init(&proc_allocator, sizeof(proc_t));

    // initialize first process
    proc_idleproc_init();
    curproc = proc_initproc;

    // initialize thread queue
    sched_init(); 
}

void proc_idleproc_init()
{
    idleproc.p_pid = next_pid;
    next_pid++;
    strncpy(idleproc.p_name, "idleproc", 8);

    list_init(&idleproc.p_threads);
    spinlock_init(&idleproc.p_threads_lock);
    list_init(&idleproc.p_children);
    spinlock_init(&idleproc.p_children_lock);
    idleproc.p_pproc = NULL; 

    list_link_init(&idleproc.p_list_link, NULL);
    list_link_init(&idleproc.p_child_link, NULL);

    idleproc.p_status = 0;
    idleproc.p_state = PROC_RUNNING;

    curproc = &idleproc;
    curthr = NULL;
}

/*
 * This function is implemented to tell the system to shut down and exit
 */
void initproc_finish()
{
    context_switch(&curthr->kt_ctx, &bios_ctx);
}

proc_t *proc_create(const char *name)
{
    proc_t *new_proc = buddy_obj_alloc(sizeof(proc_t));
    new_proc->p_pid = next_pid;
    next_pid++;
    strncpy(new_proc->p_name, name, MAX_STRING_LEN - 1);
    new_proc->p_name[MAX_STRING_LEN - 1] = '\0';

    list_init(&new_proc->p_threads);

    // need to clone all of the parents' threads
    spinlock_init(&new_proc->p_threads_lock);
    list_init(&new_proc->p_children);
    spinlock_init(&new_proc->p_children_lock);
    new_proc->p_pproc = curproc;

    list_link_init(&new_proc->p_list_link, new_proc);
    list_link_init(&new_proc->p_child_link, new_proc);

    // add to parent's children list
    spinlock_lock(&curproc->p_children_lock);
    list_insert(&curproc->p_children, &new_proc->p_child_link);
    spinlock_unlock(&curproc->p_children_lock);

    // add process to all process list
    spinlock_lock(&proc_list_lock);
    list_insert(&proc_list, &new_proc->p_list_link);
    spinlock_unlock(&proc_list_lock);

    idleproc.p_status = 0;
    idleproc.p_state = PROC_PENDING;

    return new_proc;
}

void proc_destroy(proc_t *proc)
{
    if (proc != curproc) {
        spinlock_lock(&proc_list_lock);
        list_remove_link(&proc_list, &proc->p_list_link);
        spinlock_unlock(&proc_list_lock);
    } else {
        list_remove_link(&proc_list, &proc->p_list_link);
    }
    buddy_obj_free(sizeof(proc_t), proc);
}

void proc_cleanup()
{
    curproc->p_state = PROC_DEAD;
    spinlock_lock(&proc_list_lock);
    if (proc_list.head->next != NULL)
    {
        proc_t *prevproc = curproc;
        curproc = proc_list.head->next->parent;
        list_remove_front(&proc_list);
        proc_destroy(prevproc);
    }
    else
    {
        list_remove_front(&proc_list);
        proc_destroy(curproc);
    }
    spinlock_unlock(&proc_list_lock);
}

void proc_thread_exiting(void *retval)
{
    spinlock_lock(&curproc->p_threads_lock);

    list_remove_link(&curproc->p_threads, &curthr->kt_plink);

    spinlock_lock(&kt_runq.tq_lock);
    list_remove_link(&kt_runq.tq_list, &curthr->kt_qlink);
    spinlock_unlock(&kt_runq.tq_lock);

    spinlock_unlock(&curproc->p_threads_lock);
    
    if (curproc->p_threads.size == 0)
    {
        curproc->p_state = PROC_DEAD;
        curproc->p_status = (long)retval;
        if (curproc == proc_initproc) {
            initproc_finish();
        }
    }
}

void proc_kill(proc_t *proc, long status)
{
    // lock the threads list
    spinlock_lock(&proc->p_threads_lock);

    // iterate through threads in process
    for (list_link_t *element = proc->p_threads.head; element != NULL;
         element = element->next)
    {
        // call kthreads cancel
        kthread_cancel(element->parent, &status);
        list_remove_front(&proc->p_threads);
    }

    // unlock the threads list
    spinlock_unlock(&proc->p_threads_lock);
}

void proc_kill_all()
{
    spinlock_lock(&proc_list_lock);

    for (list_link_t *element = proc_list.head; element != NULL;
         element = element->next)
    {
        proc_kill(element->parent, -1);
    }

    spinlock_unlock(&proc_list_lock);
}

/*
 * Loads shell binary from the file system into memory and returns a
 * pointer to its main function, which the init process can run
 */
kthread_func_t proc_shell_start()
{
    // find the shell by following its path through the file system
    vnode_t *file;
    if (namev_open(vfs_root_fs.fs_root, SHELL_PATH, &file) != 0) {
        return NULL;
    }

    // read the whole binary into memory our processes can reach
    char *shell = buddy_obj_alloc(file->vn_len);
    if (shell == NULL) {
        return NULL;
    }
    if (file->vn_ops->read(file, 0, shell, file->vn_len) != 0) {
        buddy_obj_free(file->vn_len, shell);
        return NULL;
    }

    // Note: I kept running into segfaults because jumping to main in the copied
    // bytes crashed at the first libc call (memset@plt): nothing had filled in
    // libc's addresses, which Linux's loader normally does. and i had a fixed address
    // had to look online for ways to solve this and dlopen seemed to be a solution

    // hand those bytes to Linux's loader: it only loads from a real file,
    // so save them to one first
    FILE *out = fopen(SHELL_TMP_FILE, "wb");
    if (out == NULL) {
        buddy_obj_free(file->vn_len, shell);
        return NULL;
    }
    fwrite(shell, 1, file->vn_len, out);
    fclose(out);
    buddy_obj_free(file->vn_len, shell);

    // load the shell into our memory and find its main by name
    void *handle = dlopen(SHELL_TMP_FILE, RTLD_NOW);
    if (handle == NULL) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
        return NULL;
    }
    kthread_func_t shell_main = (kthread_func_t) dlsym(handle, "main");
    return shell_main;
}