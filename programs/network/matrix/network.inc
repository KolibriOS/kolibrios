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

RESPONSE_SIZE_SYNC                      equ 16 * 1024 * 1024
RESPONSE_SIZE_SEND                      equ 16 * 1024
RESPONSE_SIZE_PAG                       equ 8 * 1024 * 1024     ; fits 30 events of the maximum size
BUFFER_RELEASE_MIN                      equ 1024 * 1024         ; arena use that makes a context give its memory back

; api_get/api_post/api_put result codes
API_OK                                  equ 0
API_ERR                                 equ -1
API_ERR_TOO_LARGE                       equ -2      ; response does not fit the buffer

CTX_PATH_SIZE                           equ 2560    ; fits a room ID and a 511-char token, escaped
CTX_BODY_SIZE                           equ 8192
SEND_BODY_TAIL                          equ 1024    ; JSON around a message's content and after it

HTTP_OK                                 equ 200
HTTP_UNAUTHORIZED                       equ 401
HTTP_NOT_FOUND                          equ 404


;;============================================================================;;
; json_arena ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Bump allocator used by json_mem_alloc. One instance per network_context,   ;;
;? so concurrent parses on different threads never share                      ;;
;? allocation state.                                                          ;;
;;----------------------------------------------------------------------------;;
;? Lifetime: allocated once (json_arena_init), reused for every parse, freed  ;;
;? implicitly when the process exits.                                         ;;
;;============================================================================;;
struct json_arena
        ar_cur          dd ?            ; next free byte
        ar_base         dd ?            ; start of block
        ar_end          dd ?            ; one past the last usable byte
        ar_full         dd ?            ; 1 if an allocation failed since the last reset
ends



;;============================================================================;;
; network_context ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Per-operation buffers and HTTP state.                                      ;;
;;============================================================================;;
struct network_context
        ctx_http_id             dd ?
        ctx_http_status         dd ?            ; status of the last complete response, else 0
        ctx_response_ptr        dd ?
        ctx_response_size       dd ?
        ctx_url                 rb 512 + CTX_PATH_SIZE  ; homeserver_url + ctx_path
        ctx_auth                rb 1024
        ctx_path                rb CTX_PATH_SIZE
        ctx_body                rb CTX_BODY_SIZE
        ctx_event_id            rb EVENT_ID_MAX_LEN
        ctx_scratch             rb EVENT_ID_MAX_LEN
        ctx_arena               json_arena
        ctx_json_settings       json_settings
ends

;;============================================================================;;
; api_locals ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Local variables for the API functions.                                     ;;
;;============================================================================;;
struct api_locals
        resp_len        dd ?
        path            dd ?
        add_header      dd ?
        body_ptr        dd ?
        body_len        dd ?
        reused          dd ?            ; 1 while trying a kept-alive connection
ends


;;============================================================================;;
; alloc_response_buffer ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Allocates a response buffer for a context and stores the pointer and size. ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = network_context*                                                ;;
;>      ecx = size in bytes                                                   ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;? Clobbers eax. Preserves all other registers.                               ;;
;;============================================================================;;
alloc_response_buffer:
        push     ebx ecx
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        pop      ecx ebx
        test     eax, eax
        jz       .fail

        mov      [ebx + network_context.ctx_response_ptr], eax
        mov      [ebx + network_context.ctx_response_size], ecx
        xor      eax, eax
        ret

.fail:
        mov      eax, -1
        ret


;;============================================================================;;
; parse_response ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Parses the JSON in a context's response buffer into its arena. Bytes that  ;;
;? are not valid UTF-8 become '?' first.                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = network_context*                                                ;;
;>      ebx = length of the response                                          ;;
;< OUT: eax = json_value* (root), or 0 if it is not valid or does not fit     ;;
;<            the arena (ar_full = 1)                                         ;;
;;============================================================================;;
parse_response:
        push     ebx ecx edx esi
        mov      esi, [ebp + network_context.ctx_response_ptr]
        cmp      ebx, [ebp + network_context.ctx_response_size]
        jb       @f
        mov      ebx, [ebp + network_context.ctx_response_size]
        dec      ebx

  @@:
        mov      byte [esi + ebx], 0
        mov      ecx, ebx
        call     utf8_repair
        test     eax, eax
        jz       .parse
        DEBUGF   1, " . replaced %d bytes of invalid UTF-8\n", eax

.parse:
        mov      eax, ebp
        call     json_arena_reset
        lea      eax, [ebp + network_context.ctx_json_settings]
        cinvoke  json_parse_ex, eax, esi, ebx, 0
        test     eax, eax
        jnz      .done
        cmp      dword [ebp + network_context.ctx_arena + json_arena.ar_full], 0
        jne      .done

; json.obj rejects half a surrogate pair: repair them and parse again
        mov      ecx, ebx
        call     json_repair_surrogates
        test     eax, eax
        jz       .done
        DEBUGF   1, " . replaced %d lone surrogates in the JSON\n", eax
        jmp      .parse

.done:
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; build_api_url ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Concatenates the configured homeserver base URL with a request path.       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ path                                          ;;
;>      ebp = network_context*                                                ;;
;< OUT: eax = pointer to context URL buffer                                   ;;
;;============================================================================;;
build_api_url:
        push     ebx esi edi
        mov      ebx, eax                  ; save path pointer

        mov      esi, homeserver_url
        lea      edi, [ebp + network_context.ctx_url]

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

        lea      eax, [ebp + network_context.ctx_url]
        pop      edi esi ebx
        ret


;;============================================================================;;
; build_auth_header ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Builds the "Authorization: Bearer <token>\r\n" header line.                ;;
;? Clobbers ecx.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = network_context*                                                ;;
;< OUT: eax = pointer to context auth header, or 0 if no token                ;;
;;============================================================================;;
build_auth_header:
        cmp      dword [access_token_len], 0
        jne      @f
        xor      eax, eax
        ret

  @@:
        push     esi edi
        mov      esi, str_auth_prefix
        lea      edi, [ebp + network_context.ctx_auth]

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

        lea      eax, [ebp + network_context.ctx_auth]
        pop      edi esi
        ret


;;============================================================================;;
; reply_length ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The body length of a complete reply: its Content-Length, or all that       ;;
;? arrived when it had none (chunked, or ended by the server closing).        ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = http_msg*, complete                                             ;;
;< OUT: ecx = length in bytes                                                 ;;
;;============================================================================;;
reply_length:
        mov      ecx, [edx + http_msg.content_length]
        test     [edx + http_msg.flags], FLAG_CONTENT_LENGTH
        jnz      @f
        mov      ecx, [edx + http_msg.content_received]

  @@:
        ret


;;============================================================================;;
; tz_from_http ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sets the UTC offset from a response's Date header, if not set yet.         ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = http_msg*                                                       ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
tz_from_http:
        cmp      dword [tz_detected], 0
        jnz      .done

        push     eax esi
        invoke   HTTP_find_header_field, edx, str_date_header
        test     eax, eax
        jz       .pop
        mov      esi, eax
        call     parse_http_date
        test     eax, eax
        jz       .pop
        call     tz_from_utc

.pop:
        pop      esi eax

.done:
        ret


;;============================================================================;;
; api_get ;///////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a GET request to the configured homeserver.                        ;;
;? Gives up with API_ERR once sync_stop is set.                               ;;
;? Clobbers ecx, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      ebp = network_context*                                                ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;< OUT: eax = API_OK on success                                               ;;
;<            API_ERR_TOO_LARGE if the response does not fit the buffer       ;;
;<            API_ERR on any other failure                                    ;;
;<      ebx = byte length of response now in context response_buf             ;;
;<      [ctx_http_status] = HTTP status if the response arrived complete,     ;;
;<      else 0                                                                ;;
;;============================================================================;;
api_get:
        push     ebp
        push     ebx esi edi
        sub      esp, sizeof.api_locals

        virtual at esp
          get_frame api_locals
        end virtual

        mov      [get_frame.path], eax
        mov      [get_frame.add_header], ecx
        mov      dword [get_frame.resp_len], 0
        mov      dword [ebp + network_context.ctx_http_status], 0
        mov      dword [get_frame.reused], 0

; try existing connection first
        mov      edx, [ebp + network_context.ctx_http_id]
        test     edx, edx
        jz       .open_fresh
        mov      dword [get_frame.reused], 1

        mov      eax, [get_frame.path]
        mov      ebx, [get_frame.add_header]
        call     build_api_url
        invoke   HTTP_get, eax, edx, FLAG_KEEPALIVE, ebx
        test     eax, eax
        jnz      .got_connection

        DEBUGF   1, " . api_get: stale id, reopening\n"
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]  ; closes it if still open
        mov      dword [ebp + network_context.ctx_http_id], 0
        mov      dword [get_frame.reused], 0

.open_fresh:
        mov      eax, [get_frame.path]
        mov      ebx, [get_frame.add_header]
        call     build_api_url
        invoke   HTTP_get, eax, 0, FLAG_KEEPALIVE, ebx
        test     eax, eax
        jz       .fail

.got_connection:
        mov      [ebp + network_context.ctx_http_id], eax

.wait_for_response:
; abort if the app is shutting down
        cmp      dword [sync_stop], 0
        jne      .cleanup
        invoke   HTTP_receive, [ebp + network_context.ctx_http_id]
        test     eax, eax
        jz       .got_response
        mcall    SF_SLEEP, 1                    ; yield before retry
        jmp      .wait_for_response

.got_response:
; check if the transfer completed
        mov      edx, [ebp + network_context.ctx_http_id]
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jnz      .check_status

        DEBUGF   1, " . api_get: transfer incomplete, flags = 0x%x\n", [edx + http_msg.flags]

; retry a reused connection once, unless it timed out
        test     [edx + http_msg.flags], FLAG_TIMEOUT_ERROR
        jnz      .cleanup
        xor      eax, eax
        xchg     eax, [get_frame.reused]
        test     eax, eax
        jz       .cleanup
        DEBUGF   1, " . api_get: kept-alive connection was closed, retrying\n"
        invoke   HTTP_free, edx
        mov      dword [ebp + network_context.ctx_http_id], 0
        jmp      .open_fresh

.check_status:
        call     tz_from_http
        mov      eax, [edx + http_msg.status]
        mov      [ebp + network_context.ctx_http_status], eax
        cmp      eax, HTTP_OK
        je       .status_ok

        DEBUGF   1, " . api_get failed, http status = %d\n", eax
        jmp      .cleanup

.status_ok:
        DEBUGF   1, " . api_get succeeded, http status = %d\n", eax
        call     reply_length
        cmp      ecx, [ebp + network_context.ctx_response_size]
        jae      .too_large

        mov      [get_frame.resp_len], ecx
        mov      esi, [edx + http_msg.content_ptr]
        mov      edi, [ebp + network_context.ctx_response_ptr]
        rep      movsb

        test     [edx + http_msg.flags], FLAG_CONNECTED
        jnz      .success

        DEBUGF   1, " . api_get: server closed, freeing ctx\n"
        invoke   HTTP_free, edx
        mov      dword [ebp + network_context.ctx_http_id], 0

.success:
        mov      eax, API_OK
        jmp      .epilogue

.too_large:
        DEBUGF   1, " . api_get: response too large (%u bytes)\n", ecx
        push     API_ERR_TOO_LARGE
        jmp      .close

.cleanup:
        push     API_ERR

.close:
; [esp] = result code
        invoke   HTTP_disconnect, [ebp + network_context.ctx_http_id]
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]
        mov      dword [ebp + network_context.ctx_http_id], 0
        pop      eax
        jmp      .epilogue

.fail:
        mov      eax, API_ERR

.epilogue:
        mov      ecx, [get_frame.resp_len]
        add      esp, sizeof.api_locals
        pop      edi esi ebx
        pop      ebp
        mov      ebx, ecx
        ret


;;============================================================================;;
; api_post ;//////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a POST request to the configured homeserver.                       ;;
;? Clobbers ecx, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      esi = pointer to request body bytes (ignored if edx = 0)              ;;
;>      edx = length of request body, in bytes                                ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;>      ebp = network_context*                                                ;;
;< OUT: eax = 0 if a complete response arrived (any HTTP status), -1 if not   ;;
;<      ebx = byte length of response now in context response buffer          ;;
;<      [ctx_http_status] = HTTP status, or 0; the caller must check it       ;;
;;============================================================================;;
api_post:
        push     ebp
        push     ebx esi edi
        sub      esp, sizeof.api_locals

        virtual at esp
          post_frame api_locals
        end virtual

        mov      [post_frame.path], eax
        mov      [post_frame.add_header], ecx
        mov      [post_frame.body_ptr], esi
        mov      [post_frame.body_len], edx
        mov      dword [post_frame.resp_len], 0
        mov      dword [ebp + network_context.ctx_http_status], 0
        mov      dword [post_frame.reused], 0

        mov      edx, [ebp + network_context.ctx_http_id]
        test     edx, edx
        jz       .open_fresh
        mov      dword [post_frame.reused], 1

        mov      eax, [post_frame.path]
        mov      ebx, [post_frame.add_header]
        mov      esi, [post_frame.body_len]
        call     build_api_url
        invoke   HTTP_post, eax, edx, FLAG_KEEPALIVE, ebx, content_type_json, esi
        test     eax, eax
        jnz      .got_connection

        DEBUGF   1, " . api_post: stale id, reopening\n"
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]  ; closes it if still open
        mov      dword [ebp + network_context.ctx_http_id], 0
        mov      dword [post_frame.reused], 0

.open_fresh:
        mov      eax, [post_frame.path]
        mov      ebx, [post_frame.add_header]
        mov      esi, [post_frame.body_len]
        call     build_api_url
        invoke   HTTP_post, eax, 0, FLAG_KEEPALIVE, ebx, content_type_json, esi
        test     eax, eax
        jz       .fail

.got_connection:
        mov      [ebp + network_context.ctx_http_id], eax

; send body if any
        mov      esi, [post_frame.body_ptr]
        mov      ecx, [post_frame.body_len]
        test     ecx, ecx
        jz       .wait_for_response

        invoke   HTTP_send, [ebp + network_context.ctx_http_id], esi, ecx
        cmp      eax, -1
        jne      .wait_for_response

        DEBUGF   1, " . api_post: HTTP_send failed\n"
        jmp      .cleanup

.wait_for_response:
        invoke   HTTP_receive, [ebp + network_context.ctx_http_id]
        test     eax, eax
        jz       .got_response
        mcall    SF_SLEEP, 1                    ; yield before retry
        jmp      .wait_for_response

.got_response:
; check if the transfer completed
        mov      edx, [ebp + network_context.ctx_http_id]
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jnz      .complete

        DEBUGF   1, " . api_post: transfer incomplete, flags = 0x%x\n", [edx + http_msg.flags]
        jmp      .cleanup

.complete:
        call     tz_from_http

; the status is left to the caller, which may need the error body
        mov      eax, [edx + http_msg.status]
        mov      [ebp + network_context.ctx_http_status], eax
        DEBUGF   1, " . api_post: http status = %d\n", eax

        call     reply_length
        mov      ebx, [ebp + network_context.ctx_response_size]
        cmp      ecx, ebx
        jb       @f
        mov      ecx, ebx
        dec      ecx
  @@:
        mov      [post_frame.resp_len], ecx
        mov      esi, [edx + http_msg.content_ptr]
        mov      edi, [ebp + network_context.ctx_response_ptr]
        rep      movsb

        test     [edx + http_msg.flags], FLAG_CONNECTED
        jnz      .success

        DEBUGF   1, " . api_post: server closed, freeing ctx\n"
        invoke   HTTP_free, edx
        mov      dword [ebp + network_context.ctx_http_id], 0

.success:
        xor      eax, eax
        jmp      .epilogue

.cleanup:
        invoke   HTTP_disconnect, [ebp + network_context.ctx_http_id]
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]
        mov      dword [ebp + network_context.ctx_http_id], 0

; a kept-alive connection the server closed while we were idle fails on its
; first use
        xor      eax, eax
        xchg     eax, [post_frame.reused]
        test     eax, eax
        jz       .fail
        DEBUGF   1, " . api_post: kept-alive connection was closed, retrying\n"
        jmp      .open_fresh

.fail:
        mov      eax, -1

.epilogue:
        mov      ecx, [post_frame.resp_len]
        add      esp, sizeof.api_locals
        pop      edi esi ebx
        pop      ebp
        mov      ebx, ecx
        ret


;;============================================================================;;
; api_put ;///////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a PUT request to the configured homeserver.                        ;;
;? Clobbers ecx, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      esi = pointer to request body bytes                                   ;;
;>      edx = length of request body, in bytes                                ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;>      ebp = network_context*                                                ;;
;< OUT: eax = 0 if a complete response arrived (any HTTP status), -1 if not   ;;
;<      ebx = byte length of response now in context response buffer          ;;
;<      [ctx_http_status] = HTTP status, or 0; the caller must check it       ;;
;;============================================================================;;
api_put:
        push     ebp
        push     ebx esi edi
        sub      esp, sizeof.api_locals

        virtual at esp
          put_frame api_locals
        end virtual

        mov      [put_frame.path], eax
        mov      [put_frame.add_header], ecx
        mov      [put_frame.body_ptr], esi
        mov      [put_frame.body_len], edx
        mov      dword [put_frame.resp_len], 0
        mov      dword [ebp + network_context.ctx_http_status], 0
        mov      dword [put_frame.reused], 0

        mov      edx, [ebp + network_context.ctx_http_id]
        test     edx, edx
        jz       .open_fresh
        mov      dword [put_frame.reused], 1

        mov      eax, [put_frame.path]
        mov      ebx, [put_frame.add_header]
        mov      esi, [put_frame.body_len]
        call     build_api_url
        invoke   HTTP_put, eax, edx, FLAG_KEEPALIVE, ebx, content_type_json, esi
        test     eax, eax
        jnz      .got_connection

        DEBUGF   1, " . api_put: stale id, reopening\n"
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]  ; closes it if still open
        mov      dword [ebp + network_context.ctx_http_id], 0
        mov      dword [put_frame.reused], 0

.open_fresh:
        mov      eax, [put_frame.path]
        mov      ebx, [put_frame.add_header]
        mov      esi, [put_frame.body_len]
        call     build_api_url
        invoke   HTTP_put, eax, 0, FLAG_KEEPALIVE, ebx, content_type_json, esi
        test     eax, eax
        jz       .fail

.got_connection:
        mov      [ebp + network_context.ctx_http_id], eax

        mov      esi, [put_frame.body_ptr]
        mov      ecx, [put_frame.body_len]
        test     ecx, ecx
        jz       .wait_for_response

        invoke   HTTP_send, [ebp + network_context.ctx_http_id], esi, ecx
        cmp      eax, -1
        jne      .wait_for_response

        DEBUGF   1, " . api_put: HTTP_send failed\n"
        jmp      .cleanup

.wait_for_response:
        invoke   HTTP_receive, [ebp + network_context.ctx_http_id]
        test     eax, eax
        jz       .got_response
        mcall    SF_SLEEP, 1                    ; yield before retry
        jmp      .wait_for_response

.got_response:
; check if the transfer completed
        mov      edx, [ebp + network_context.ctx_http_id]
        test     [edx + http_msg.flags], FLAG_GOT_ALL_DATA
        jnz      .complete

        DEBUGF   1, " . api_put: transfer incomplete, flags = 0x%x\n", [edx + http_msg.flags]
        jmp      .cleanup

.complete:
        call     tz_from_http

; the status is left to the caller, which may need the error body
        mov      eax, [edx + http_msg.status]
        mov      [ebp + network_context.ctx_http_status], eax
        DEBUGF   1, " . api_put: http status = %d\n", eax

        call     reply_length
        mov      ebx, [ebp + network_context.ctx_response_size]
        cmp      ecx, ebx
        jb       @f
        mov      ecx, ebx
        dec      ecx
  @@:
        mov      [put_frame.resp_len], ecx
        mov      esi, [edx + http_msg.content_ptr]
        mov      edi, [ebp + network_context.ctx_response_ptr]
        rep      movsb

        test     [edx + http_msg.flags], FLAG_CONNECTED
        jnz      .success

        DEBUGF   1, " . api_put: server closed, freeing ctx\n"
        invoke   HTTP_free, edx
        mov      dword [ebp + network_context.ctx_http_id], 0

.success:
        xor      eax, eax
        jmp      .epilogue

.cleanup:
        invoke   HTTP_disconnect, [ebp + network_context.ctx_http_id]
        invoke   HTTP_free, [ebp + network_context.ctx_http_id]
        mov      dword [ebp + network_context.ctx_http_id], 0

; a kept-alive connection the server closed while we were idle fails on its
; first use
        xor      eax, eax
        xchg     eax, [put_frame.reused]
        test     eax, eax
        jz       .fail
        DEBUGF   1, " . api_put: kept-alive connection was closed, retrying\n"
        jmp      .open_fresh

.fail:
        mov      eax, -1

.epilogue:
        mov      ecx, [put_frame.resp_len]
        add      esp, sizeof.api_locals
        pop      edi esi ebx
        pop      ebp
        mov      ebx, ecx
        ret



;;============================================================================;;
; process_pagination ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Fetches older messages for a room and prepends them.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to room id string                                       ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
struct pag_locals
        room_id_ptr     dd ?
        room_ptr        dd ?
        json_root       dd ?
        chunk           dd ?
        end_token       dd ?
ends

process_pagination:
        push     ebp
        push     ebx esi edi
        sub      esp, sizeof.pag_locals

        virtual at esp
          pframe pag_locals
        end virtual

; bail out early if the app is shutting down
        cmp      dword [sync_stop], 0
        jnz      .done

        mov      [pframe.room_id_ptr], eax

        call     acquire_state_lock

; copy prev_batch into a local buffer
        mov      eax, [pframe.room_id_ptr]
        call     find_room_by_id
        test     ebx, ebx
        jz       .abort_initial

        cmp      dword [ebx + Room.pag_state], 1
        jne      .abort_initial                         ; not in loading state

; if the token is gone, the room is exhausted
        cmp      dword [ebx + Room.prev_batch_len], 0
        jne      .have_batch
        mov      dword [ebx + Room.pag_state], 0        ; reset state to idle
        jmp      .abort_initial

.have_batch:
        mov      [pframe.room_ptr], ebx

; copy prev_batch into a worker-local buffer
        push     edi
        lea      esi, [ebx + Room.prev_batch]
        mov      edi, pag_current_prev_batch
        mov      ecx, [ebx + Room.prev_batch_len]
        inc      ecx                                    ; include the NUL terminator
        rep      movsb
        pop      edi

        call     release_state_lock

; build the request URL and fetch
        lea      edi, [pag_context + network_context.ctx_path]

        mov      esi, str_send_path_p1
        call     copy_asciiz

        mov      esi, [pframe.room_id_ptr]
        call     url_escape

        mov      esi, str_messages_path_p2
        call     copy_asciiz

        mov      esi, pag_current_prev_batch
        call     url_escape

        mov      esi, str_messages_path_p3
        call     copy_asciiz

        mov      edx, pag_context
        add      edx, network_context.ctx_path
        DEBUGF   1, "pp: url=%s\n", edx

; refuse to send if the URL filled the buffer
        mov      eax, edi
        sub      eax, pag_context + network_context.ctx_path
        cmp      eax, CTX_PATH_SIZE - 24
        jb       @f
        DEBUGF   1, "pp: URL too long (%d), aborting\n", eax
        jmp      .abort_idle

  @@:
; attach the bearer token and issue the GET
        mov      ebp, pag_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [pag_context + network_context.ctx_path]
        mov      ebp, pag_context
        call     api_get
        DEBUGF   1, "pp: api_get ret=%d resp_len=%d\n", eax, ebx
        test     eax, eax
        jnz      .abort_idle

; parse response
        call     parse_response
        test     eax, eax
        jz       .abort_idle

        mov      [pframe.json_root], eax

; get "chunk"
        mov      ebx, eax
        mov      eax, key_chunk
        call     get_json_key_value
        test     edx, edx
        jz       .abort_parse

        cmp      dword [edx + json_value.type], json_array
        jne      .abort_parse

        mov      [pframe.chunk], edx

; get "end", if missing, the room is exhausted
        mov      ebx, [pframe.json_root]
        mov      eax, key_end
        call     get_json_string
        mov      [pframe.end_token], edx

; apply the events under the lock
        call     acquire_state_lock

        mov      eax, [pframe.room_id_ptr]
        call     find_room_by_id
        test     ebx, ebx
        jz       .abort_apply_unlock

        cmp      dword [ebx + Room.pag_state], 1
        jne      .abort_apply_unlock

; was its history cleared while we were fetching?
        lea      esi, [ebx + Room.prev_batch]
        mov      edi, pag_current_prev_batch
        mov      ecx, [ebx + Room.prev_batch_len]
        inc      ecx
        repe     cmpsb
        jne      .abort_apply_unlock

        mov      [pframe.room_ptr], ebx

; the senders' names, from when these messages were sent: newer ones stay
        mov      ebx, [pframe.json_root]
        mov      eax, key_state
        call     get_json_key_value
        test     edx, edx
        jz       @f
        mov      eax, edx
        mov      ecx, [pframe.room_ptr]
        push     ebp
        mov      ebp, ecx
        xor      edx, edx
        call     map_member_events
        pop      ebp

  @@:
; if chunk is empty, just skip
        mov      edx, [pframe.chunk]
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .no_events

; prepare to iterate the chunk array
        mov      eax, [pframe.room_ptr]
        mov      [pag_work_room_ptr], eax
        mov      eax, [edx + json_value.u_ptr]
        mov      [pag_work_chunk_array], eax
        mov      [pag_work_chunk_count], ecx
        mov      dword [pag_work_chunk_idx], 0

; snapshot the current msg_count before we start prepending
        mov      eax, [pframe.room_ptr]
        mov      eax, [eax + Room.msg_count]
        mov      [pag_work_msg_count_before], eax

; save old scroll offset before prepend
        mov      eax, [chat_scroll_offset]
        mov      [pag_old_scroll], eax

        mov      dword [pag_work_chunk_idx], 0

; pass 1: add new messages (skip edits and redactions)
        mov      dword [pag_edit_pass], 1

.chunk_loop_p1:
        cmp      dword [sync_stop], 0
        jnz      .apply_done

        mov      eax, [pag_work_chunk_idx]
        cmp      eax, [pag_work_chunk_count]
        jae      .chunk_p1_done

        mov      ecx, [pag_work_chunk_array]
        mov      edx, [ecx + eax*4]

        mov      ebx, [pag_work_room_ptr]
        lea      edi, [pag_context + network_context.ctx_scratch]
        mov      esi, 1
        call     apply_matrix_event

        inc      dword [pag_work_chunk_idx]
        jmp      .chunk_loop_p1

.chunk_p1_done:
; pass 2: apply edits and redactions
        mov      dword [pag_edit_pass], 2
        mov      dword [pag_work_chunk_idx], 0

.chunk_loop_p2:
        cmp      dword [sync_stop], 0
        jnz      .apply_done

        mov      eax, [pag_work_chunk_idx]
        cmp      eax, [pag_work_chunk_count]
        jae      .chunk_done

        mov      ecx, [pag_work_chunk_array]
        mov      edx, [ecx + eax*4]

        mov      ebx, [pag_work_room_ptr]
        lea      edi, [pag_context + network_context.ctx_scratch]
        mov      esi, 1
        call     apply_matrix_event

        inc      dword [pag_work_chunk_idx]
        jmp      .chunk_loop_p2

.chunk_done:
; compute how many messages were actually prepended
        mov      eax, [pframe.room_ptr]
        mov      ecx, [eax + Room.msg_count]
        sub      ecx, [pag_work_msg_count_before]
        test     ecx, ecx
        jz       .no_events

; only the active room's view needs anchoring
        cmp      eax, [active_room_ptr]
        jne      .no_events

; was the user at the bottom before the prepend?
; if the room is small enough that everything fits, treat as at-bottom
        mov      edx, [pag_work_msg_count_before]
        cmp      edx, SCROLL_SLACK_MESSAGES
        jbe      .at_bottom

        sub      edx, SCROLL_SLACK_MESSAGES
        cmp      [pag_old_scroll], edx
        jae      .at_bottom

; scrolled up: bump by delta to keep the same topmost message visible
        add      [chat_scroll_offset], ecx
        add      [eax + Room.scroll_offset], ecx
        jmp      .bump_done

.at_bottom:
; at bottom: snap to new bottom so the view fills with the newest messages
        mov      edx, [eax + Room.msg_count]
        mov      [chat_scroll_offset], edx
        mov      [eax + Room.scroll_offset], edx

.bump_done:
; keep scrollbar struct in sync
        mov      edx, [chat_scroll_offset]
        mov      [chat_scrollbar.position], edx
        mov      edx, [eax + Room.msg_count]
        mov      [chat_scrollbar.max_area], edx

.no_events:
; update prev_batch from "end", or mark exhausted
        mov      ebx, [pframe.room_ptr]
        mov      edx, [pframe.end_token]
        test     edx, edx
        jz       .mark_exhausted

; store the new prev_batch token
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 511
        jbe      @f
        mov      ecx, 511

  @@:
        mov      [ebx + Room.prev_batch_len], ecx
        mov      esi, [edx + json_value.u_ptr]
        lea      edi, [ebx + Room.prev_batch]
        rep      movsb
        mov      byte [edi], 0
        mov      dword [ebx + Room.pag_state], 0                ; idle again
        jmp      .apply_done

.mark_exhausted:
; no more history
        mov      dword [ebx + Room.prev_batch_len], 0
        mov      dword [ebx + Room.pag_state], 2

.apply_done:
        mov      dword [pag_edit_pass], 0

; check if we should chain another pagination request
; still under the lock: the room may move once it is released
        mov      ebx, [pframe.room_ptr]
        test     ebx, ebx
        jz       .no_chain

        cmp      dword [ebx + Room.pag_state], 0
        jne      .no_chain                                      ; exhausted
        cmp      dword [ebx + Room.prev_batch_len], 0
        je       .no_chain                                      ; no token left

; if the chunk produced no messages, immediately try the previous page
        mov      eax, [ebx + Room.msg_count]
        sub      eax, [pag_work_msg_count_before]
        cmp      eax, PAG_MIN_NEW_MESSAGES
        jae      .no_chain                              ; enough messages

        cmp      dword [pag_chain_count], MAX_PAG_CHAIN ; limit the number of chained requests to avoid infinite loops
        jae      .no_chain

        cmp      dword [ebx + Room.pag_state], 0
        jne      .no_chain
        cmp      dword [ebx + Room.prev_batch_len], 0
        je       .no_chain

        inc      dword [pag_chain_count]

        mov      dword [ebx + Room.pag_state], 1
        lea      eax, [ebx + Room.id]
        call     enqueue_pag_job
        test     eax, eax
        jz       .no_chain
        mov      dword [ebx + Room.pag_state], 0

.no_chain:
        call     release_state_lock

        mov      eax, [pframe.json_root]
        cinvoke  json_value_free_ex, pag_context + network_context.ctx_json_settings, eax

        mov      dword [sync_dirty], 1                          ; mark for redraw
        jmp      .done

.abort_initial:
        call     release_state_lock
        jmp      .done

.abort_idle:
; network or parse failure; reset pag_state
        DEBUGF   1, "pp: abort_idle (parse or net failure)\n"
        call     acquire_state_lock
        mov      eax, [pframe.room_id_ptr]
        call     find_room_by_id
        test     ebx, ebx
        jz       @f
        cmp      dword [ebx + Room.pag_state], 1
        jne      @f
        mov      dword [ebx + Room.pag_state], 0
  @@:
        call     release_state_lock
        jmp      .done

.abort_parse:
; chunk/end fields missing or wrong type
        DEBUGF   1, "pp: abort_parse (chunk missing or wrong type)\n"
        mov      eax, [pframe.json_root]
        cinvoke  json_value_free_ex, pag_context + network_context.ctx_json_settings, eax
        jmp      .abort_idle

.abort_apply_unlock:
; room was removed or cleared while we were fetching
        call     release_state_lock
        mov      eax, [pframe.json_root]
        cinvoke  json_value_free_ex, pag_context + network_context.ctx_json_settings, eax
        jmp      .done

.done:
        mov      ebp, pag_context
        call     release_buffers
        add      esp, sizeof.pag_locals
        pop      edi esi ebx
        pop      ebp
        ret



;;============================================================================;;
; discover_homeserver ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Resolves a Matrix server name to a homeserver base URL.                    ;;
;? Clobbers eax.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = domain ASCIIZ                                                   ;;
;>      ecx = domain length                                                   ;;
;< OUT: [homeserver_url] = resolved base URL                                  ;;
;;============================================================================;;
discover_homeserver:
        push     ebx ecx edx esi edi ebp

        mov      [disc_domain_ptr], esi
        mov      [disc_domain_len], ecx

; pre-fill homeserver_url with the fallback "https://<domain>"
        mov      edi, homeserver_url
        mov      esi, str_https_prefix
        call     copy_asciiz                            ; edi now at the NUL slot
        mov      esi, [disc_domain_ptr]
        mov      ecx, [disc_domain_len]
        cld
        rep      movsb
        mov      byte [edi], 0

; try to fetch the well-known path
        mov      ebp, sync_context
        mov      eax, str_wellknown_path
        xor      ecx, ecx                               ; no Authorization header
        call     api_get
        test     eax, eax
        jnz      .done                                  ; fallback

        call     parse_response
        test     eax, eax
        jz       .done
        push     eax

; m.homeserver
        mov      ebx, eax
        mov      eax, key_m_homeserver
        call     get_json_key_value
        test     edx, edx
        jz       .parse_fail

; .base_url
        mov      ebx, edx
        mov      eax, key_base_url
        call     get_json_string
        test     edx, edx
        jz       .parse_fail

; only https://, the password goes there; else keep the fallback
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, str_https_prefix.size
        jbe      .parse_fail
        mov      eax, [esi]
        or       eax, 0x20202020                        ; the scheme may be in capitals
        cmp      eax, 'http'
        jne      .parse_fail
        mov      eax, [esi + 4]
        or       al, 0x20
        cmp      eax, 's://'
        jne      .parse_fail

; copy base_url into homeserver_url
        cmp      ecx, 255
        jbe      @f
        mov      ecx, 255

  @@:
        mov      edi, homeserver_url
        cld
        rep      movsb
        mov      byte [edi], 0

.strip_slash:
        cmp      edi, homeserver_url
        jbe      .strip_done
        cmp      byte [edi - 1], '/'
        jne      .strip_done
        dec      edi
        jmp      .strip_slash

.strip_done:
        mov      byte [edi], 0

        DEBUGF   1, "homeserver_url: %s\n", homeserver_url

        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        jmp      .done

.parse_fail:
        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax

.done:
        mov      ebx, sync_context
        mov      eax, [ebx + network_context.ctx_http_id]
        test     eax, eax
        jz       .no_conn

        invoke   HTTP_disconnect, eax
        mov      eax, [ebx + network_context.ctx_http_id]
        invoke   HTTP_free, eax
        mov      dword [ebx + network_context.ctx_http_id], 0

.no_conn:
        pop      ebp edi esi edx ecx ebx
        ret



;;============================================================================;;
; matrix_login ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Initiates a login request to the configured homeserver using the provided  ;;
;? credentials.                                                               ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_login:
        mov      dword [login_error_flag], 0            ; reset error flag

        cmp      dword [user_input_box.size], 0
        je       .missing_fields
        cmp      dword [pass_input_box.size], 0
        je      .missing_fields

; parse and validate the MXID, then resolve the homeserver
        mov      esi, user_input_text
        mov      ecx, [user_input_box.size]
        call     parse_mxid
        test     eax, eax
        jz       .discover

        mov      eax, str_login_bad_mxid
        mov      [login_status_ptr], eax
        mov      eax, str_login_bad_mxid.size
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.discover:
        mov      esi, [disc_domain_ptr]
        mov      ecx, [disc_domain_len]
        call     discover_homeserver
        DEBUGF   1, " . resolved homeserver: %s\n", homeserver_url
        jmp      .build_body

.missing_fields:
        mov      eax, str_login_missing
        mov      [login_status_ptr], eax
        mov      eax, str_login_missing.size
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.build_body:
        lea      edi, [sync_context + network_context.ctx_body]

        mov      esi, json_login_p1
        call     copy_asciiz

        mov      esi, user_input_text
        mov      ecx, [user_input_box.size]
        call     append_json_cp866

        mov      esi, json_login_p2
        call     copy_asciiz

        mov      esi, pass_input_text
        mov      ecx, [pass_input_box.size]
        call     append_json_cp866

        mov      esi, json_login_p3
        call     copy_asciiz

        mov      eax, edi
        sub      eax, sync_context + network_context.ctx_body
        mov      [login_body_len], eax

        DEBUGF   1, " . Initiating login request (%d bytes)...\n", [login_body_len]

        mov      eax, str_login_path
        lea      esi, [sync_context + network_context.ctx_body]
        mov      edx, [login_body_len]
        xor      ecx, ecx
        mov      ebp, sync_context
        call     api_post
        test     eax, eax
        jz       .response_ok

        DEBUGF   1, " . login request failed (couldn't reach homeserver)\n"

        mov      eax, str_login_net_error
        mov      [login_status_ptr], eax
        mov      eax, str_login_net_error.size
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.response_ok:
        call     parse_response
        test     eax, eax
        jnz      .parse_ok

        mov      eax, str_login_net_error
        mov      [login_status_ptr], eax
        mov      eax, str_login_net_error.size
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.parse_ok:
        push     eax                            ; free the root later
        mov      ebx, eax
        mov      eax, key_access_token
        call     get_json_string
        test     edx, edx
        jz       .no_token

; an empty token or one that doesn't fit can't be used
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .bad_reply
        cmp      ecx, 511
        ja       .bad_reply
        mov      edi, access_token_buf
        mov      [access_token_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . login ok, access_token stored (%d bytes)\n", [access_token_len]

; get the user ID
        mov      eax, key_user_id
        call     get_json_string
        test     edx, edx
        jz       .no_user_id

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        test     ecx, ecx
        jz       .no_user_id
        cmp      ecx, 255
        ja       .no_user_id
        mov      edi, user_id_buf
        mov      [user_id_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . user_id stored: %s\n", user_id_buf

        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        xor      eax, eax
        ret

.no_user_id:
        DEBUGF   1, " . login: no usable user_id in response\n"
        call     matrix_logout                          ; ends the session, clears the token

.bad_reply:
        mov      eax, str_login_bad_reply
        mov      [login_status_ptr], eax
        mov      eax, str_login_bad_reply.size
        mov      [login_status_len], eax
        jmp      .fail

.no_token:
        mov      eax, key_error
        call     get_json_string
        test     edx, edx
        jz       .generic_error

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        mov      eax, 255
        call     utf8_fit
        mov      edi, login_error_text
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        mov      [login_status_len], ecx
        mov      dword [login_status_ptr], login_error_text
        jmp      .fail

.generic_error:
        mov      eax, str_login_failed
        mov      [login_status_ptr], eax
        mov      eax, str_login_failed.size
        mov      [login_status_len], eax

.fail:
        DEBUGF   1, " . login failed: %s\n", [login_status_ptr]
        mov      dword [login_error_flag], 1
        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        mov      eax, -1
        ret


;;============================================================================;;
; matrix_logout ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Initiates a logout request to the configured homeserver to invalidate      ;;
;? the current access token.                                                  ;;
;;============================================================================;;
matrix_logout:
        cmp      dword [access_token_len], 0
        jne      @f
        DEBUGF   1, " . logout skipped (no access token)\n"
        jmp      .done
  @@:

        DEBUGF   1, " . logging out..."

        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax                               ; add header

        mov      eax, str_logout_path
        xor      esi, esi
        xor      edx, edx                               ; no body
        mov      ebp, send_context
        call     api_post
        test     eax, eax
        jz       .ok

        DEBUGF   1, " . logout request failed (network error)\n"
        jmp      @f

.ok:
        DEBUGF   1, "ok\n"

  @@:
        mov      dword [access_token_len], 0

.done:
        ret


;;============================================================================;;
; matrix_upload_filter ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Uploads a /sync filter and stores the filter ID the server returns.        ;;
;? Clobbers ebx, ecx, edx, esi, ebp.                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = filter JSON                                                     ;;
;>      edx = filter JSON length                                              ;;
;>      edi = buffer for the filter ID (64 bytes)                             ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_upload_filter:
        push     edi                            ; where the filter ID goes
        push     edx esi

        lea      edi, [sync_context + network_context.ctx_path]

        mov      esi, str_filter_path_p1
        call     copy_asciiz

        mov      esi, user_id_buf
        call     url_escape

        mov      esi, str_filter_path_p2
        call     copy_asciiz

        mov      ebp, sync_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [sync_context + network_context.ctx_path]
        pop      esi edx
        call     api_post
        test     eax, eax
        jz       .response_ok

        DEBUGF   1, " . filter upload failed (network error)\n"
        jmp      .fail

.response_ok:
        call     parse_response
        test     eax, eax
        jnz      .parse_ok
        DEBUGF   1, " . filter upload: bad response JSON\n"
        jmp      .fail

.parse_ok:
        push     eax                            ; free the root later
        mov      ebx, eax
        mov      eax, key_filter_id
        call     get_json_string
        test     edx, edx
        jz       .no_id

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 63
        jbe      @f
        mov      ecx, 63
  @@:
        mov      edi, [esp + 4]                 ; the filter ID buffer
        mov      edx, edi
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . filter_id stored: %s\n", edx

        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        pop      edi
        xor      eax, eax
        ret

.no_id:
        DEBUGF   1, " . filter upload: no filter_id in response\n"
        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax

.fail:
        pop      edi
        mov      eax, -1
        ret


;;============================================================================;;
; matrix_media_config ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks the server how big an upload may be: "m.upload.size" of its media     ;;
;? config, into upload_limit. Stays UPLOAD_MAX if it doesn't say or can't be  ;;
;? asked (the spec calls a missing limit unknown). On the action worker.      ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
matrix_media_config:
        pushad
        mov      dword [upload_limit], UPLOAD_MAX
        mov      ebp, send_context
        mov      esi, str_media_config_path
        call     .ask
        test     eax, eax
        jz       .done
        mov      esi, str_media_config_path_v3
        call     .ask

.done:
        DEBUGF   1, " . media: uploads up to %u bytes\n", [upload_limit]
        popad
        ret

; esi = path; eax = 0 if the server answered, else -1
.ask:
        lea      edi, [ebp + network_context.ctx_path]
        call     copy_asciiz
        call     build_auth_header
        mov      ecx, eax
        lea      eax, [ebp + network_context.ctx_path]
        call     api_get
        cmp      eax, API_OK
        jne      .failed
        cmp      dword [ebp + network_context.ctx_http_status], HTTP_OK
        jne      .failed

        call     parse_response
        test     eax, eax
        jz       .failed
        push     eax                                            ; the root

        mov      ebx, eax
        mov      eax, key_upload_size
        call     get_json_integer
        test     edx, edx
        jz       .free
        mov      eax, [edx + json_value.u_length]               ; low half
        mov      ecx, [edx + json_value.u_ptr]                  ; high half
        test     ecx, ecx
        js       .free                                          ; negative: nonsense
        jz       @f
        or       eax, -1                                        ; 4 GiB and up: the most a size here can be

  @@:
        test     eax, eax
        jz       .free
        mov      [upload_limit], eax

.free:
        pop      eax
        cinvoke  json_value_free_ex, send_context + network_context.ctx_json_settings, eax
        xor      eax, eax
        ret

.failed:
        or       eax, -1
        ret


;;============================================================================;;
; matrix_sync ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Fetches room updates and events from the server.                           ;;
;? After SYNC_START_OVER_AFTER responses in a row that could not be read, it  ;;
;? starts over: all rooms again, without messages (they load as history).     ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = SYNC_ERR_NONE on success                                        ;;
;<            SYNC_ERR_NETWORK if the request failed                          ;;
;<            SYNC_ERR_TOO_LARGE if the response or its parse tree does not   ;;
;<            fit in memory                                                   ;;
;<            SYNC_ERR_BAD_JSON if the response is not valid JSON             ;;
;<            SYNC_ERR_LOGGED_OUT if the server rejected the access token     ;;
;;============================================================================;;
matrix_sync:
        lea      edi, [sync_context + network_context.ctx_path]

        mov      esi, str_sync_path_p1
        call     copy_asciiz

; starting over?
        mov      esi, filter_body_rooms
        cmp      dword [sync_unreadable], SYNC_START_OVER_AFTER
        jae      @f

; the first sync uses the lighter filter, if it was uploaded
        mov      esi, filter_id_buf
        cmp      dword [initial_sync_done], 0
        jne      @f
        cmp      byte [filter_id_initial], 0
        je       @f
        mov      esi, filter_id_initial

  @@:
        call     url_escape

        mov      esi, str_sync_path_p2
        call     copy_asciiz

        cmp      dword [initial_sync_done], 0
        je       @f
        cmp      dword [sync_unreadable], SYNC_START_OVER_AFTER
        jae      @f
        mov      esi, str_sync_path_p3
        call     copy_asciiz

        mov      esi, next_batch_buf
        call     url_escape

  @@:
        mov      ebp, sync_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [sync_context + network_context.ctx_path]
        DEBUGF   1, " . sync request: %s\n", eax
        call     api_get
        test     eax, eax
        jz       .fetch_ok

        DEBUGF   1, " . failed to get sync data\n"
        cmp      eax, API_ERR_TOO_LARGE
        je       .too_large
        cmp      dword [sync_context + network_context.ctx_http_status], HTTP_UNAUTHORIZED
        je       .logged_out
        mov      eax, SYNC_ERR_NETWORK
        ret

.logged_out:
        mov      eax, SYNC_ERR_LOGGED_OUT
        ret

.too_large:
        mov      eax, SYNC_ERR_TOO_LARGE

.unreadable:
        inc      dword [sync_unreadable]
        mov      ebp, sync_context
        call     release_buffers
        ret

.fetch_ok:
        DEBUGF   1, " . got %d bytes of sync JSON\n", ebx
        call     parse_response
        test     eax, eax
        jnz      .parse_ok

; the arena running out means the response was too large, not malformed
        cmp      dword [sync_context + network_context.ctx_arena + json_arena.ar_full], 0
        jne      .arena_full

        DEBUGF   1, " . failed to parse sync JSON\n"
        mov      eax, SYNC_ERR_BAD_JSON
        jmp      .unreadable

.arena_full:
        DEBUGF   1, " . sync JSON does not fit the arena\n"
        jmp      .too_large

.parse_ok:
        push     eax

        mov      ebx, eax
        mov      eax, key_next_batch
        call     get_json_string
        test     edx, edx
        jz       .no_next_batch

; copy the next_batch token into the buffer
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 511
        jbe      @f
        mov      ecx, 511
  @@:
        mov      edi, next_batch_buf
        mov      [next_batch_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . next_batch stored (%d bytes)\n", [next_batch_len]
        jmp      .map_rooms

.no_next_batch:
        DEBUGF   1, " . next_batch not found in sync JSON\n"

.map_rooms:
; map the rooms and events from the sync data
        mov      eax, [esp]
        push     eax

        call     acquire_state_lock
        pop      eax
        call     map_rooms_from_sync

; the first sync puts the most recently active rooms first
        cmp      dword [initial_sync_done], 0
        jne      @f
        call     sort_rooms_by_activity

  @@:
        call     open_first_room
        mov      dword [sync_unreadable], 0
        call     release_state_lock
        test     eax, eax
        jnz      .map_failed
        DEBUGF   1, " . sync rooms mapped, room_count=%d\n", [room_count]

        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        mov      ebp, sync_context
        call     release_buffers
        mov      dword [initial_sync_done], 1
        xor      eax, eax
        ret

.map_failed:
        DEBUGF   1, " . sync mapping skipped, room_count=%d\n", [room_count]
        pop      eax
        cinvoke  json_value_free_ex, sync_context + network_context.ctx_json_settings, eax
        mov      ebp, sync_context
        call     release_buffers
        mov      dword [initial_sync_done], 1
        xor      eax, eax
        ret


;;============================================================================;;
; release_buffers ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? After a large response, replaces a context's response buffer and JSON      ;;
;? arena with freshly reserved blocks. Reserved pages take no memory until    ;;
;? written, so the memory that response touched goes back to the system.      ;;
;;----------------------------------------------------------------------------;;
;> IN : ebp = network_context*                                                ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
release_buffers:
        pusha

        mov      eax, [ebp + network_context.ctx_arena + json_arena.ar_cur]
        sub      eax, [ebp + network_context.ctx_arena + json_arena.ar_base]
        cmp      eax, BUFFER_RELEASE_MIN
        jb       .done

; response buffer: reserve the new block first, so a failure keeps the old one
        mov      ecx, [ebp + network_context.ctx_response_size]
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        test     eax, eax
        jz       .done
        xchg     eax, [ebp + network_context.ctx_response_ptr]
        mov      ecx, eax
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx

; JSON arena, the same way
        mov      esi, [ebp + network_context.ctx_arena + json_arena.ar_end]
        sub      esi, [ebp + network_context.ctx_arena + json_arena.ar_base]
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, esi
        test     eax, eax
        jz       .done
        mov      ecx, [ebp + network_context.ctx_arena + json_arena.ar_base]
        mov      [ebp + network_context.ctx_arena + json_arena.ar_base], eax
        mov      [ebp + network_context.ctx_arena + json_arena.ar_cur], eax
        add      eax, esi
        mov      [ebp + network_context.ctx_arena + json_arena.ar_end], eax
        mcall    SF_SYS_MISC, SSF_MEM_FREE, ecx

        DEBUGF   1, " . released the memory of a large response\n"

.done:
        popa
        ret


;;============================================================================;;
; matrix_send_receipt ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sends an m.read receipt for receipt_event_id in receipt_room_id, which     ;;
;? marks the room's notifications up to that event as read. Runs on the sync  ;;
;? worker (sync_context).                                                     ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_send_receipt:
        lea      edi, [sync_context + network_context.ctx_path]
        mov      esi, str_send_path_p1
        call     copy_asciiz
        mov      esi, receipt_room_id
        call     url_escape
        mov      esi, str_receipt_path_p2
        call     copy_asciiz
        mov      esi, receipt_event_id
        call     url_escape

        mov      ebp, sync_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [sync_context + network_context.ctx_path]
        mov      esi, json_empty_object
        mov      edx, json_empty_object.size
        mov      ebp, sync_context
        call     api_post
        test     eax, eax
        jnz      .failed
        cmp      dword [sync_context + network_context.ctx_http_status], HTTP_OK
        jne      .failed

        DEBUGF   1, " . read receipt sent\n"
        xor      eax, eax
        ret

.failed:
        DEBUGF   1, " . read receipt failed\n"
        mov      eax, -1
        ret


;;============================================================================;;
; choose_send_txn ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks the transaction ID for a message. The first send after a restored    ;;
;? failure reuses its ID for the same text: the server drops a duplicate.     ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = message text                                                    ;;
;>      ecx = length in bytes                                                 ;;
;< OUT: eax = transaction ID                                                  ;;
;;============================================================================;;
choose_send_txn:
        push     ecx esi edi
        cmp      ecx, [send_retry_len]
        jne      .new_txn

        mov      edi, send_retry_text
        cld
        repe     cmpsb
        jne      .new_txn
        mov      eax, [send_retry_txn]
        jmp      .done

.new_txn:
        inc      dword [send_txn_counter]
        mov      eax, [send_txn_counter]

.done:
; only the next send may retry
        mov      dword [send_retry_len], 0
        pop      edi esi ecx
        ret


;;============================================================================;;
; matrix_send_message ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sends a job's text message to its room: a new one, maybe a reply           ;;
;? (ACTION_SEND), or an edit (ACTION_EDIT).                                   ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = ActionJob*                                                      ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_send_message:
        push     ebx
        mov      byte [send_context + network_context.ctx_event_id], 0

; build the request path
        lea      edi, [send_context + network_context.ctx_path]

        mov      esi, str_send_path_p1
        call     copy_asciiz

        lea      esi, [ebx + ActionJob.room_id]
        call     url_escape

        mov      esi, str_send_path_p2
        call     copy_asciiz

        mov      eax, [ebx + ActionJob.txn]
        call     itoa_decimal
        cmp      dword [ebx + ActionJob.kind], ACTION_SEND_FILE
        je       .file

; render the markdown to HTML for formatted_body
        lea      esi, [ebx + ActionJob.text]
        mov      ecx, [ebx + ActionJob.text_len]
        call     markdown_render_out

; build the request body: the content, body being the markdown as typed
        pop      eax                                ; the job
        lea      ebx, [eax + ActionJob.text]
        mov      ebp, [eax + ActionJob.text_len]
        lea      edi, [send_context + network_context.ctx_body]
        cmp      dword [eax + ActionJob.kind], ACTION_EDIT
        je       .edit

        push     eax
        xor      edx, edx
        call     append_message_content
        pop      eax
        jc       .too_long
        cmp      byte [eax + ActionJob.event_id], 0
        jne      .reply
        mov      esi, json_send_p3
        call     copy_asciiz
        jmp      .body_done

; a reply: the message it answers, and its sender to notify
.reply:
        mov      esi, json_reply_p1
        call     copy_asciiz
        lea      esi, [eax + ActionJob.event_id]
        call     copy_asciiz
        mov      esi, json_reply_p2
        call     copy_asciiz
        cmp      byte [eax + ActionJob.mention], 0
        je       .reply_end
        mov      esi, json_mentions_p1
        call     copy_asciiz
        lea      esi, [eax + ActionJob.mention]
        mov      eax, esi
        call     strlen_asciiz
        mov      ecx, eax
        call     append_json_escaped
        mov      esi, json_mentions_p2
        call     copy_asciiz

.reply_end:
        mov      esi, json_object_end
        call     copy_asciiz
        jmp      .body_done

; an edit: "* " fallback for clients without edits, then the new content
.edit:
        push     eax
        mov      edx, str_edit_fallback
        call     append_message_content
        jc       .edit_too_long
        mov      esi, json_edit_p2
        call     copy_asciiz
        xor      edx, edx
        call     append_message_content
        jc       .edit_too_long
        mov      esi, json_edit_p3
        call     copy_asciiz
        pop      eax
        lea      esi, [eax + ActionJob.event_id]
        call     copy_asciiz
        mov      esi, json_edit_p4
        call     copy_asciiz

        jmp      .body_done

.edit_too_long:
        pop      eax

.too_long:
        DEBUGF   1, " . message too long to send\n"
        mov      eax, -1
        ret

; a file: no markdown
.file:
        pop      eax                                ; the job
        lea      edi, [send_context + network_context.ctx_body]
        call     append_file_content

.body_done:

        mov      eax, edi
        sub      eax, send_context + network_context.ctx_body
        mov      [send_body_len], eax

        DEBUGF   1, " . sending message (%d bytes)...\n", [send_body_len]

        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [send_context + network_context.ctx_path]
        lea      esi, [send_context + network_context.ctx_body]
        mov      edx, [send_body_len]
        call     api_put
        test     eax, eax
        jz       .ok

        DEBUGF   1, " . send failed (network error or non-200 response)\n"
        mov      eax, -1
        ret

.ok:
        call     parse_response
        test     eax, eax
        jz       .parse_error
        push     eax

        mov      ebx, eax
        mov      eax, key_event_id
        call     get_json_string
        test     edx, edx
        jz       .response_error

        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, EVENT_ID_MAX_LEN - 1
        ja       .response_error
        mov      esi, [edx + json_value.u_ptr]
        lea      edi, [send_context + network_context.ctx_event_id]
        rep      movsb
        mov      byte [edi], 0

        pop      eax
        cinvoke  json_value_free_ex, send_context + network_context.ctx_json_settings, eax
        DEBUGF   1, " . message sent ok\n"
        xor      eax, eax
        ret

.response_error:
        pop      eax
        cinvoke  json_value_free_ex, send_context + network_context.ctx_json_settings, eax
        DEBUGF   1, " . send response has no valid event_id\n"
        mov      eax, -1
        ret

.parse_error:
        DEBUGF   1, " . send response is not valid JSON\n"
        mov      eax, -1
        ret


;;============================================================================;;
; append_message_content ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Appends a message's msgtype, body and formatted_body (from md_html_buf),   ;;
;? with the prefix before each text.                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : edi = destination, in send_context's ctx_body                         ;;
;>      ebx = message text                                                    ;;
;>      ebp = its length, in bytes                                            ;;
;>      edx = ASCIIZ prefix, or 0 for none                                    ;;
;< OUT: edi = advanced past the written bytes                                 ;;
;<      CF = 1 if it does not fit, then nothing is written                    ;;
;? Clobbers eax, ecx, esi.                                                    ;;
;;============================================================================;;
append_message_content:
; an edit writes the content twice, so a long one may not fit
        mov      esi, ebx
        mov      ecx, ebp
        call     json_escaped_length
        push     eax
        mov      esi, md_html_buf
        mov      ecx, [md_html_len]
        call     json_escaped_length
        pop      ecx
        add      eax, ecx
        add      eax, edi
        add      eax, SEND_BODY_TAIL
        cmp      eax, send_context + network_context.ctx_body + CTX_BODY_SIZE
        ja       .too_long

        mov      esi, json_send_p1
        call     copy_asciiz
        call     .prefix
        mov      esi, ebx
        mov      ecx, ebp
        call     append_json_escaped
        mov      esi, json_send_p2
        call     copy_asciiz
        call     .prefix
        mov      esi, md_html_buf
        mov      ecx, [md_html_len]
        call     append_json_escaped
        clc
        ret

.too_long:
        stc
        ret

.prefix:
        test     edx, edx
        jz       @f
        mov      esi, edx
        call     copy_asciiz

  @@:
        ret


;;============================================================================;;
; append_file_content ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Appends a file message's content: msgtype by kind, name, mxc:// URL, size  ;;
;? and MIME type.                                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = ActionJob* (ACTION_SEND_FILE)                                   ;;
;>      edi = destination                                                     ;;
;< OUT: edi = advanced past the written bytes                                 ;;
;;============================================================================;;
append_file_content:
        push     eax ecx esi
        mov      esi, json_file_p0
        call     copy_asciiz
        mov      ecx, [eax + ActionJob.media_kind]
        mov      esi, [media_msgtype_names + ecx * 4]
        call     copy_asciiz
        mov      esi, json_file_p1
        call     copy_asciiz
        call     .name
        mov      esi, json_file_p2
        call     copy_asciiz
        call     .name
        mov      esi, json_file_p3
        call     copy_asciiz
        lea      esi, [eax + ActionJob.media_link]              ; checked by parse_mxc
        call     copy_asciiz
        mov      esi, json_file_p4
        call     copy_asciiz
        push     eax
        mov      eax, [eax + ActionJob.media_size]
        call     itoa_decimal
        pop      eax
        mov      esi, json_file_p5
        call     copy_asciiz
        mov      esi, [eax + ActionJob.media_mime]
        call     copy_asciiz
        mov      esi, json_file_p6
        call     copy_asciiz
        pop      esi ecx eax
        ret

.name:
        lea      esi, [eax + ActionJob.text]
        mov      ecx, [eax + ActionJob.text_len]
        push     eax
        call     append_json_escaped
        pop      eax
        ret


;;============================================================================;;
; matrix_join_room ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks the homeserver to join a room by its ID or alias.                     ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID or alias                              ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_join_room:
        push     eax

; clear any stale error
        mov      dword [join_error_ptr], 0
        mov      dword [join_error_len], 0

; build request path
        lea      edi, [send_context + network_context.ctx_path]

        mov      esi, str_join_path
        call     copy_asciiz

        pop      esi
        call     url_escape

; attach the bearer token
        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax

; POST with no body
        lea      eax, [send_context + network_context.ctx_path]
        xor      esi, esi
        xor      edx, edx
        mov      ebp, send_context
        call     api_post
        test     eax, eax
        jnz      .net_fail

; parse the response body for an "error" field
        call     parse_response
        test     eax, eax
        jz       .parse_fail

        push     eax
        mov      ebx, eax
        mov      eax, key_error
        call     get_json_key_value
        test     edx, edx
        jnz      .server_error

; success
        pop      eax
        cinvoke  json_value_free_ex, send_context + network_context.ctx_json_settings, eax
        DEBUGF   1, "join: server accepted\n"
        xor      eax, eax
        ret

.server_error:
        mov      ebx, [esp]                     ; root
        mov      eax, key_errcode
        call     get_json_key_value
        test     edx, edx
        jz       .generic_err

        mov      eax, str_M_NOT_FOUND
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .not_found

        mov      ebx, [esp]
        mov      eax, key_errcode
        call     get_json_key_value
        test     edx, edx
        jz       .generic_err
        mov      eax, str_M_FORBIDDEN
        call     json_cmp_asciiz
        test     eax, eax
        jnz      .forbidden

.generic_err:
        mov      dword [join_error_ptr], str_dg_join_gen_err
        mov      eax, str_dg_join_gen_err.size
        mov      [join_error_len], eax
        jmp      .server_err_done

.not_found:
        mov      dword [join_error_ptr], str_dg_join_not_found
        mov      eax, str_dg_join_not_found.size
        mov      [join_error_len], eax
        jmp      .server_err_done

.forbidden:
        mov      dword [join_error_ptr], str_dg_join_forbidden
        mov      eax, str_dg_join_forbidden.size
        mov      [join_error_len], eax

.server_err_done:
        pop      eax
        cinvoke  json_value_free_ex, send_context + network_context.ctx_json_settings, eax
        DEBUGF   1, "join: server rejected\n"
        mov      eax, -1
        ret

.parse_fail:
        mov      dword [join_error_ptr], str_dg_join_parse_err
        mov      eax, str_dg_join_parse_err.size
        mov      [join_error_len], eax
        mov      eax, -1
        ret

.net_fail:
        mov      dword [join_error_ptr], str_dg_join_net_err
        mov      eax, str_dg_join_net_err.size
        mov      [join_error_len], eax
        mov      eax, -1
        ret


;;============================================================================;;
; matrix_redact_event ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks the homeserver to delete (redact) an event, with a new transaction    ;;
;? ID: PUT /rooms/{room}/redact/{event}/{txn}, body {}.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;>      ebx = pointer to ASCIIZ event ID                                      ;;
;< OUT: eax = 0 if the server accepted it, -1 if not                          ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;============================================================================;;
matrix_redact_event:
        push     ebx eax

; build the request path
        lea      edi, [send_context + network_context.ctx_path]
        mov      esi, str_send_path_p1
        call     copy_asciiz
        pop      esi                                            ; room ID
        call     url_escape
        mov      esi, str_redact_path_p2
        call     copy_asciiz

; room version 3 event IDs are plain base64, with "/" and "+"
        pop      esi
        call     url_escape
        mov      byte [edi], '/'
        inc      edi
        inc      dword [redact_txn_counter]
        mov      eax, [redact_txn_counter]
        call     itoa_decimal

        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax

        lea      eax, [send_context + network_context.ctx_path]
        mov      esi, json_empty_object
        mov      edx, json_empty_object.size
        call     api_put
        test     eax, eax
        jnz      .failed

        mov      eax, dword [send_context + network_context.ctx_http_status]
        cmp      eax, HTTP_OK
        je       .accepted
        DEBUGF   1, "redact: server refused, http status = %d\n", eax

.failed:
        mov      eax, -1
        ret

.accepted:
        xor      eax, eax
        ret


;;============================================================================;;
; matrix_leave_room ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks the homeserver to leave a room.                                       ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_leave_room:
        push     eax

; build the request path
        lea      edi, [send_context + network_context.ctx_path]

        mov      esi, str_send_path_p1
        call     copy_asciiz

        pop      esi
        call     url_escape

        mov      esi, str_leave_path_p2
        call     copy_asciiz

; attach the bearer token
        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax

; POST with no body
        lea      eax, [send_context + network_context.ctx_path]
        xor      esi, esi
        xor      edx, edx
        mov      ebp, send_context
        call     api_post
        test     eax, eax
        jz       .ok

        DEBUGF   1, "leave: request failed\n"
        mov      eax, -1
        ret

.ok:
        mov      eax, dword [send_context + network_context.ctx_http_status]
        cmp      eax, HTTP_OK
        je       .accepted

        DEBUGF   1, "leave: server refused, http status = %d\n", eax
        mov      eax, -1
        ret

.accepted:
        DEBUGF   1, "leave: server accepted\n"
        xor      eax, eax
        ret


;;============================================================================;;
; matrix_forget_room ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells the homeserver to forget a room we've already left.                  ;;
;? Removes it from the /sync response permanently.                            ;;
;? Clobbers ebx, ecx, edx, esi, edi, ebp.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ room ID                                       ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_forget_room:
        push     eax

; build the request path
        lea      edi, [send_context + network_context.ctx_path]

        mov      esi, str_send_path_p1
        call     copy_asciiz

        pop      esi
        call     url_escape

        mov      esi, str_forget_path_p2
        call     copy_asciiz

; attach the bearer token
        mov      ebp, send_context
        call     build_auth_header
        mov      ecx, eax

; POST with no body
        lea      eax, [send_context + network_context.ctx_path]
        xor      esi, esi
        xor      edx, edx
        mov      ebp, send_context
        call     api_post
        test     eax, eax
        jz       .ok

        DEBUGF   1, "forget: request failed\n"
        mov      eax, -1
        ret

.ok:
        mov      eax, dword [send_context + network_context.ctx_http_status]
        cmp      eax, HTTP_OK
        je       .accepted

        DEBUGF   1, "forget: server refused, http status = %d\n", eax
        mov      eax, -1
        ret

.accepted:
        DEBUGF   1, "forget: server accepted\n"
        xor      eax, eax
        ret
