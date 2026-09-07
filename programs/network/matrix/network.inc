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


;;============================================================================;;
; build_auth_header ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Builds the "Authorization: Bearer <token>\r\n" header line.                ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = pointer to auth_header_buf (ASCIIZ), or 0 if we have no token   ;;
;;============================================================================;;
build_auth_header:
        cmp      dword [access_token_len], 0
        jne      @f
        xor      eax, eax
        ret

  @@:
        push     esi edi
        mov      esi, str_auth_prefix
        mov      edi, auth_header_buf

.copy_prefix:
        lodsb
        stosb
        test     al, al
        jnz      .copy_prefix
        dec      edi                        ; back up over the NUL just written

        mov      esi, access_token_buf
        mov      ecx, [access_token_len]
        rep      movsb

        mov      ax, 0x0a0d                 ; CRLF terminates the header line
        stosw
        mov      byte [edi], 0

        mov      eax, auth_header_buf
        pop      edi esi
        ret


;;============================================================================;;
; api_post ;//////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a POST request to the configured homeserver.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      esi = pointer to request body bytes (ignored if edx = 0)              ;;
;>      edx = length of request body, in bytes                                ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;<      ebx = byte length of response now in json_buf                         ;;
;;============================================================================;;
api_post:
        call     build_api_url

        invoke   HTTP_post, eax, 0, 0, ecx, content_type_json, edx
        test     eax, eax
        jnz      .connected
        mov      eax, -1
        ret

.connected:
        mov      [http_identifier], eax

        test     edx, edx
        jz       .sent

        invoke   HTTP_send, [http_identifier], esi, edx
        cmp      eax, -1
        jne      .sent

        invoke   HTTP_free, [http_identifier]
        mov      eax, -1
        ret

.sent:
.wait_for_response:
        invoke   HTTP_receive, [http_identifier]
        test     eax, eax
        jnz      .wait_for_response

        mov      ebp, [http_identifier]
        mov      eax, [ebp + http_msg.status]

        mov      ecx, [ebp + http_msg.content_length]
        cmp      ecx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ecx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      esi, [ebp + http_msg.content_ptr]
        mov      edi, json_buf
        push     ecx
        rep      movsb
        pop      ecx

        invoke   HTTP_free, [http_identifier]
        xor      eax, eax
        ret
