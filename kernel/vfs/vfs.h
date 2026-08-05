#ifndef VFS_H
#define VFS_H

#define MAX_FILES 16
#define MAX_FILENAME 32
#define MAX_FILE_SIZE 1024

typedef struct {
    char name[MAX_FILENAME];
    char data[MAX_FILE_SIZE];
    int size;
    int used;
} VFile;

void vfs_init(void);
VFile *vfs_find(const char *name);
VFile *vfs_create(const char *name);
int vfs_write(VFile *f, const char *data, int len);
void vfs_delete(const char *name);
void vfs_list(void (*print)(const char *));
const char *vfs_first_match(const char *prefix);

#endif
