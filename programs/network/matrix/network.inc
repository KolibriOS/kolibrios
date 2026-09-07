;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


include "../../develop/libraries/http/http.inc"

virtual at 0
    http_msg http_msg
end virtual

;;============================================================================;;
; build_api_url ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Concatenates the configured homeserver base URL with a request path.       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ path (e.g. "/_matrix/client/versions")        ;;
;< OUT: eax = pointer to url_buf, containing the full ASCIIZ URL              ;;
;;============================================================================;;
build_api_url:
        push     ebx esi edi
        mov      ebx, eax                  ; save path pointer

        mov      esi, homeserver_url
        mov      edi, url_buf

.copy_base:
        lodsb
        stosb
        test     al, al
        jnz      .copy_base
        dec      edi                       ; back up over the NUL just written

        mov      esi, ebx

.copy_path:
        lodsb
        stosb
        test     al, al
        jnz      .copy_path

        mov      eax, url_buf
        pop      edi esi ebx
        ret
