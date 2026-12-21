/*
 * Copyright (C) 2026 KolibriOS Team
 * Adapted for KolibriOS
 * Based on uClibc (libc/string/i386/strnlen.c):
 * Copyright (C) 2000-2005 Erik Andersen andersen@uclibc.org
 * Originally licensed under the LGPL v2.1.
 * Original implementation:
 * NO Copyright (C) 1991, 1992 Linus Torvalds,
 * consider these trivial functions to be PD.
 * This file is distributed as part of KolibriOS under the terms
 * of the GNU General Public License v2 (GPLv2), pursuant to Section 3
 * of the LGPL v2.1. See the file COPYING for details.
 */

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
