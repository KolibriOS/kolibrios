;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                                 ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.         ;;
;; Distributed under terms of the GNU General Public License       ;;
;;                                                                 ;;
;;          GNU GENERAL PUBLIC LICENSE                             ;;
;;             Version 2, June 1991                                ;;
;;                                                                 ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

__DEBUG__       = 1
__DEBUG_LEVEL__ = 1

format binary as ""
use32
        org     0x0

        db      'MENUET01'      ; header
        dd      0x01            ; header version
        dd      START           ; entry point
        dd      IM_END          ; image size
        dd      I_END+0x1000    ; memory required
        dd      I_END+0x1000    ; esp
        dd      0
        dd      0               ; I_Path

include '../../../../macros.inc'
include '../../../../debug-fdo.inc'
include '../../../../proc32.inc'
include '../../../../dll.inc'
include '../../http/http.inc'

virtual at 0
        http_msg http_msg
end virtual

START:
        mcall   68, 11                  ; initialize heap

        DEBUGF  1, " . starting HTTP DELETE example program...\n"

; load libraries
        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .dll_error
        
        DEBUGF  1, " . libraries loaded successfully\n"

; setup request
        DEBUGF  1, " . initiating connection to: %s\n", sz_url
        invoke  HTTP_delete, sz_url, 0, 0, 0
        test    eax, eax
        jz      .request_error
        mov     [identifier], eax

; wait for the server to respond
        DEBUGF  1, " . waiting for server response...\n"

  .wait_for_response:
        invoke  HTTP_receive, [identifier]
        test    eax, eax
        jnz     .wait_for_response

; check the HTTP status code
        mov     ebp, [identifier]
        mov     eax, [ebp + http_msg.status]
        
        DEBUGF  1, " . HTTP status code: %d\n", eax

        cmp     eax, 200                ; 200 OK ?
        jne     .status_error

; success popup
        mov     [notify_struct.msg], sz_success
        mcall   70, notify_struct
        jmp     .cleanup

  .status_error:
        DEBUGF  1, " ! server returned non-200 status.\n"
        mov     [notify_struct.msg], sz_failed
        mcall   70, notify_struct
        jmp     .cleanup

  .dll_error:
        DEBUGF  1, " ! failed to load libraries.\n"
        jmp     exit

  .request_error:
        DEBUGF  1, " ! HTTP_delete initialization failed.\n"

  .cleanup:
        cmp     [identifier], 0
        je      @f
        invoke  HTTP_free, [identifier]
  @@:
        DEBUGF  1, " . exiting program...\n"

exit:
        mcall   -1

;---------------------------------------------------------------------
; Data Area
;---------------------------------------------------------------------
align   4
@IMPORT:

library lib_http,       'http.obj'

import  lib_http, \
        HTTP_delete,    'delete', \
        HTTP_receive,   'receive', \
        HTTP_free,      'free'

include_debug_strings

identifier      dd 0

notify_struct:
        dd 7            ; run application
        dd 0
  .msg  dd 0            ; pointer to message
        dd 0
        dd 0
        db '/sys/@notify', 0

sz_url          db 'http://httpbun.com/delete', 0
sz_success      db '"DELETE request successful!" -S', 0
sz_failed       db '"DELETE request failed!" -N', 0

IM_END:
I_END: