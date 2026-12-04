;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;



;;============================================================================;;
;;----------------------------------------------------------------------------;;
; join_do_it / join_clicked ;/////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
join_do_it:
        cmp      dword [dialog_join_box.size], 0
        je       .empty

; typed text is cp866, the server wants UTF-8
        mov      esi, dialog_join_input
        mov      ecx, [dialog_join_box.size]
        mov      edi, input_utf8
        call     cp866_to_utf8
        mov      byte [edi], 0

        mov      eax, input_utf8
        call     matrix_join_room
        test     eax, eax
        jnz      .fail

; clear and close
        mov      dword [dialog_join_box.size], 0
        mov      dword [dialog_join_box.pos], 0
        mov      byte  [dialog_join_input], 0
        mov      dword [join_error_ptr], 0
        mov      dword [join_error_len], 0
        call     dialog_close
        jmp      redraw

.empty:
        mov      dword [join_error_ptr], str_dg_join_empty_err
        mov      eax, str_dg_join_empty_err.size
        mov      [join_error_len], eax
        jmp      redraw

.fail:
        jmp      redraw

join_clicked:
        mov      eax, DLG_JOIN
        call     dialog_open
        jmp      redraw


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; leave_do_it / leave_clicked ;///////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
leave_do_it:
; work on a copy of the room ID
; the sync worker may remove this room and compact room_array while the requests below are in flight
        call     acquire_state_lock
        mov      esi, [active_room_ptr]
        test     esi, esi
        jz       .unlock
        lea      esi, [esi + Room.id]
        mov      edi, leave_room_id
        call     copy_asciiz
        call     release_state_lock

; leave + forget on the server
        mov      eax, leave_room_id
        call     matrix_leave_room
        test     eax, eax
        jz       .do_forget

        DEBUGF   1, "leave: API call failed, room not removed\n"
        jmp      .done

.do_forget:
        mov      eax, leave_room_id
        call     matrix_forget_room

; local cleanup, unless sync has already removed the room
        call     acquire_state_lock
        mov      eax, leave_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .already_removed

        call     remove_room
        jmp      .unlock

.already_removed:
        DEBUGF   1, "leave: room already removed by sync\n"

.unlock:
        call     release_state_lock

.done:
        jmp      redraw


leave_clicked:
        mov      eax, DLG_LEAVE
        call     dialog_open
        jmp      redraw


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; login_clicked ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
login_clicked:
; guard against re-entry
        cmp      dword [login_in_progress], 0
        jnz      .done

        mov      dword [login_in_progress], 1
        mov      dword [login_error_flag], 0

; show "Logging in..." before the network blocks
        mov      eax, str_logging_in
        mov      [login_status_ptr], eax
        mov      eax, str_logging_in.size
        mov      [login_status_len], eax
        call     draw_login_window

        call     matrix_login
        test     eax, eax
        jnz      .show_error

        DEBUGF   1, " . Uploading filters and fetching filter id...\n"
        mov      esi, filter_body_initial
        mov      edx, filter_body_initial.size
        mov      edi, filter_id_initial
        call     matrix_upload_filter
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: uploading the initial sync filter\n"

  @@:
        mov      esi, filter_body
        mov      edx, filter_body.size
        mov      edi, filter_id_buf
        call     matrix_upload_filter
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: uploading filter\n"

  @@:
        DEBUGF   1, " . Fetching sync data..."
        call     matrix_sync
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: fetching sync data\n"

  @@:
        mov      dword [login_in_progress], 0
        mov      [current_window], WINDOW_MAIN
        call     draw_main_window
        call     start_sync_worker
        call     start_pag_worker
        ret

.show_error:
        mov      dword [pass_input_box.size], 0
        mov      dword [pass_input_box.pos], 0
        and      dword [pass_input_box.flags], not ed_focus
        or       dword [user_input_box.flags], ed_focus
        mov      dword [login_in_progress], 0

        call     draw_login_window
        ret

.done:
        ret



;;============================================================================;;
;;----------------------------------------------------------------------------;;
; send_clicked ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
send_clicked:
; never post where the user isn't allowed to
        call     active_room_can_send
        test     eax, eax
        jz       redraw

        mov      ecx, [send_input_box.size]
        test     ecx, ecx                       ; input empty?
        jz       .clear_and_draw

; work on a copy of the room ID
; the sync worker may move or remove the room while the message is sent
        call     acquire_state_lock
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .no_room
        lea      esi, [ebx + Room.id]
        mov      edi, send_room_id
        call     copy_asciiz
        call     release_state_lock

; typed text is cp866, the server wants UTF-8
        mov      esi, input_text
        mov      ecx, [send_input_box.size]
        mov      edi, input_utf8
        call     cp866_to_utf8
        sub      edi, input_utf8
        mov      [input_utf8_len], edi

        mov      esi, input_utf8
        mov      ecx, edi
        call     choose_send_txn
        mov      [send_txn], eax

; show the message at once, as a pending local echo
        sub      esp, sizeof.Message
        mov      dword [esp + Message.origin_ts], 0                             ; set when the server confirms it
        mov      dword [esp + Message.flags], MESSAGE_FLAG_PENDING
        mov      dword [esp + Message.edit_ts], 0
        mov      [esp + Message.txn_id], eax
        mov      byte  [esp + Message.event_id], 0
        mov      dword [esp + Message.sender_ptr], user_id_buf
        mov      eax, [user_id_len]
        mov      [esp + Message.sender_len], eax
        mov      dword [esp + Message.body_ptr], input_utf8
        mov      eax, [input_utf8_len]
        mov      [esp + Message.body_len], eax

        call     acquire_state_lock
        mov      eax, send_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       @f
        mov      esi, esp
        call     append_message_to_room
        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM

  @@:
        call     release_state_lock
        add      esp, sizeof.Message

; clear the input and draw, then send
        mov      eax, [send_input_box.size]
        mov      [send_typed_len], eax
        mov      [send_input_box.size], 0
        mov      [send_input_box.pos], 0
        call     draw_main_window

        mov      ebx, send_room_id
        mov      esi, input_utf8
        mov      ecx, [input_utf8_len]
        call     matrix_send_message
        test     eax, eax
        jnz      .send_failed
        mov      dword [send_retry_len], 0

; sent: the echo takes the event ID, unless sync already brought the message
        call     acquire_state_lock
        mov      eax, send_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .sent_unlock
        mov      edi, ebx                       ; room
        mov      eax, [send_txn]
        call     find_pending_message
        test     ebx, ebx
        jz       .sent_unlock                   ; sync already confirmed it
        mov      esi, ebx                       ; the echo

        mov      ebx, edi
        lea      eax, [send_context + network_context.ctx_event_id]
        call     find_message_by_event_id
        test     ebx, ebx
        mov      ebx, edi
        jnz      .drop_echo                     ; sync added its own copy

        push     esi
        lea      edi, [esi + Message.event_id]
        lea      esi, [send_context + network_context.ctx_event_id]
        call     copy_asciiz
        pop      esi
        and      dword [esi + Message.flags], not MESSAGE_FLAG_PENDING
        mov      dword [esi + Message.txn_id], 0
        jmp      .sent_unlock

.drop_echo:
        call     remove_message

.sent_unlock:
        call     release_state_lock

.clear_and_draw:
        mov      [send_input_box.size], 0
        mov      [send_input_box.pos], 0
        or       dword [send_input_box.flags], ed_focus         ; refocus after send
        push     dword send_input_box
        call     [edit_box_draw]
        jmp      redraw

.no_room:
        call     release_state_lock
        jmp      .clear_and_draw

.send_failed:
        DEBUGF   1, " !Error: failed to send message\n"

; if sync already confirmed the echo, the message did get through
        call     acquire_state_lock
        mov      eax, send_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .restore
        mov      edi, ebx
        mov      eax, [send_txn]
        call     find_pending_message
        test     ebx, ebx
        jnz      .remove_echo

        call     release_state_lock
        mov      dword [send_retry_len], 0
        jmp      .clear_and_draw

.remove_echo:
        mov      esi, ebx
        mov      ebx, edi
        call     remove_message

.restore:
        call     release_state_lock

; put the text back for a retry, and remember it
        mov      eax, [send_typed_len]
        mov      [send_input_box.size], eax
        mov      [send_input_box.pos], eax
        mov      ecx, [input_utf8_len]
        mov      [send_retry_len], ecx
        mov      esi, input_utf8
        mov      edi, send_retry_text
        cld
        rep      movsb
        jmp      redraw
