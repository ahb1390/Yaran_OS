#ifndef LIB_H
#define LIB_H

int strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, int n);
void strcpy(char *dst, const char *src);
void strncpy(char *dst, const char *src, int n);
void strcat(char *dst, const char *src);
int isspace(char c);
const char *skip_spaces(const char *p);
int word_len(const char *p);
int itoa(int num, char *buf);
int sprintf(char *buf, const char *fmt, ...);
void srand(unsigned int seed);
int rand_int(int max);

#endif
