#include "lib.h"

int strlen(const char *s) {
    int i = 0;
    while (s[i]) i++;
    return i;
}

int strcmp(const char *a, const char *b) {
    for (int i = 0; ; i++) {
        if (a[i] != b[i]) return 1;
        if (a[i] == '\0') return 0;
    }
}

int strncmp(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return 1;
        if (a[i] == '\0') return 0;
    }
    return 0;
}

void strcpy(char *dst, const char *src) {
    while (*src) *dst++ = *src++;
    *dst = '\0';
}

void strncpy(char *dst, const char *src, int n) {
    int i;
    for (i = 0; i < n && src[i]; i++) dst[i] = src[i];
    for (; i < n; i++) dst[i] = '\0';
}

int isspace(char c) {
    return (c == ' ' || c == '\t');
}

const char *skip_spaces(const char *p) {
    while (*p && isspace(*p)) p++;
    return p;
}

int word_len(const char *p) {
    int len = 0;
    while (p[len] && !isspace(p[len])) len++;
    return len;
}

int itoa(int num, char *buf) {
    int i = 0;
    if (num == 0) { buf[i++] = '0'; buf[i] = '\0'; return i; }
    int neg = 0;
    if (num < 0) { neg = 1; num = -num; }
    char tmp[12]; int j = 0;
    while (num) { tmp[j++] = '0' + (num % 10); num /= 10; }
    if (neg) buf[i++] = '-';
    while (j) buf[i++] = tmp[--j];
    buf[i] = '\0';
    return i;
}

void strcat(char *dst, const char *src) {
    while (*dst) dst++;
    while (*src) *dst++ = *src++;
    *dst = '\0';
}

int sprintf(char *buf, const char *fmt, ...) {
    /* Very simple sprintf implementation for basic %s and %c */
    int len = 0;
    const char *p = fmt;
    void *arg = (void *)&fmt + 4;  /* First argument after fmt */
    
    while (*p) {
        if (*p == '%') {
            p++;
            if (*p == 's') {
                char *str = *(char **)arg;
                arg += 4;
                while (*str) buf[len++] = *str++;
            } else if (*p == 'c') {
                int c = *(int *)arg;
                arg += 4;
                buf[len++] = (char)c;
            } else if (*p == 'd') {
                int num = *(int *)arg;
                arg += 4;
                char numbuf[12];
                int numlen = itoa(num, numbuf);
                for (int i = 0; i < numlen; i++) buf[len++] = numbuf[i];
            }
        } else {
            buf[len++] = *p;
        }
        p++;
    }
    buf[len] = '\0';
    return len;
}

static unsigned int _seed = 1;
void srand(unsigned int seed) { _seed = seed; }
int rand_int(int max) {
    _seed = _seed * 1103515245 + 12345;
    return (_seed / 65536) % max;
}
