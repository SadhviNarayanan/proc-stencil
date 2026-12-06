#include <stdio.h>
#include <string.h>

#include "svfs.h"
#include "mobj.h"
#include "dirent.h"
#include "buddy_allocator.h"
#include "sys/disk/disk.h"

#define MAX_BYTES (64 * 1024)
#define HOST_FILE "../os_shell/shell-stencil/bin/shell"

// from: objdump -d bin/shell | grep "<main>:"
#define MAIN_ADDR 0x1985
// -no-pie binaries start at 0x400000, so main is at byte MAIN_ADDR - LOAD_BASE
#define LOAD_BASE 0x0

// A lot of this code is pulled directly from my file system test function (test-fs.c)
static vnode_t *mount_fs(void) {
    static int have_mem = 0;
    if (!have_mem) { mem_init(); have_mem = 1; } // mem_init mallocs every call
    buddy_init();
    svfs_init();
    return vfs_root_fs.fs_root;
}

static int test_host_to_fs(void) {
    // store the shell binary into the data array
    char data[MAX_BYTES];
    FILE *in = fopen(HOST_FILE, "rb");
    if (in == NULL) { printf("host->fs: could not open %s\n", HOST_FILE); return 1; }
    long count = (long) fread(data, 1, sizeof(data), in);
    fclose(in);

    // mount the fs
    vnode_t *root = mount_fs();
    if (root == NULL) { printf("host->fs: could not mount\n"); return 1; }

    // create the shell file in root directory
    vnode_t *file;
    if (root->vn_ops->mknod(root, "shell", strlen("shell"), &file) != 0) {
        printf("host->fs: could not create /shell\n");
        return 1;
    }

    // write the shell binary into the file
    if (file->vn_ops->write(file, 0, data, count) != 0) {
        printf("host->fs: could not write /shell\n");
        return 1;
    }
    // send to disk
    mobj_flush(&file->vn_mobj);

    printf("host->fs: copied %ld bytes from %s into /shell\n", count, HOST_FILE);
    return 0;
}

static int test_fs_to_host(void) {
    char expected[MAX_BYTES];
    FILE *in = fopen(HOST_FILE, "rb");
    if (in == NULL) { printf("fs->host: could not open %s\n", HOST_FILE); return 1; }
    long want = (long) fread(expected, 1, sizeof(expected), in);
    fclose(in);

    // mount fs
    vnode_t *root = mount_fs();
    if (root == NULL) { printf("fs->host: could not mount\n"); return 1; }

    // open the shell file in root directory
    vnode_t *file;
    if (root->vn_ops->lookup(root, "shell", strlen("shell"), &file) != 0) {
        printf("fs->host: could not find /shell\n");
        return 1;
    }

    // read the whole file into memory
    char data[MAX_BYTES];
    long count = file->vn_len;
    if (file->vn_ops->read(file, 0, data, count) != 0) {
        printf("fs->host: could not read /shell\n");
        return 1;
    }

    // check that the file matches the original shell binary
    if (count != want || memcmp(data, expected, count) != 0) {
        printf("fs->host: /shell does not match the original %s\n", HOST_FILE);
        return 1;
    }

    printf("fs->host: /shell matches %s (%ld bytes)\n", HOST_FILE, count);
    return 0;
}

static int test_main_on_disk(void) {
    // mount/create space for fs
    vnode_t *root = mount_fs();
    if (root == NULL) { printf("main: could not mount\n"); return 1; }

    // open the shell directory into the vnode/inode
    vnode_t *file;
    if (namev_open(root, "/shell", &file) != 0) {
        printf("main: could not open /shell by path\n");
        return 1;
    }

    // read the whole file into memory
    char data[MAX_BYTES];
    if (file->vn_ops->read(file, 0, data, file->vn_len) != 0) {
        printf("main: could not read /shell\n");
        return 1;
    }

    // find mains position in file
    long offset = MAIN_ADDR - LOAD_BASE;
    if (offset < 0 || offset >= file->vn_len) {
        printf("main: 0x%x is not inside /shell\n", MAIN_ADDR);
        return 1;
    }

    // the vnode is the first field of an svfs_node, so this gives the inode
    // turn main position into a block number and offset within that block, then read the block from disk and check that it matches the file's data
    svfs_node_t *node = (svfs_node_t *) file;
    long file_block = offset / SV_BLOCK_SIZE;
    long block_offset = offset % SV_BLOCK_SIZE;
    long disk_block = node->inode.svi_direct_blocks[file_block];

    char block[SV_BLOCK_SIZE];
    read_disk_block(disk_block, block);
    if (memcmp(block + block_offset, data + offset, 4) != 0) {
        printf("main: disk block %ld does not match /shell\n", disk_block);
        return 1;
    }

    printf("main: 0x%x is byte %ld of /shell = disk block %ld, offset %ld\n",
           MAIN_ADDR, offset, disk_block, block_offset);
    return 0;
}

int main(void) {
    int failed = 0;
    failed += test_host_to_fs();
    failed += test_fs_to_host();
    failed += test_main_on_disk();

    if (failed == 0)
        printf("\nshell loaded onto the disk\n");
    else
        printf("\n%d test(s) failed\n", failed);
    return failed != 0;
}