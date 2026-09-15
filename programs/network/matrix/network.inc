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
; api_get ;///////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a GET request to the configured homeserver.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;<      ebx = byte length of response now in json_buf                         ;;
;;============================================================================;;
api_get:
        call     build_api_url

        invoke   HTTP_get, eax, 0, 0, ecx
        test     eax, eax
        jnz      .connected
        mov      eax, -1
        ret

.connected:
        mov      [http_identifier], eax

.wait_for_response:
        invoke   HTTP_receive, [http_identifier]
        test     eax, eax
        jnz      .wait_for_response

        mov      ebp, [http_identifier]
        mov      eax, [ebp + http_msg.status]
        cmp      eax, 200
        je       .status_ok

        DEBUGF   1, " . api_get failed, http status = %d\n", eax
        invoke   HTTP_free, [http_identifier]
        mov      eax, -1
        ret

.status_ok:
        DEBUGF   1, " . api_get succeeded, http status = %d\n", eax
        mov      ecx, [ebp + http_msg.content_length]
        cmp      ecx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ecx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      esi, [ebp + http_msg.content_ptr]
        mov      edi, json_buf
        push     ecx
        rep      movsb
        pop      ebx

        invoke   HTTP_free, [http_identifier]
        xor      eax, eax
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
        pop      ebx

        invoke   HTTP_free, [http_identifier]
        xor      eax, eax
        ret


;;============================================================================;;
; api_put ;///////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Handles a PUT request to the configured homeserver.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = pointer to ASCIIZ request path                                  ;;
;>      esi = pointer to request body bytes                                   ;;
;>      edx = length of request body, in bytes                                ;;
;>      ecx = pointer to ASCIIZ add_header string, or 0 for none              ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;<      ebx = byte length of response now in json_buf                         ;;
;;============================================================================;;
api_put:
        call     build_api_url

        invoke   HTTP_put, eax, 0, 0, ecx, content_type_json, edx
        test     eax, eax
        jnz      .connected
        mov      eax, -1
        ret

.connected:
        mov      [http_identifier], eax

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
        cmp      eax, 200
        je       .status_ok

        DEBUGF   1, " . api_put failed, http status = %d\n", eax
        invoke   HTTP_free, [http_identifier]
        mov      eax, -1
        ret

.status_ok:
        mov      ecx, [ebp + http_msg.content_length]
        cmp      ecx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ecx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      esi, [ebp + http_msg.content_ptr]
        mov      edi, json_buf
        push     ecx
        rep      movsb
        pop      ebx

        invoke   HTTP_free, [http_identifier]
        xor      eax, eax
        ret


;;============================================================================;;
; matrix_login ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Initiates a login request to the configured homeserver using the provided  ;;
;? credentials.                                                               ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_login:
        mov      dword [login_error_flag], 0            ; reset error flag

        cmp      dword [user_input_box.size], 0
        je       .missing_fields
        cmp      dword [pass_input_box.size], 0
        jne      .build_body

.missing_fields:
        mov      eax, str_login_missing
        mov      [login_status_ptr], eax
        mov      eax, str_login_missing.size + 1
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.build_body:
        mov      edi, login_body_buf

        mov      esi, json_login_p1
        call     copy_asciiz

        mov      esi, user_input_text
        mov      ecx, [user_input_box.size]
        call     append_json_escaped

        mov      esi, json_login_p2
        call     copy_asciiz

        mov      esi, pass_input_text
        mov      ecx, [pass_input_box.size]
        call     append_json_escaped

        mov      esi, json_login_p3
        call     copy_asciiz

        mov      eax, edi
        sub      eax, login_body_buf
        mov      [login_body_len], eax

        DEBUGF   1, " . Initiating login request (%d bytes)...\n", [login_body_len]

        mov      eax, str_login_path
        mov      esi, login_body_buf
        mov      edx, [login_body_len]
        xor      ecx, ecx
        call     api_post
        test     eax, eax
        jz       .response_ok

        DEBUGF   1, " . login request failed (couldn't reach homeserver)\n"

        mov      eax, str_login_net_error
        mov      [login_status_ptr], eax
        mov      eax, str_login_net_error.size + 1
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.response_ok:
        cmp      ebx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ebx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      byte [json_buf + ebx], 0

        cinvoke  json_parse_ex, app_json_settings, json_buf, ebx, 0
        test     eax, eax
        jnz      .parse_ok

        mov      eax, str_login_net_error
        mov      [login_status_ptr], eax
        mov      eax, str_login_net_error.size + 1
        mov      [login_status_len], eax
        mov      dword [login_error_flag], 1
        mov      eax, -1
        ret

.parse_ok:
        push     eax                            ; free the root later
        mov      ebx, eax
        mov      eax, key_access_token
        call     get_json_key_value
        test     edx, edx
        jz       .no_token

; copy the access tokeninto the buffer
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 511
        jbe      @f
        mov      ecx, 511
  @@:
        mov      edi, access_token_buf
        mov      [access_token_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . login ok, access_token stored (%d bytes)\n", [access_token_len]

; get the user ID
        mov      eax, key_user_id
        call     get_json_key_value
        test     edx, edx
        jz       .no_user_id

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 255
        jbe      @f
        mov      ecx, 255
  @@:
        mov      edi, user_id_buf
        mov      [user_id_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . user_id stored: %s\n", user_id_buf

        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        xor      eax, eax
        ret

.no_user_id:
        DEBUGF   1, " . login: no user_id in response\n"

.no_token:
        mov      eax, key_error
        call     get_json_key_value
        test     edx, edx
        jz       .generic_error

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 255
        jbe      @f
        mov      ecx, 255
  @@:
        mov      edi, login_error_text
        push     ecx
        rep      movsb
        pop      ecx
        mov      byte [edi], 0
        inc      ecx
        mov      [login_status_len], ecx
        mov      dword [login_status_ptr], login_error_text
        jmp      .fail

.generic_error:
        mov      eax, str_login_failed
        mov      [login_status_ptr], eax
        mov      eax, str_login_failed.size + 1
        mov      [login_status_len], eax

.fail:
        DEBUGF   1, " . login failed: %s\n", [login_status_ptr]
        mov      dword [login_error_flag], 1
        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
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

        call     build_auth_header
        mov      ecx, eax                               ; add header

        mov      eax, str_logout_path
        xor      esi, esi
        xor      edx, edx                               ; no body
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
;? Uploads a JSON filter definition to the server and stores a filter ID.     ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_upload_filter:
        mov      edi, filter_path_buf

        mov      esi, str_filter_path_p1
        call     copy_asciiz

        mov      esi, user_id_buf
        call     copy_asciiz

        mov      esi, str_filter_path_p2
        call     copy_asciiz

        call     build_auth_header
        mov      ecx, eax

        mov      eax, filter_path_buf
        mov      esi, filter_body
        mov      edx, filter_body.size
        call     api_post
        test     eax, eax
        jz       .response_ok

        DEBUGF   1, " . filter upload failed (network error)\n"
        mov      eax, -1
        ret

.response_ok:
        cmp      ebx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ebx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      byte [json_buf + ebx], 0

        cinvoke  json_parse_ex, app_json_settings, json_buf, ebx, 0
        test     eax, eax
        jnz      .parse_ok
        DEBUGF   1, " . filter upload: bad response JSON\n"
        mov      eax, -1
        ret

.parse_ok:
        push     eax                            ; free the root later
        mov      ebx, eax
        mov      eax, key_filter_id
        call     get_json_key_value
        test     edx, edx
        jz       .no_id

        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, 63
        jbe      @f
        mov      ecx, 63
  @@:
        mov      edi, filter_id_buf
        mov      [filter_id_len], ecx
        rep      movsb
        mov      byte [edi], 0

        DEBUGF   1, " . filter_id stored: %s\n", filter_id_buf

        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        xor      eax, eax
        ret

.no_id:
        DEBUGF   1, " . filter upload: no filter_id in response\n"
        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        mov      eax, -1
        ret


;;============================================================================;;
; matrix_sync ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Fetches room updates and events from the server.                           ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_sync:
        mov      edi, sync_path_buf

        mov      esi, str_sync_path_p1
        call     copy_asciiz

        mov      esi, filter_id_buf
        call     copy_asciiz

        mov      esi, str_sync_path_p2
        call     copy_asciiz

        cmp      dword [initial_sync_done], 0
        je       @f
        mov      esi, str_sync_path_p3
        call     copy_asciiz

        mov      esi, next_batch_buf
        call     copy_asciiz

  @@:
        call     build_auth_header
        mov      ecx, eax

        mov      eax, sync_path_buf
        call     api_get
        test     eax, eax
        jz       .fetch_ok
        mov      eax, -1

        DEBUGF   1, " . failed to get sync data\n"
        ret

.fetch_ok:
        DEBUGF   1, " . got %d bytes of sync JSON\n", ebx
        cmp      ebx, JSON_BUF_MAX_SIZE
        jb       @f
        mov      ebx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      byte [json_buf + ebx], 0

        cinvoke  json_parse_ex, app_json_settings, json_buf, ebx, 0
        test     eax, eax
        jnz      .parse_ok
        DEBUGF   1, " . failed to parse sync JSON\n"
        mov      eax, -1
        ret

.parse_ok:
        push     eax

        mov      ebx, eax
        mov      eax, key_next_batch
        call     get_json_key_value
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

        DEBUGF   1, " . mapping rooms from sync data..."
        call     map_rooms_from_sync
        test     eax, eax
        jnz      .map_failed
        DEBUGF   1, "ok\n"

        cmp      dword [current_sync_root], 0
        je       @f
        cinvoke  json_value_free_ex, app_json_settings, [current_sync_root]
  @@:
        pop      eax
        mov      [current_sync_root], eax
        mov      dword [initial_sync_done], 1
        xor      eax, eax
        ret

.map_failed:
        DEBUGF   1, "skipped (nothing to map)\n"
        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        mov      dword [initial_sync_done], 1
        xor      eax, eax
        ret


;;============================================================================;;
; matrix_send_message ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sends a text message to a room.                                            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room* (the room to send to)                                     ;;
;>      esi = pointer to the message text (not necessarily NUL-terminated)    ;;
;>      ecx = length of the message text, in bytes                            ;;
;< OUT: eax = 0 on success, -1 on failure                                     ;;
;;============================================================================;;
matrix_send_message:
        push     esi ecx
        mov      byte [send_event_id_buf], 0

; build the request path
        mov      edi, send_path_buf

        mov      esi, str_send_path_p1
        call     copy_asciiz

        lea      esi, [ebx + Room.id]
        call     copy_asciiz

        mov      esi, str_send_path_p2
        call     copy_asciiz

        inc      dword [send_txn_counter]
        mov      eax, [send_txn_counter]
        call     itoa_decimal

; build the request body
        mov      edi, send_body_buf

        mov      esi, json_send_p1
        call     copy_asciiz

        pop      ecx                          ; message text length
        pop      esi                          ; message text pointer
        call     append_json_escaped

        mov      esi, json_send_p2
        call     copy_asciiz

        mov      eax, edi
        sub      eax, send_body_buf
        mov      [send_body_len], eax

        DEBUGF   1, " . sending message (%d bytes)...\n", [send_body_len]

        call     build_auth_header
        mov      ecx, eax

        mov      eax, send_path_buf
        mov      esi, send_body_buf
        mov      edx, [send_body_len]
        call     api_put
        test     eax, eax
        jz       .ok

        DEBUGF   1, " . send failed (network error or non-200 response)\n"
        mov      eax, -1
        ret

.ok:
        cmp      ebx, JSON_BUF_MAX_SIZE - 1
        jb       @f
        mov      ebx, JSON_BUF_MAX_SIZE - 1
  @@:
        mov      byte [json_buf + ebx], 0
        cinvoke  json_parse_ex, app_json_settings, json_buf, ebx, 0
        test     eax, eax
        jz       .parse_error
        push     eax

        mov      ebx, eax
        mov      eax, key_event_id
        call     get_json_key_value
        test     edx, edx
        jz       .response_error

        mov      ecx, [edx + json_value.u_length]
        cmp      ecx, EVENT_ID_MAX_LEN - 1
        ja       .response_error
        mov      esi, [edx + json_value.u_ptr]
        mov      edi, send_event_id_buf
        rep      movsb
        mov      byte [edi], 0

        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        DEBUGF   1, " . message sent ok\n"
        xor      eax, eax
        ret

.response_error:
        pop      eax
        cinvoke  json_value_free_ex, app_json_settings, eax
        DEBUGF   1, " . send response has no valid event_id\n"
        mov      eax, -1
        ret

.parse_error:
        DEBUGF   1, " . send response is not valid JSON\n"
        mov      eax, -1
        ret