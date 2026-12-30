#include <windows.h>
#include <string.h>
#include <stdlib.h>

#pragma function(memcpy, strcpy)
#ifdef ARM
#pragma function(memset, memcmp, strlen, strcmp, strcat)
#endif

void *malloc(size_t n)
{
	return HeapAlloc(GetProcessHeap(), 0, n);
}

void free(void *p)
{
	if (p) HeapFree(GetProcessHeap(), 0, p);
}

void *memcpy(void *dst, const void *src, size_t n)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	while (n--) *d++ = *s++;
	return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	if (d < s) return memcpy(dst, src, n);
	while (n) {
		--n;
		d[n] = s[n];
	}
	return dst;
}

void *memset(void *dst, int c, size_t n)
{
	unsigned char *d = dst;
	while (n--) *d++ = (unsigned char)c;
	return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *s = a, *t = b;
	while (n--) {
		if (*s != *t) return *s - *t;
		s++;
		t++;
	}
	return 0;
}

size_t strlen(const char *s)
{
	const char *p = s;
	while (*p) p++;
	return p - s;
}

int strncmp(const char *s, const char *t, size_t n)
{
	while (n--) {
		if (*s != *t) return (unsigned char)*s - (unsigned char)*t;
		if (!*s) break;
		t++;
		s++;
	}
	return 0;
}

int strcmp(const char *s, const char *t)
{
	return strncmp(s, t, (size_t)-1);
}

char *strcpy(char *dst, const char *src)
{
	return memcpy(dst, src, strlen(src) + 1);
}

char *strcat(char *dst, const char *src)
{
	strcpy(dst + strlen(dst), src);
	return dst;
}
