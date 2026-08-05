#include "vfs.h"
#include "../../lib/lib.h"

static VFile files[MAX_FILES];

void vfs_init(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].used = 0;
        files[i].size = 0;
        files[i].name[0] = '\0';
    }
}

VFile *vfs_find(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used && strcmp(files[i].name, name) == 0)
            return &files[i];
    }
    return 0;
}

VFile *vfs_create(const char *name) {
    if (vfs_find(name)) return 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].used) {
            strncpy(files[i].name, name, MAX_FILENAME - 1);
            files[i].used = 1;
            files[i].size = 0;
            files[i].data[0] = '\0';
            return &files[i];
        }
    }
    return 0;
}

int vfs_write(VFile *f, const char *data, int len) {
    if (len >= MAX_FILE_SIZE) len = MAX_FILE_SIZE - 1;
    for (int i = 0; i < len; i++) f->data[i] = data[i];
    f->data[len] = '\0';
    f->size = len;
    return len;
}

void vfs_delete(const char *name) {
    VFile *f = vfs_find(name);
    if (f) {
        f->used = 0;
        f->size = 0;
        f->name[0] = '\0';
    }
}

void vfs_list(void (*print)(const char *)) {
    print("FILES:\n");
    int found = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) {
            print("  ");
            print(files[i].name);
            print(" (");
            char sz[10];
            itoa(files[i].size, sz);
            print(sz);
            print(" B)\n");
            found = 1;
        }
    }
    if (!found) print("  (empty)\n");
}

/* Return the first file name that starts with 'prefix', or NULL. */
const char *vfs_first_match(const char *prefix) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) {
            int j;
            for (j = 0; prefix[j] != '\0'; j++)
                if (files[i].name[j] != prefix[j])
                    break;
            if (prefix[j] == '\0')
                return files[i].name;
        }
    }
    return 0;
}
