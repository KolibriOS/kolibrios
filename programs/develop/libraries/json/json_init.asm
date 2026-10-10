format coff
use32

section '.text'

include '../../../proc32.inc'
include '../../../macros.inc'
include '../../../dll.inc'


public json_init

json_init:
        pushad
        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .error

        popad
        mov eax, 0
        ret

.error:
        popad
        mov eax, -1
        ret

section '.data'

align 4
@IMPORT:
library libc, 'libc.obj'
import  libc, \
        free,             'free',       \
        calloc,           'calloc',     \
        malloc,           'malloc',     \
        sprintf,          'sprintf',    \
        strcpy,           'strcpy',     \
        pow,              'pow',        \
        __is,             '__is'

public free     as '__imp_free'
public calloc   as '__imp_calloc'
public malloc   as '__imp_malloc'
public sprintf  as '__imp_sprintf'
public strcpy   as '__imp_strcpy'
public pow      as '__imp_pow'
public __is     as '__is'