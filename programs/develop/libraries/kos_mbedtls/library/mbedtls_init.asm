format coff
use32                                   ; Tell compiler to use 32 bit instructions

;section '.export'

section '.text' 

include '../../../../proc32.inc'
include '../../../../macros.inc'
include '../../../../debug-fdo.inc'
include '../../../../dll.inc'


public mbedtls_init
;;; Returns 0 on success. -1 on failure.

mbedtls_init:
        pushad
        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .error

; Initialize errno
        mov     eax, [errno_addr]
        mov     [__errno], eax

        popad
        mov     eax, 0
        ret

.error:
        popad
        mov     eax, -1
        ret

section '.data'

align 4
__errno                 dd 0

align 4
@IMPORT:
library libc, 'libc.obj', networklib, 'network.obj'
import  libc, \
        memcmp,         'memcmp',             \
        printf,         'printf',             \
        free,           'free',               \
        strlen,         'strlen',             \
        _strcmp,        'strcmp',             \
        strstr,         'strstr',             \
        rand,           'rand',               \
        vsnprintf,      'vsnprintf',          \
        socket,         'socket',             \
        connect,        'connect',            \
        close,          'close',              \
        recv,           'recv',               \
        send,           'send',               \
        time,           'time',               \
        strncmp,        'strncmp',            \
        strncpy,        'strncpy',            \
        calloc,         'calloc' ,            \
        snprintf,       'snprintf',           \
        fopen,          'fopen',              \
        fclose,         'fclose',             \
        fread,          'fread',              \
        setbuf,         'setbuf',             \
        strchr,         'strchr',             \
        errno_addr,     '__errno'

import networklib, \
        inet_addr,      'inet_addr',          \
        inet_ntoa,      'inet_ntoa',          \
        getaddrinfo,    'getaddrinfo',        \
        freeaddrinfo,   'freeaddrinfo'

; Most aliases below was changed for compatible to latest version tcc and the libc.obj headers 	
public inet_addr
public inet_ntoa
public getaddrinfo      as '__imp_getaddrinfo@16'
public freeaddrinfo     as '__imp_freeaddrinfo@4'

public __errno
public rand             as '__imp_rand'
public memcmp           as '__imp_memcmp'
public printf           as '__imp_printf'
public calloc           as '__imp_calloc'
public free             as '__imp_free'
public strlen           as '__imp_strlen'
public _strcmp          as '__imp_strcmp'
public strstr           as '__imp_strstr'
public vsnprintf        as '__imp_vsnprintf'
public socket           as '__imp_socket'
public connect          as '__imp_connect'
public close            as '__imp_close'
public recv             as '__imp_recv'
public send             as '__imp_send'
public time             as '__imp_time'
public strncmp          as '__imp_strncmp'
public strncpy          as '__imp_strncpy'
public snprintf         as '__imp_snprintf'
public fopen            as '__imp_fopen'
public fclose           as '__imp_fclose'
public fread            as '__imp_fread'
public setbuf           as '__imp_setbuf'
public strchr           as '__imp_strchr'
public errno_addr       as '__imp_errno_addr'
