#include "buddy_allocator.h"

#include "sys/mem/mem.h"

#include "util/ktypes.h"
#include "util/string.h"

# define NUM_FREE_LISTS 5 // 4k, 8k, 16, 32, 64
static char *base;   // start of usable memory


// Put a free block on list i, using an unused node from the pool (all_chunks)
// appending to front
static void push(int i, char *addr) {
    chunk_t *c = all_chunks;
    all_chunks = c->next; // get next free chunk from pool
    c->addr = addr;
    c->next = free_list->lists[i]; // new chunk points to the current first chunk
    free_list->lists[i] = c; // new chunk becomescurrent first chunk
}

// Take the first free block off list i and return its node to the pool.
static char *pop(int i) {
    chunk_t *c = free_list->lists[i];
    free_list->lists[i] = c->next;
    char *addr = c->addr;
    c->addr = NULL;               // NULL addr = node not in use
    c->next = all_chunks;
    all_chunks = c;
    return addr;
}


/*
 * TODO: implement me!
 *
 * Hints:
 *   - we need to construct the free list, how many lists should reside in
 *     the structure?
 *   - to allocate the "chunks" and the free list, we need to reserve space in
 *     memory as a slab... how big will these components be?
 *   - once we have allocated space for the "mm" subsystem components, the
 *     amount of free space in memory has changed... bare this in mind when
 *     constructing your metadata!
 */
void buddy_init() {
    // allocate space for the free list and chunks at start of memory (dram)
    // memory starts at dram address
    char *mem_start = (char *)dram;

    // we have to allocate space for the free list and the chunks
    free_list = (free_list_t *)mem_start;

    spinlock_init(&mm_buddy_mutex);
    slab_init();

    // FREE LIST ALLOCATION
    // we need space for the free list and the head chunks, so we will allocate that space using the slab allocator
    slab_allocator_init(&buddy_slab_allocator, sizeof(free_list_t) + NUM_FREE_LISTS * sizeof(chunk_t));
    free_list = slab_obj_alloc(buddy_slab_allocator);
    // list of pointers to chunks
    free_list->lists = (chunk_t **) (free_list + 1); // need +1 to not just point to struct itself
    // initialize each of the lists in free_list to NULL
    for (int i = 0; i < NUM_FREE_LISTS; i++) {
        free_list->lists[i] = NULL;
    }

    // CHUNK ALLOCATION
    slab_allocator_init(&chunk_slab_allocator, sizeof(chunk_t));
    // need a slab object per chunk
    // we can simplify a chunk to a page, so at most we need NUM_PAGE chunks to keep track of (function of mem_size)
    // i.e. the smallest chunk you can reserve is a page in this system
    long max_free_blocks = mem_size / PAGE_SIZE;
    all_chunks = NULL;
    for (int i = 0; i < max_free_blocks; i++) {
        chunk_t *new_chunk = slab_obj_alloc(chunk_slab_allocator);
        new_chunk->addr = mem_start + sizeof(free_list_t) + (i * PAGE_SIZE);
        new_chunk->next = all_chunks;
        all_chunks = new_chunk; // add to the front of the list
    }

    // now slab allocator has appropriately changed the free_ptr to be past all the allocated chunks and free list, so we can set free_ptr to the next available memory
    long pages      = mem_size / PAGE_SIZE;
    long meta_pages = ((char *)free_ptr - mem_start + PAGE_SIZE - 1) / PAGE_SIZE;
    base            = mem_start + meta_pages * PAGE_SIZE;
    long usable     = (pages - meta_pages) * PAGE_SIZE;
    char *next_addr = base;               // where the next block starts
    long remaining  = usable;             // bytes not yet put on any list

    for (int i = NUM_FREE_LISTS - 1; i >= 0; i--) {
        long block_size = (long)PAGE_SIZE << i;     // size of blocks on list i --> 64kb, 32kb, 16kb, 8kb, 4kb
        long count      = remaining / block_size;   // how many fit in what's left (this is how many blocks of size block_size we can fit, thus how many chunks)

        for (long k = 0; k < count; k++) {
            push(i, next_addr);                     // one free block on list i
            next_addr += block_size;                // bc if we are in the 64KB chunk size list (list[5]), after adding one 64KB chunk, the next free block starts at 64KB after the previous one, and so on for the other lists
        }
        remaining -= count * block_size;
    }
}

/*
 * TODO: implement me!
 *
 * Hints:
 *   - given a size, how do we know where to allocate from?
 *   - if we don't have any available chunks, how do we find another one?
 */
void *buddy_obj_alloc(long size) {
    // need to see how many pages we need for size
    long pages_needed = (size + PAGE_SIZE - 1) / PAGE_SIZE; // round up to nearest page
    long block_size = pages_needed * PAGE_SIZE; // size of the block we need to allocate

    // now find the largest chunk that can fit this block size, i.e. find the smallest i such that (PAGE_SIZE << i) >= block_size
    long chunk_size = PAGE_SIZE; // smallest 4KB chunk
    int i = 0;
    while (chunk_size < block_size && i < NUM_FREE_LISTS) {
        chunk_size = chunk_size * 2; // double the chunk size
        i++;
    }
    if (size <= 0 || i >= NUM_FREE_LISTS) {
        return NULL; // no suitable chunk found
    }

    spinlock_lock(&mm_buddy_mutex);

    // if list i is empty, look in bigger lists
    int j = i;
    while (j < NUM_FREE_LISTS && free_list->lists[j] == NULL) {
        j++;
    }
    if (j == NUM_FREE_LISTS) {
        spinlock_unlock(&mm_buddy_mutex);                   // FIX 1: unlock before returning
        return NULL;                                        // no free chunk big enough
    }

    // allocate from the appropriate free list
    // chunk_t *chunk = free_list->lists[j];
    // free_list->lists[j] = chunk->next; // remove from free list
    
    // take a chunk from list j (removes it and returns its node to the pool)
    char *blk = pop(j);

    // if chunk is bigger than needed, split it into smaller chunks and push the remaining onto the appropriate free list
    // keep splitting block in half, until blk is now the correct smallest size
    while (j > i) {
        j--;
        long new_chunk_size = PAGE_SIZE << j;
        char *new_chunk_addr = (char *)blk + new_chunk_size;
        push(j, new_chunk_addr);
    }

    spinlock_unlock(&mm_buddy_mutex);
    return blk;
}

/*
 * TODO: implement me!
 *
 * Hint: this function should handle the inverse cases of the "alloc" function!
 *       if there are cases that need to be handled in that function, what
 *       would the inverse cases look like?
 */
void buddy_obj_free(long size, void *obj) {
    if (obj == NULL || size <= 0) {
        return;
    }

    // need to see how many pages we need for size
    long pages_needed = (size + PAGE_SIZE - 1) / PAGE_SIZE; // round up to nearest page
    long block_size = pages_needed * PAGE_SIZE; // size of the block we need to allocate

    // now find the largest chunk that can fit this block size, i.e. find the smallest i such that (PAGE_SIZE << i) >= block_size
    long chunk_size = PAGE_SIZE; // smallest 4KB chunk
    int i = 0;
    while (chunk_size < block_size && i < NUM_FREE_LISTS) {
        chunk_size = chunk_size * 2; // double the chunk size
        i++;
    }
    if (size <= 0 || i >= NUM_FREE_LISTS) {
        return NULL; // no suitable chunk found
    }

    spinlock_lock(&mm_buddy_mutex);

    char *blk = (char *)obj;

    // keep merging with our buddy while it's free (can't merge past 64 KB)
    while (i < NUM_FREE_LISTS - 1) {

        // find the buddy address to blend with
        long offset     = blk - base;                  // how far this block is from the start of usable memory
        long block_num  = offset / chunk_size;         // which block-sized slot this is: 0, 1, 2, 3, ...

        char *buddy;
        if (block_num % 2 == 0) {
            buddy = blk + chunk_size;                  // even slot: buddy is the block right after
        } else {
            buddy = blk - chunk_size;                  // odd slot: buddy is the block right before
        }

        // need to check if buddy addr is free to merge
        chunk_t *cur = free_list->lists[i];
        while (cur != NULL && cur->addr != buddy){
            cur = cur->next;
        }
        if (cur == NULL) {
            break; // nothing to merge with
        }

        // remove buddy addr from list i, and merge it to front
        cur->addr = free_list->lists[i]->addr; // buddy's node takes front of chunks addresses at this i
        free_list->lists[i]->addr = buddy; // front node becomes buddy so we can free it with pop
        pop(i);

        // if merged block is on lower of two addr
        if (buddy < blk) {
            blk = buddy;
        }

        // now we're one size bigger so try to merge again
        chunk_size = chunk_size * 2;
        i++;
    }  
    
    push(i, blk);                       // put the (possibly merged) block back
    spinlock_unlock(&mm_buddy_mutex);

}

/*
 * TODO: implement me!
 *
 * Hint: this function behaves similar to "obj_alloc" but what happens if
 *       npages is larger than MAX_CHUNK_SIZE?
 */
void *page_alloc_n(int npages) {
    // if the pages require more memory than what are largest chunk (i.e. 64k) can support, then error
    if (npages <= 0 || npages * PAGE_SIZE > MAX_CHUNK_SIZE) {
        return NULL;
    } else {
        return (buddy_obj_alloc((long)npages * PAGE_SIZE)); // want it in bytes
    }
}

/*
 * TODO: implement me!
 *
 * Hint: this function should handle the inverse case of the "alloc" function!
 */
void page_free_n(void *ptr, int npages) {
    if (ptr == NULL || npages <= 0) {
        return;
    } else {
        buddy_obj_free((long)npages * PAGE_SIZE, ptr);
    }
}