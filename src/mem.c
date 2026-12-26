/*
 * Freestanding libc basics.
 *
 * The game links with -nostdlib, but GCC may still emit calls to
 * memcpy/memset for struct copies and block initialization (struct
 * assignment in C counts as a block copy), so tiny implementations live
 * here. The host test builds compile src/main.c directly against the real
 * libc and never see this file.
 */

void *memcpy(void *dst, const void *src, unsigned int n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (n >= 4 && (((unsigned long)d ^ (unsigned long)s) & 3u) == 0) {
        while (((unsigned long)d & 3u) && n) {
            *d++ = *s++;
            n--;
        }
        unsigned int *dw = (unsigned int *)d;
        const unsigned int *sw = (const unsigned int *)s;
        while (n >= 16) {
            dw[0] = sw[0];
            dw[1] = sw[1];
            dw[2] = sw[2];
            dw[3] = sw[3];
            dw += 4;
            sw += 4;
            n -= 16;
        }
        while (n >= 4) {
            *dw++ = *sw++;
            n -= 4;
        }
        d = (unsigned char *)dw;
        s = (const unsigned char *)sw;
    } else if (n >= 2 && (((unsigned long)d ^ (unsigned long)s) & 1u) == 0) {
        if ((unsigned long)d & 1u) {
            *d++ = *s++;
            n--;
        }
        unsigned short *dh = (unsigned short *)d;
        const unsigned short *sh = (const unsigned short *)s;
        while (n >= 2) {
            *dh++ = *sh++;
            n -= 2;
        }
        d = (unsigned char *)dh;
        s = (const unsigned char *)sh;
    }
    while (n--)
        *d++ = *s++;
    return dst;
}

void *memset(void *dst, int value, unsigned int n)
{
    unsigned char *d = dst;
    unsigned char v = (unsigned char)value;
    if (n >= 4) {
        while (((unsigned long)d & 3u) && n) {
            *d++ = v;
            n--;
        }
        unsigned int w = (unsigned int)v * 0x01010101u;
        unsigned int *dw = (unsigned int *)d;
        while (n >= 16) {
            dw[0] = w;
            dw[1] = w;
            dw[2] = w;
            dw[3] = w;
            dw += 4;
            n -= 16;
        }
        while (n >= 4) {
            *dw++ = w;
            n -= 4;
        }
        d = (unsigned char *)dw;
    }
    while (n--)
        *d++ = v;
    return dst;
}

void *memmove(void *dst, const void *src, unsigned int n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || !n) return dst;
    if (d < s || d >= s + n) return memcpy(dst, src, n);
    d += n;
    s += n;
    if (n >= 4 && (((unsigned long)d ^ (unsigned long)s) & 3u) == 0) {
        while (((unsigned long)d & 3u) && n) {
            *--d = *--s;
            n--;
        }
        unsigned int *dw = (unsigned int *)d;
        const unsigned int *sw = (const unsigned int *)s;
        while (n >= 16) {
            dw -= 4;
            sw -= 4;
            dw[3] = sw[3];
            dw[2] = sw[2];
            dw[1] = sw[1];
            dw[0] = sw[0];
            n -= 16;
        }
        while (n >= 4) {
            *--dw = *--sw;
            n -= 4;
        }
        d = (unsigned char *)dw;
        s = (const unsigned char *)sw;
    }
    while (n--)
        *--d = *--s;
    return dst;
}
