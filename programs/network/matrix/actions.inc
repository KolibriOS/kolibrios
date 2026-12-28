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

        call     action_slot
        test     ebp, ebp
        jz       redraw
        mov      dword [ebp + ActionJob.kind], ACTION_JOIN

; typed text is cp866, the server wants UTF-8
        mov      esi, dialog_join_input
        mov      ecx, [dialog_join_box.size]
        lea      edi, [ebp + ActionJob.text]
        call     cp866_to_utf8
        mov      byte [edi], 0

        call     action_push
        mov      dword [dialog_busy], 1
        jmp      redraw

.empty:
        mov      dword [join_error_ptr], str_dg_join_empty_err
        mov      eax, str_dg_join_empty_err.size
        mov      [join_error_len], eax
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
        call     action_slot
        test     ebp, ebp
        jz       redraw
        mov      dword [ebp + ActionJob.kind], ACTION_LEAVE
        mov      esi, leave_room_id
        lea      edi, [ebp + ActionJob.room_id]
        call     copy_asciiz
        call     action_push
        mov      dword [dialog_busy], 1
        jmp      redraw


leave_clicked:
; work on a copy of the room ID
; the sync worker may move or remove the room while the dialog is open
        call     acquire_state_lock
        mov      esi, [active_room_ptr]
        test     esi, esi
        jz       .unlock
        lea      esi, [esi + Room.id]
        mov      edi, leave_room_id
        call     copy_asciiz
        call     release_state_lock

        mov      eax, DLG_LEAVE
        call     dialog_open
        jmp      redraw

.unlock:
        call     release_state_lock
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

        call     action_slot
        test     ebp, ebp
        jz       .done
        mov      dword [ebp + ActionJob.kind], ACTION_LOGIN
        call     action_push

; "Logging in..." until the worker answers
        mov      dword [login_in_progress], 1
        call     draw_login_window

.done:
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; login_done ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Takes the worker's answer to the login: opens the main window and starts   ;;
;? the workers, or shows the error with the password cleared.                 ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
login_done:
        mov      dword [action_result_ready], 0
        mov      dword [login_in_progress], 0
        cmp      dword [action_result], 0
        jne      .failed

        mov      [current_window], WINDOW_MAIN
        call     start_sync_worker
        call     start_pag_worker
        jmp      redraw

.failed:
        mov      dword [pass_input_box.size], 0
        mov      dword [pass_input_box.pos], 0
        and      dword [pass_input_box.flags], not ed_focus
        or       dword [user_input_box.flags], ed_focus
        jmp      redraw


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; send_clicked ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
send_clicked:
        cmp      dword [compose_mode], COMPOSE_EDIT
        je       edit_save

; never post where the user isn't allowed to
        call     active_room_can_send
        test     eax, eax
        jz       redraw

        mov      ecx, [send_input_box.size]
        test     ecx, ecx                       ; input empty?
        jz       .clear_and_draw

; queue full: keep the text in the box
        call     action_slot
        test     ebp, ebp
        jz       redraw
        mov      dword [ebp + ActionJob.kind], ACTION_SEND

        call     acquire_state_lock
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .no_room
        lea      esi, [ebx + Room.id]
        lea      edi, [ebp + ActionJob.room_id]
        call     copy_asciiz

; a reply: the message it answers, and its sender to notify unless that's us
        mov      byte [ebp + ActionJob.event_id], 0
        mov      byte [ebp + ActionJob.mention], 0
        cmp      dword [compose_mode], COMPOSE_REPLY
        jne      .text
        push     ebx
        mov      eax, compose_event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .reply_done
        lea      esi, [ebx + Message.event_id]
        lea      edi, [ebp + ActionJob.event_id]
        call     copy_asciiz
        call     message_is_ours
        test     eax, eax
        jnz      .reply_done
        mov      ecx, [ebx + Message.sender_len]                ; with its NUL
        cmp      ecx, 256
        ja       .reply_done
        mov      esi, [ebx + Message.sender_ptr]
        lea      edi, [ebp + ActionJob.mention]
        cld
        rep      movsb

.reply_done:
        pop      ebx

; typed text is cp866, the server wants UTF-8
.text:
        mov      esi, input_text
        mov      ecx, [send_input_box.size]
        lea      edi, [ebp + ActionJob.text]
        call     cp866_to_utf8
        lea      esi, [ebp + ActionJob.text]
        sub      edi, esi
        mov      [ebp + ActionJob.text_len], edi

        mov      ecx, edi
        call     choose_send_txn
        mov      [ebp + ActionJob.txn], eax

; show the message at once, as a pending local echo
        sub      esp, sizeof.Message
        mov      dword [esp + Message.origin_ts], 0                             ; set when the server confirms it
        mov      dword [esp + Message.flags], MESSAGE_FLAG_PENDING
        mov      dword [esp + Message.edit_ts], 0
        mov      dword [esp + Message.edit_ts + 4], 0
        mov      dword [esp + Message.media_ptr], 0
        mov      dword [esp + Message.mentions], 0
        mov      [esp + Message.txn_id], eax
        mov      byte  [esp + Message.event_id], 0
        mov      dword [esp + Message.sender_ptr], user_id_buf
        mov      eax, [user_id_len]
        mov      [esp + Message.sender_len], eax
        mov      [esp + Message.body_ptr], esi
        mov      eax, [ebp + ActionJob.text_len]
        mov      [esp + Message.body_len], eax
        lea      esi, [ebp + ActionJob.event_id]
        lea      edi, [esp + Message.reply_to]
        call     copy_asciiz
        mov      esi, esp
        call     append_message_to_room
        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM
        add      esp, sizeof.Message
        call     release_state_lock

        call     action_push
        mov      dword [compose_mode], COMPOSE_NONE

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


;;============================================================================;;
; send_restore ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Puts a failed message, or edit, back in the empty input box if its room is ;;
;? open. Otherwise it stays marked "not sent" or "edit not saved".            ;;
;;============================================================================;;
send_restore:
        pusha
        call     acquire_state_lock
        cmp      dword [send_restore_len], 0
        je       .unlock
        cmp      dword [send_input_box.size], 0
        jne      .done
        cmp      dword [compose_mode], 0
        jne      .done

        mov      eax, send_restore_room
        call     find_room_by_id
        test     ebx, ebx
        jz       .done
        cmp      ebx, [active_room_ptr]
        jne      .done
        mov      ebp, ebx                       ; room
        cmp      dword [send_restore_kind], ACTION_EDIT
        je       .edit

        mov      edi, ebx                       ; room
        mov      eax, [send_restore_txn]
        call     find_pending_message
        test     ebx, ebx
        jz       .done                          ; sync confirmed it after all
        mov      esi, ebx
        mov      ebx, edi
        call     remove_message

        mov      esi, send_restore_text
        mov      ecx, [send_restore_len]
        mov      edi, input_text
        call     utf8_to_cp866
        sub      edi, input_text
        mov      [send_input_box.size], edi
        mov      [send_input_box.pos], edi

; sending it again reuses its transaction ID
        mov      [send_retry_len], ecx
        mov      eax, [send_restore_txn]
        mov      [send_retry_txn], eax
        mov      edi, send_retry_text
        cld
        rep      movsb
        mov      dword [input_dirty], 1

; a reply: reply mode again, if its message is still there
        cmp      byte [send_restore_event], 0
        je       .done
        mov      ebx, ebp
        mov      eax, send_restore_event
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .done
        call     message_can_reply
        test     eax, eax
        jz       .done
        lea      esi, [ebp + Room.id]
        mov      edi, compose_room_id
        call     copy_asciiz
        mov      esi, send_restore_event
        mov      edi, compose_event_id
        call     copy_asciiz
        mov      dword [compose_mode], COMPOSE_REPLY
        jmp      .done

; a failed edit: edit mode again, with the edited text
.edit:
        mov      ebx, ebp
        mov      eax, send_restore_event
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .done
        call     message_can_edit
        test     eax, eax
        jz       .done
        and      dword [ebx + Message.flags], not MESSAGE_FLAG_EDIT_FAILED
        call     edit_enter
        mov      esi, send_restore_text
        mov      ecx, [send_restore_len]
        mov      edi, input_text
        call     utf8_to_cp866
        sub      edi, input_text
        mov      [send_input_box.size], edi
        mov      [send_input_box.pos], edi

.done:
        mov      dword [send_restore_len], 0

.unlock:
        call     release_state_lock
        popa
        ret



;;============================================================================;;
;;----------------------------------------------------------------------------;;
; message_menu_open ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Opens the system menu (/sys/develop/menu) for the message under the mouse. ;;
;? The click comes back through the LMENU shared area, see message_menu_poll. ;;
;;============================================================================;;
message_menu_open:
; one menu at a time
        cmp      dword [menu_pid], 0
        je       @f
        call     message_menu_poll
        cmp      dword [menu_pid], 0
        jne      .done
        cmp      dword [dialog_kind], DLG_NONE                  ; its action opened one
        jne      .done

  @@:
        call     message_at_mouse
        test     eax, eax
        jz       .done
        mov      [menu_body_ptr], eax
        call     message_menu_pick_items

; the menu reads its position from LMENU, shared by every app that uses it
        cmp      dword [menu_shm], 0
        jne      @f
        mcall    SF_SYS_MISC, SSF_MEM_OPEN, str_lmenu, LMENU_SIZE, SHM_OPEN_ALWAYS or SHM_WRITE
        test     eax, eax
        jz       .done
        mov      [menu_shm], eax

  @@:
        mov      edi, [menu_shm]
        mcall    SF_MOUSE_GET, SSF_SCREEN_POSITION
        movzx    edx, ax
        shr      eax, 16
        mov      dword [edi], 0                                 ; no item marked
        mov      [edi + 4], eax                                 ; screen x
        mov      [edi + 8], edx                                 ; screen y
        mov      dword [edi + 12], 0                            ; open down and right

        mcall    SF_FILE, menu_run
        test     eax, eax
        jle      .failed
        mov      [menu_pid], eax
        ret

.failed:
        DEBUGF   1, " !Error: can't start /sys/develop/menu\n"

.done:
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; message_menu_poll ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Once the menu process has ended, reads its click and runs the action.      ;;
;;============================================================================;;
message_menu_poll:
        mcall    SF_SYSTEM, SSF_GET_THREAD_SLOT, [menu_pid]
        test     eax, eax
        jnz      .done                                          ; still open

        mov      dword [menu_pid], 0
        mov      esi, [menu_shm]
        xor      eax, eax
        xchg     eax, [esi]                                     ; clicked line
        test     eax, eax
        jz       .closed
        cmp      eax, [menu_action_count]
        ja       .closed
        mov      edx, [menu_actions]
        mov      eax, [edx + eax * 4 - 4]
        cmp      eax, MENU_ACTION_COPY
        jne      @f
        call     copy_message
        jmp      .closed

  @@:
        cmp      eax, MENU_ACTION_EDIT
        jne      @f
        call     edit_start
        jmp      .closed

  @@:
        cmp      eax, MENU_ACTION_REPLY
        jne      @f
        call     reply_start
        jmp      .closed

  @@:
        cmp      eax, MENU_ACTION_DOWNLOAD
        jne      @f
        mov      eax, [menu_body_ptr]
        call     file_download_start
        jmp      .closed

  @@:
        cmp      eax, MENU_ACTION_CANCEL_TRANSFER
        jne      @f
        mov      eax, [menu_body_ptr]
        call     file_cancel
        jmp      .closed

  @@:
        cmp      eax, MENU_ACTION_DELETE
        jne      .closed
        call     delete_ask

.closed:
; the highlight goes back to following the mouse
        call     update_hover

.done:
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; message_menu_pick_items ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks the menu's lines for the message it opens on (menu_body_ptr): Copy,  ;;
;? Reply on sent messages, Download (or Cancel download) on files, Edit and   ;;
;? Delete on our own.                                                         ;;
;;============================================================================;;
message_menu_pick_items:
        pushad
        call     acquire_state_lock
        mov      dword [menu_run_items], str_menu_items
        mov      dword [menu_actions], menu_actions_other
        mov      dword [menu_action_count], 1
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .done
        mov      eax, [menu_body_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       .done

; our file, still uploading: it can be cancelled
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING
        jz       @f
        call     transfer_busy
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_upload_busy
        mov      dword [menu_actions], menu_actions_upload_busy
        mov      dword [menu_action_count], 2
        jmp      .done

  @@:
        call     message_can_reply
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_reply
        mov      dword [menu_actions], menu_actions_reply
        mov      dword [menu_action_count], 2
        call     message_can_download
        test     eax, eax
        jnz      .file
        call     message_can_delete
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_own
        mov      dword [menu_actions], menu_actions_own
        mov      dword [menu_action_count], 3
        call     message_can_edit
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_edit
        mov      dword [menu_actions], menu_actions_edit
        mov      dword [menu_action_count], 4
        jmp      .done

; a file can't be edited
.file:
        call     transfer_busy
        test     eax, eax
        jnz      .file_busy
        mov      dword [menu_run_items], str_menu_items_file
        mov      dword [menu_actions], menu_actions_file
        mov      dword [menu_action_count], 3
        call     message_can_delete
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_own_file
        mov      dword [menu_actions], menu_actions_own_file
        mov      dword [menu_action_count], 4
        jmp      .done

; downloading: Cancel download instead
.file_busy:
        mov      dword [menu_run_items], str_menu_items_file_busy
        mov      dword [menu_actions], menu_actions_file_busy
        mov      dword [menu_action_count], 3
        call     message_can_delete
        test     eax, eax
        jz       .done
        mov      dword [menu_run_items], str_menu_items_own_file_busy
        mov      dword [menu_actions], menu_actions_own_file_busy
        mov      dword [menu_action_count], 4

.done:
        call     release_state_lock
        popad
        ret


;;============================================================================;;
; message_can_edit ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the user may edit a message in the input box: one they may   ;;
;? delete, plain text on one line, at most SEND_INPUT_MAX characters, all     ;;
;? of them in cp866.                                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
message_can_edit:
        push     ecx edx esi edi
        call     message_can_delete
        test     eax, eax
        jz       .done
        xor      eax, eax
        test     dword [ebx + Message.flags], MESSAGE_FLAG_EMOTE or MESSAGE_FLAG_FILE or MESSAGE_FLAG_RICH
        jnz      .done
        mov      edx, [ebx + Message.body_ptr]
        mov      esi, [ebx + Message.body_len]
        dec      esi                                            ; drop the NUL
        jle      .done
        call     utf8_length
        cmp      eax, SEND_INPUT_MAX
        ja       .no

        mov      ecx, esi
        mov      esi, edx
        mov      edi, edit_scratch
        call     utf8_to_cp866

; lossless only if no new '?' came out
        xor      edx, edx

.count_source:
        cmp      byte [esi], '?'
        jne      @f
        inc      edx

  @@:
        inc      esi
        dec      ecx
        jnz      .count_source

        mov      esi, edit_scratch

.check_cp866:
        cmp      esi, edi
        je       .checked
        mov      al, [esi]
        cmp      al, ' '
        jb       .no                                            ; a newline or other control character
        cmp      al, '?'
        jne      @f
        dec      edx

  @@:
        inc      esi
        jmp      .check_cp866

.checked:
        xor      eax, eax
        test     edx, edx
        jnz      .done
        inc      eax
        jmp      .done

.no:
        xor      eax, eax

.done:
        pop      edi esi edx ecx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; edit_start ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Edits the message the menu was opened on: keeps the typed draft and puts   ;;
;? the message's text in the input box.                                       ;;
;;============================================================================;;
edit_start:
        pushad
        call     acquire_state_lock
        mov      ebp, [active_room_ptr]
        test     ebp, ebp
        jz       .unlock
        mov      ebx, ebp
        mov      eax, [menu_body_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       .unlock

; sync may have changed it since the menu opened
        call     message_can_edit
        test     eax, eax
        jz       .unlock
        call     edit_enter

.unlock:
        call     release_state_lock
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; reply_start ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replies to the message the menu was opened on: the input box keeps its     ;;
;? text, the bar above it shows the message.                                  ;;
;;============================================================================;;
reply_start:
        pushad
        call     acquire_state_lock
        mov      ebp, [active_room_ptr]
        test     ebp, ebp
        jz       .unlock
        mov      ebx, ebp
        mov      eax, [menu_body_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       .unlock

; sync may have changed it since the menu opened
        call     message_can_reply
        test     eax, eax
        jz       .unlock

; an edit gives the box back to the draft first
        call     compose_cancel
        lea      esi, [ebp + Room.id]
        mov      edi, compose_room_id
        call     copy_asciiz
        lea      esi, [ebx + Message.event_id]
        mov      edi, compose_event_id
        call     copy_asciiz
        mov      dword [compose_mode], COMPOSE_REPLY
        or       dword [send_input_box.flags], ed_focus

; full redraw: the bar changes the layout
        mov      dword [input_dirty], 1

.unlock:
        call     release_state_lock
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; edit_enter ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Enters edit mode for a message: keeps the typed draft, puts the message's  ;;
;? text in the input box. The caller holds state_lock.                        ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      ebp = Room*                                                           ;;
;;============================================================================;;
edit_enter:
        pushad

; keep the draft, unless an edit already did
        cmp      dword [compose_mode], COMPOSE_EDIT
        je       @f
        mov      ecx, [send_input_box.size]
        mov      [edit_draft_len], ecx
        mov      esi, input_text
        mov      edi, edit_draft
        cld
        rep      movsb

  @@:
        lea      esi, [ebp + Room.id]
        mov      edi, compose_room_id
        call     copy_asciiz
        lea      esi, [ebx + Message.event_id]
        mov      edi, compose_event_id
        call     copy_asciiz

; the text as it is now, to tell if Save changed it
        mov      esi, [ebx + Message.body_ptr]
        mov      ecx, [ebx + Message.body_len]
        dec      ecx                                            ; drop the NUL
        mov      edi, edit_original
        call     utf8_to_cp866
        sub      edi, edit_original
        mov      [edit_original_len], edi

        mov      ecx, edi
        mov      [send_input_box.size], ecx
        mov      [send_input_box.pos], ecx
        mov      esi, edit_original
        mov      edi, input_text
        rep      movsb
        or       dword [send_input_box.flags], ed_focus
        mov      dword [compose_mode], COMPOSE_EDIT

; full redraw: the edit bar changes the layout
        mov      dword [input_dirty], 1
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; edit_save ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Queues the edited text for the worker (action_edit) and dims the message   ;;
;? until it answers, then puts the draft back. Unchanged text just leaves     ;;
;? edit mode; an empty box does nothing.                                      ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
edit_save:
        mov      ecx, [send_input_box.size]
        test     ecx, ecx
        jz       redraw
        cmp      ecx, [edit_original_len]
        jne      .changed
        mov      esi, input_text
        mov      edi, edit_original
        cld
        repe     cmpsb
        je       .done

.changed:
        call     action_slot
        test     ebp, ebp
        jz       redraw
        mov      dword [ebp + ActionJob.kind], ACTION_EDIT
        mov      esi, compose_room_id
        lea      edi, [ebp + ActionJob.room_id]
        call     copy_asciiz
        mov      esi, compose_event_id
        lea      edi, [ebp + ActionJob.event_id]
        call     copy_asciiz

; typed text is cp866, the server wants UTF-8
        mov      esi, input_text
        mov      ecx, [send_input_box.size]
        lea      edi, [ebp + ActionJob.text]
        call     cp866_to_utf8
        lea      esi, [ebp + ActionJob.text]
        sub      edi, esi
        mov      [ebp + ActionJob.text_len], edi
        inc      dword [send_txn_counter]
        mov      eax, [send_txn_counter]
        mov      [ebp + ActionJob.txn], eax

; gone or deleted meanwhile: nothing to save
        call     acquire_state_lock
        mov      eax, compose_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .unlock
        mov      eax, compose_event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .unlock
        test     dword [ebx + Message.flags], MESSAGE_FLAG_DELETED
        jnz      .unlock
        and      dword [ebx + Message.flags], not MESSAGE_FLAG_EDIT_FAILED
        or       dword [ebx + Message.flags], MESSAGE_FLAG_SAVING
        call     action_push

.unlock:
        call     release_state_lock

.done:
        call     compose_cancel
        jmp      redraw


;;============================================================================;;
; compose_target_gone ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the message being edited, or its room, is gone or deleted.   ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
compose_target_gone:
        push     ebx edx
        call     acquire_state_lock
        mov      eax, compose_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .gone
        mov      eax, compose_event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .gone
        test     dword [ebx + Message.flags], MESSAGE_FLAG_DELETED
        jnz      .gone
        xor      eax, eax
        jmp      .done

.gone:
        mov      eax, 1

.done:
        call     release_state_lock
        pop      edx ebx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; compose_cancel ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Leaves edit or reply mode; after an edit the draft comes back in the       ;;
;? input box. The caller redraws the window.                                  ;;
;;============================================================================;;
compose_cancel:
        cmp      dword [compose_mode], COMPOSE_EDIT
        jne      .done
        push     ecx esi edi
        mov      ecx, [edit_draft_len]
        mov      [send_input_box.size], ecx
        mov      [send_input_box.pos], ecx
        mov      esi, edit_draft
        mov      edi, input_text
        cld
        rep      movsb
        pop      edi esi ecx

.done:
        mov      dword [compose_mode], COMPOSE_NONE
        ret


;;============================================================================;;
; message_can_reply ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the user may reply to a message: sent (it has an event ID)   ;;
;? and not deleted.                                                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
message_can_reply:
        xor      eax, eax
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING or MESSAGE_FLAG_DELETED
        jnz      .done
        cmp      byte [ebx + Message.event_id], 0
        je       .done
        inc      eax

.done:
        ret


;;============================================================================;;
; message_can_download ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether a message has a file that can be saved.                      ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
message_can_download:
        xor      eax, eax
        cmp      byte [ebx + Message.event_id], 0               ; a local echo: not yet
        je       .done
        mov      eax, [ebx + Message.media_ptr]
        test     eax, eax
        jz       .done
        cmp      byte [eax + sizeof.MediaInfo], 0       ; the link
        setne    al
        movzx    eax, al

.done:
        ret


;;============================================================================;;
; message_can_delete ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the user may delete a message: our own, sent (it has an      ;;
;? event ID), not deleted already and no edit saving.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
message_can_delete:
        push     edx esi
        xor      eax, eax
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING or MESSAGE_FLAG_DELETED or MESSAGE_FLAG_SAVING
        jnz      .done
        cmp      byte [ebx + Message.event_id], 0
        je       .done
        call     message_is_ours

.done:
        pop      esi edx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; delete_ask ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Asks before deleting the message the menu was opened on: remembers its     ;;
;? room and event ID, then opens the confirmation dialog.                     ;;
;;============================================================================;;
delete_ask:
        pushad
        call     acquire_state_lock
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .unlock
        lea      esi, [ebx + Room.id]
        mov      edi, delete_room_id
        call     copy_asciiz
        mov      eax, [menu_body_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       .unlock

; sync may have changed it since the menu opened
        call     message_can_delete
        test     eax, eax
        jz       .unlock
        lea      esi, [ebx + Message.event_id]
        mov      edi, delete_event_id
        call     copy_asciiz
        xor      eax, eax
        cmp      dword [ebx + Message.media_ptr], 0
        setne    al
        mov      [delete_is_file], eax
        call     release_state_lock

        mov      eax, DLG_DELETE
        call     dialog_open
        call     draw_main_window
        popad
        ret

.unlock:
        call     release_state_lock
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; delete_do_it ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Queues the delete dialog's message for deleting; the dialog shows          ;;
;? "Deleting..." until the worker answers (dialog_job_done).                  ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
delete_do_it:
        call     action_slot
        test     ebp, ebp
        jz       redraw
        mov      dword [ebp + ActionJob.kind], ACTION_DELETE
        mov      esi, delete_room_id
        lea      edi, [ebp + ActionJob.room_id]
        call     copy_asciiz
        mov      esi, delete_event_id
        lea      edi, [ebp + ActionJob.event_id]
        call     copy_asciiz
        call     action_push
        mov      dword [dialog_busy], 1
        jmp      redraw


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; copy_message ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies the text of the message the menu was opened on to the clipboard,    ;;
;? as cp866 text so edit boxes can paste it.                                  ;;
;;============================================================================;;
copy_message:
; find the message again: sync may have moved it since the menu opened
        call     acquire_state_lock
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .unlock
        mov      eax, [menu_body_ptr]
        call     find_message_by_body
        test     ebx, ebx
        jz       .unlock
        call     message_text
        mov      ecx, esi
        mov      esi, edx
        test     ecx, ecx
        jz       .unlock

; slot: header, then one cp866 byte per character at most
        push     ecx esi
        add      ecx, CLIP_HEADER_SIZE
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx
        pop      esi ecx
        test     eax, eax
        jz       .unlock

        mov      dword [eax + 4], CLIP_TYPE_TEXT
        mov      dword [eax + 8], CLIP_ENCODING_CP866
        lea      edi, [eax + CLIP_HEADER_SIZE]
        call     utf8_to_cp866
        call     release_state_lock

        mov      edx, eax
        sub      edi, eax
        mov      [edx], edi                                     ; slot size
        mcall    SF_CLIPBOARD, SSF_WRITE_CB, edi, edx
        mcall    SF_SYS_MISC, SSF_MEM_FREE, edx
        ret

.unlock:
        call     release_state_lock
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; link_open_at_mouse ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Opens the link under the mouse in WebView (/sys/network/webview), which    ;;
;? hands it to an already open WebView if there is one.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if the mouse was on a link, 0 if not                          ;;
;;============================================================================;;
link_open_at_mouse:
        push     ebx ecx edx esi edi
        call     link_at_mouse
        test     eax, eax
        jz       .none

; copy the URL out, from the message as it is now
        mov      edi, eax
        call     acquire_state_lock
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .unlock
        mov      eax, [edi + LinkHit.body_ptr]
        mov      ecx, [ebx + Room.msg_count]
        mov      esi, [ebx + Room.msg_array]

.find_message:
        test     ecx, ecx
        jz       .unlock
        cmp      [esi + Message.body_ptr], eax
        je       .message_found
        add      esi, sizeof.Message
        dec      ecx
        jmp      .find_message

.message_found:
        mov      ecx, [edi + LinkHit.length]
        cmp      ecx, LINK_URL_MAX
        ja       .too_long
        mov      eax, [edi + LinkHit.offset]
        lea      edx, [eax + ecx]
        cmp      edx, [esi + Message.body_len]
        jae      .unlock                                        ; the body changed
        mov      esi, [esi + Message.body_ptr]
        add      esi, eax
        mov      edi, link_url
        cld
        rep      movsb
        mov      byte [edi], 0
        call     release_state_lock

        mcall    SF_FILE, link_run
        test     eax, eax
        jg       .clicked
        DEBUGF   1, " !Error: can't start /sys/network/webview\n"
        jmp      .clicked

.too_long:
        DEBUGF   1, " !Error: link longer than %d characters, not opened\n", LINK_URL_MAX

.unlock:
        call     release_state_lock

.clicked:
        mov      eax, 1
        pop      edi esi edx ecx ebx
        ret

.none:
        xor      eax, eax
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; notify_mentions ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Announces each room with new mentions (Room.notify_pending) through        ;;
;? @notify, if our window is inactive. When it is active the red badge is     ;;
;? enough, so the flags are just cleared.                                     ;;
;;============================================================================;;
notify_mentions:
        pushad
        call     window_is_active
        mov      ebp, eax

.next_room:
        call     acquire_state_lock
        mov      ebx, room_array
        mov      ecx, [room_count]

.scan:
        test     ecx, ecx
        jz       .done
        xor      eax, eax
        xchg     eax, [ebx + Room.notify_pending]
        test     eax, eax
        jz       .skip
        test     ebp, ebp
        jz       .announce

.skip:
        add      ebx, sizeof.Room
        dec      ecx
        jmp      .scan

.announce:
; one at a time: the lock isn't held while @notify starts
        call     notify_build_param
        call     release_state_lock
        mcall    SF_FILE, notify_run
        test     eax, eax
        jg       .next_room
        DEBUGF   1, " !Error: can't start /sys/@notify\n"
        jmp      .next_room

.done:
        call     release_state_lock
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; notify_build_param ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Writes the @notify parameter for a room's mention: the room name as the    ;;
;? title, then "sender: message" of the newest message from someone else,     ;;
;? which is the mention most of the time.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: notify_param                                                          ;;
;;============================================================================;;
notify_build_param:
        push     eax ecx edx esi edi
        mov      edi, notify_param
        mov      byte [edi], '"'
        inc      edi

; title: the room name, or its ID if it has none
        lea      esi, [ebx + Room.name]
        mov      ecx, [ebx + Room.name_len]
        dec      ecx                                            ; drop NUL
        jg       @f
        lea      esi, [ebx + Room.id]
        mov      ecx, [ebx + Room.id_len]

  @@:
        mov      eax, NOTIFY_TITLE_CHARS
        call     notify_append_text
        mov      byte [edi], 10                                 ; ends the title line
        inc      edi

        call     notify_newest_message
        test     eax, eax
        jnz      .sender

; none stored: just say what happened
        mov      esi, str_notify_mention
        mov      ecx, str_notify_mention.size
        mov      eax, NOTIFY_LINE_CHARS
        call     notify_append_text
        jmp      .flags

.sender:
; display name, else the MXID
        push     ebx
        xchg     ebx, eax                                       ; ebx = Message*, eax = Room*
        call     message_sender_name
        mov      ecx, esi
        mov      esi, edx
        mov      eax, NOTIFY_SENDER_CHARS
        call     notify_append_text
        mov      word [edi], ': '
        add      edi, 2

; the message, in what is left of the line
        neg      eax
        add      eax, NOTIFY_LINE_CHARS - 2
        mov      esi, [ebx + Message.body_ptr]
        mov      ecx, [ebx + Message.body_len]
        dec      ecx                                            ; drop NUL
        call     notify_append_text
        pop      ebx

.flags:
; closing quote and flags, with the NUL
        mov      esi, str_notify_flags
        mov      ecx, str_notify_flags.size + 1
        rep      movsb
        pop      edi esi edx ecx eax
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; notify_newest_message ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a room's newest message sent by someone else: not ours, not pending, ;;
;? not deleted, with a sender and a body.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: eax = Message*, or 0 if none                                          ;;
;;============================================================================;;
notify_newest_message:
        push     ecx edx esi edi
        mov      ecx, [ebx + Room.msg_count]
        mov      edx, ecx
        imul     edx, sizeof.Message
        add      edx, [ebx + Room.msg_array]

.prev:
        test     ecx, ecx
        jz       .none
        sub      edx, sizeof.Message
        dec      ecx
        test     dword [edx + Message.flags], MESSAGE_FLAG_DELETED or MESSAGE_FLAG_PENDING
        jnz      .prev
        cmp      dword [edx + Message.body_len], 1                ; lengths include the NUL
        jbe      .prev
        mov      eax, [edx + Message.sender_len]
        cmp      eax, 1
        jbe      .prev

; ours?
        dec      eax
        cmp      eax, [user_id_len]
        jne      .found
        push     ecx
        mov      ecx, eax
        mov      esi, [edx + Message.sender_ptr]
        mov      edi, user_id_buf
        cld
        repe     cmpsb
        pop      ecx
        je       .prev

.found:
        mov      eax, edx
        pop      edi esi edx ecx
        ret

.none:
        xor      eax, eax
        pop      edi esi edx ecx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; notify_append_text ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Appends text to the @notify parameter: in cp866, shortened with "...",     ;;
;? quotes escaped, line breaks and tabs as spaces.                            ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = UTF-8 text                                                      ;;
;>      ecx = length in bytes                                                 ;;
;>      eax = most characters, ELLIPSIS_CHARS .. NOTIFY_LINE_CHARS            ;;
;>      edi = destination                                                     ;;
;< OUT: edi = advanced past the written bytes                                 ;;
;<      eax = characters written                                              ;;
;;============================================================================;;
notify_append_text:
        push     ebx ecx edx esi ebp
        mov      ebp, eax
        xor      ebx, ebx                                       ; 1 if shortened
        mov      edx, esi
        mov      esi, ecx
        call     utf8_length
        cmp      eax, ebp
        jbe      .convert

; too long: keep room for "..."
        mov      eax, ebp
        sub      eax, ELLIPSIS_CHARS
        call     utf8_prefix
        mov      esi, eax
        inc      ebx

.convert:
; cp866 has one byte per character, so it fits notify_scratch
        push     edi
        mov      ecx, esi
        mov      esi, edx
        mov      edi, notify_scratch
        call     utf8_to_cp866
        mov      ecx, edi
        sub      ecx, notify_scratch
        pop      edi
        mov      edx, ecx                                       ; characters
        mov      esi, notify_scratch
        jecxz    .dots

.copy:
        lodsb
        cmp      al, '"'
        jne      @f
        mov      byte [edi], '\'                                ; \" is a quote in the text
        inc      edi
        jmp      .store

  @@:
; a backslash could escape the closing quote
        cmp      al, '\'
        jne      @f
        mov      al, '/'

  @@:
        cmp      al, ' '
        jae      .store
        mov      al, ' '                                        ; line breaks, tabs

.store:
        stosb
        loop     .copy

.dots:
        test     ebx, ebx
        jz       .done
        mov      al, '.'
        mov      ecx, ELLIPSIS_CHARS
        rep      stosb
        add      edx, ELLIPSIS_CHARS

.done:
        mov      eax, edx
        pop      ebp esi edx ecx ebx
        ret

