#include <string.h>

size_t strnlen(const char *s, size_t count)
{
    int edx;
    int eax;
    __asm__ __volatile__(
        "	leal	-1(%%ecx), %%eax\n"
        "1:	incl	%%eax\n"
        "	decl	%%edx\n"
        "	jz	3f\n"
        "	cmpb	$0, (%%eax)\n"
        "	jnz	1b\n"
        "3:	subl	%%ecx, %%eax"
        : "=a"(eax), "=&d"(edx)
        : "c"(s), "1"(count + 1));
    return eax;
}
