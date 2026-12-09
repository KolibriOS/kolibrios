#ifndef _SYS_CDEFS_H_
#define _SYS_CDEFS_H_

/* Linkage of the functions exported by libc.obj. Kept out of <stddef.h>,
   so the libc headers work with the compiler's own <stddef.h>. */

#ifdef _BUILD_LIBC

/* FIXME: Now _FUNC is used in conio only.
          This should be removed after rewriting some apps that use conio
          (because these apps use pointer dereferencing for conio)
*/
#define _FUNC(func) (func)

#define DLLAPI
#else
#define _FUNC(func) (*func) // FIXME: this needed for legacy reason (see above)
#define DLLAPI __attribute__((dllimport))
#endif

#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
#endif

#ifndef __cdecl
#define __cdecl __attribute__((cdecl))
#endif

#endif /* _SYS_CDEFS_H_ */
