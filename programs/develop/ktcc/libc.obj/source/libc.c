#include <setjmp.h>

#include "libtcc1/libtcc1.c"
#include "ctype/is.c"
#include "ctype/tolower.c"
#include "ctype/toupper.c"

#include "sys/closedir.c"
#include "sys/dir.c"
#include "sys/opendir.c"
#include "sys/readdir.c"
#include "sys/rewinddir.c"
#include "sys/seekdir.c"
#include "sys/socket.c"
#include "sys/telldir.c"
#include "sys/conio.c"

#include "stdio/clearerr.c"
#include "stdio/conio.c"
#include "stdio/debug_printf.c"
#include "stdio/fclose.c"
#include "stdio/feof.c"
#include "stdio/ferror.c"
#include "stdio/fflush.c"
#include "stdio/fgetc.c"
#include "stdio/fgetpos.c"
#include "stdio/fgets.c"
#include "stdio/fopen.c"
#include "stdio/format_print.c"
#include "stdio/fprintf.c"
#include "stdio/fputc.c"
#include "stdio/fputs.c"
#include "stdio/fread.c"
#include "stdio/freopen.c"
#include "stdio/fscanf.c"
#include "stdio/fseek.c"
#include "stdio/fsetpos.c"
#include "stdio/ftell.c"
#include "stdio/fwrite.c"
#include "stdio/getchar.c"
#include "stdio/gets.c"
#include "stdio/perror.c"
#include "stdio/printf.c"
#include "stdio/puts.c"
#include "stdio/remove.c"
#include "stdio/rename.c"
#include "stdio/rewind.c"
#include "stdio/scanf.c"
#include "stdio/setbuf.c"
#include "stdio/setvbuf.c"
#include "stdio/snprintf.c"
#include "stdio/sprintf.c"
#include "stdio/sscanf.c"
#include "stdio/strntoumax.c"
#include "stdio/tmpfile.c"
#include "stdio/tmpnam.c"
#include "stdio/ungetc.c"
#include "stdio/vfprintf.c"
#include "stdio/vprintf.c"
#include "stdio/vsnprintf.c"
/* strntold() is used by vsscanf() below; include its definition first */
#include "stdlib/strntold.c"
#include "stdio/vsscanf.c"
#include "stdio/fclose_r.c"
#include "stdio/fopen_r.c"
#include "stdio/stdin.c"

#include "string/memccpy.c"
#include "string/memchr.c"
#include "string/memcmp.c"
#include "string/memcpy.c"
#include "string/strcat.c"
#include "string/strchr.c"
#include "string/strcmp.c"
#include "string/strcoll.c"
#include "string/strcpy.c"
#include "string/strcspn.c"
#include "string/strdup.c"
#include "string/strerror.c"
#include "string/strlen.c"
#include "string/strnlen.c"
#include "string/strncat.c"
#include "string/strncmp.c"
#include "string/strncpy.c"
#include "string/strpbrk.c"
#include "string/strrchr.c"
#include "string/strrev.c"
#include "string/strspn.c"
#include "string/strstr.c"
#include "string/strtok.c"
#include "string/strxfrm.c"
#include "stdlib/abs.c"
#include "stdlib/assert.c"
#include "stdlib/atof.c"
#include "stdlib/atoi.c"
#include "stdlib/atol.c"
#include "stdlib/atoll.c"
#include "stdlib/calloc.c"
#include "stdlib/exit.c"
#include "stdlib/_exit.c"
#include "stdlib/atexit.c"
#include "stdlib/abort.c"
#include "stdlib/free.c"
#include "stdlib/itoa.c"
#include "stdlib/labs.c"
#include "stdlib/llabs.c"
#include "stdlib/malloc.c"
#include "stdlib/qsort.c"
#include "stdlib/rand.c"
#include "stdlib/realloc.c"
#include "stdlib/strtod.c"
#include "stdlib/strtof.c"
#include "stdlib/strtold.c"
#include "stdlib/strtol.c"

#include "math/acosh.c"
#include "math/asinh.c"
#include "math/atanh.c"
#include "math/cosh.c"
#include "math/frexp.c"
#include "math/hypot.c"
#include "math/ldexp.c"
#include "math/round.c"
#include "math/sinh.c"
#include "math/tanh.c"

#include "time/clock.c"
#include "time/asctime.c"
#include "time/difftime.c"
#include "time/localtime.c"
#include "time/mktime.c"
#include "time/time.c"
#include "time/strftime.c"

#include "misc/basename.c"
#include "misc/dirname.c"

#include "../../lib/libshell/shell_cls.c"
#include "../../lib/libshell/shell_exit.c"
#include "../../lib/libshell/shell_get_pid.c"
#include "../../lib/libshell/shell_getc.c"
#include "../../lib/libshell/shell_gets.c"
#include "../../lib/libshell/shell_init.c"
#include "../../lib/libshell/shell_ping.c"
#include "../../lib/libshell/shell_printf.c"
#include "../../lib/libshell/shell_putc.c"
#include "../../lib/libshell/shell_puts.c"
#include "../../lib/libshell/shell_write_string.c"

#include "sys/mutex.h"

void __libc_init_all_mutexes(void)
{
    size_t count = __stop_mutex_init_array - __start_mutex_init_array;

    if (count == 0) {
        _ksys_debug_puts("no mutexs to init");
        _ksys_exit();
    }

    for (size_t i = 0; i < count; i++) {
        __libc_mutex_t* mutex = (__libc_mutex_t*)__start_mutex_init_array[i];

        __libc_mutex_init(mutex);
    }
}

int lib_init()
{
    __libc_init_all_mutexes();
    return 0;
}

ksys_dll_t EXPORTS[] = {
    { "lib_init", &lib_init },
    { "clearerr", &clearerr },
    { "debug_printf", &debug_printf },
    { "fclose", &fclose },
    { "feof", &feof },
    { "ferror", &ferror },
    { "fflush", &fflush },
    { "fgetc", &fgetc },
    { "fgetpos", &fgetpos },
    { "fgets", &fgets },
    { "fopen", &fopen },
    { "fprintf", &fprintf },
    { "fputc", &fputc },
    { "fputs", &fputs },
    { "fread", &fread },
    { "freopen", &freopen },
    { "fscanf", &fscanf },
    { "fseek", &fseek },
    { "fsetpos", &fsetpos },
    { "ftell", &ftell },
    { "fwrite", &fwrite },
    { "getchar", &getchar },
    { "gets", &gets },
    { "perror", &perror },
    { "printf", &printf },
    { "puts", &puts },
    { "remove", &remove },
    { "rename", &rename },
    { "rewind", &rewind },
    { "scanf", &scanf },
    { "setbuf", &setbuf },
    { "setvbuf", &setvbuf },
    { "snprintf", &snprintf },
    { "sprintf", &sprintf },
    { "sscanf", &sscanf },
    { "tmpfile", &tmpfile },
    { "tmpnam", &tmpnam },
    { "vfscanf", &vfscanf },
    { "vfprintf", &vfprintf },
    { "vprintf", &vprintf },
    { "vfscanf", &vfscanf },
    { "vsprintf", &vsprintf },
    { "vsnprintf", &vsnprintf },
    { "vsscanf", &vsscanf },
    { "ungetc", &ungetc },
    { "abs", &abs },
    { "atoi", &atoi },
    { "atol", &atol },
    { "atoll", &atoll },
    { "atof", &atof },
    { "calloc", &calloc },
    { "exit", &exit },
    { "_exit", &_exit },
    { "atexit", &atexit },
    { "abort", &abort },
    { "free", &free },
    { "itoa", &itoa },
    { "labs", &labs },
    { "llabs", &llabs },
    { "malloc", &malloc },
    { "realloc", &realloc },
    { "strtol", &strtol },
    { "srand", &srand },
    { "rand", &rand },
    { "qsort", &qsort },
    { "strtod", &strtod },
    { "strtof", &strtof },
    { "strtold", &strtold },
    { "__assert_fail", &__assert_fail },
    { "memccpy", &memccpy },
    { "memchr", &memchr },
    { "memcmp", &memcmp },
    { "memcpy", &memcpy },
    { "memmove", &memmove },
    { "memset", &memset },
    { "strncat", &strncat },
    { "strchr", &strchr },
    { "strcat", &strcat },
    { "strcmp", &strcmp },
    { "strcoll", &strcoll },
    { "strcpy", &strcpy },
    { "strcspn", &strcspn },
    { "strdup", &strdup },
    { "strerror", &strerror },
    { "strlen", &strlen },
    { "strnlen", &strnlen },
    { "strncat", &strncat },
    { "strncmp", &strncmp },
    { "strncpy", &strncpy },
    { "strrchr", &strrchr },
    { "strrev", &strrev },
    { "strspn", &strspn },
    { "strstr", &strstr },
    { "strtok", &strtok },
    { "strtok_r", &strtok_r },
    { "strxfrm", &strxfrm },
    { "strpbrk", &strpbrk },
    { "__errno", &__errno },
    { "closedir", &closedir },
    { "opendir", &opendir },
    { "readdir", &readdir },
    { "rewinddir", &rewinddir },
    { "seekdir", &seekdir },
    { "telldir", &telldir },
    { "getcwd", &getcwd },
    { "mkdir", &mkdir },
    { "rmdir", &rmdir },
    { "setcwd", &setcwd },
    { "getcwd", &getcwd },
    { "socket", &socket },
    { "close", &close },
    { "bind", &bind },
    { "listen", &listen },
    { "connect", &connect },
    { "accept", &accept },
    { "send", &send },
    { "recv", &recv },
    { "setsockopt", &setsockopt },
    { "socketpair", &socketpair },
    { "acosh", &acosh },
    { "asinh", &asinh },
    { "atanh", &atanh },
    { "frexp", &frexp },
    { "hypot", &hypot },
    { "ldexp", &ldexp },
    { "cosh", &cosh },
    { "sinh", &sinh },
    { "tanh", &tanh },
    { "acos", &acos },
    { "asin", &asin },
    { "atan", &atan },
    { "atan2", &atan2 },
    { "ceil", &ceil },
    { "cos", &cos },
    { "sin", &sin },
    { "tan", &tan },
    { "sqrt", &sqrt },
    { "exp", &exp },
    { "fabs", &fabs },
    { "floor", &floor },
    { "fmod", &fmod },
    { "log", &log },
    { "log2", &log2 },
    { "log10", &log10 },
    { "round", &round },
    { "modf", &modf },
    { "modfl", &modfl },
    { "pow", &pow },
    { "pow2", &pow2 },
    { "pow10", &pow10 },
    { "longjmp", &longjmp },
    { "setjmp", &setjmp },
    { "__is", &__is },
    { "tolower", &tolower },
    { "toupper", &toupper },
    { "con_set_title", &con_set_title },
    { "con_init", &con_init },
    { "con_init_opt", &con_init_opt },
    { "con_write_asciiz", &con_write_asciiz },
    { "con_write_string", &con_write_string },
    { "con_printf", &con_printf },
    { "con_exit", &con_exit },
    { "con_get_flags", &con_get_flags },
    { "con_set_flags", &con_set_flags },
    { "con_kbhit", &con_kbhit },
    { "con_getch", &con_getch },
    { "con_getch2", &con_getch2 },
    { "con_gets", &con_gets },
    { "con_gets2", &con_gets2 },
    { "con_get_font_height", &con_get_font_height },
    { "con_get_cursor_height", &con_get_cursor_height },
    { "con_set_cursor_height", &con_set_cursor_height },
    { "con_cls", &con_cls },
    { "con_get_cursor_pos", &con_get_cursor_pos },
    { "con_set_cursor_pos", &con_set_cursor_pos },
    { "clock", &clock },
    { "mktime", &mktime },
    { "time", &time },
    { "localtime", &localtime },
    { "asctime", &asctime },
    { "difftime", &difftime },
    { "strftime", &strftime },
    { "basename", &basename },
    { "dirname", &dirname },
    NULL
};
