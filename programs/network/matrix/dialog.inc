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
; dialog_open ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Opens a dialog of the given kind.                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = DLG_*                                                           ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
dialog_open:
        mov      [dialog_kind], eax
        mov      dword [dialog_failed], 0

        cmp      eax, DLG_JOIN
        jne      .done

; clear input and error
        mov      dword [dialog_join_box.size], 0
        mov      dword [dialog_join_box.pos], 0
        mov      byte  [dialog_join_input], 0
        mov      dword [join_error_ptr], 0
        mov      dword [join_error_len], 0

.done:
        ret


;;============================================================================;;
; dialog_close ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Closes any open dialog.                                                    ;;
;;============================================================================;;
dialog_close:
        mov      dword [dialog_kind], DLG_NONE
        ret


;;============================================================================;;
; dialog_compute_layout ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Centers the dialog card on the window and derives the two button rects.    ;;
;;============================================================================;;
dialog_compute_layout:
        mov      dword [dialog_w], DIALOG_W

; height depends on kind
        mov      eax, DIALOG_H_LEAVE
        cmp      dword [dialog_kind], DLG_JOIN
        jne      @f
        mov      eax, DIALOG_H_JOIN

  @@:
        mov      [dialog_h], eax

; left = (xsize - w) / 2
        mov      eax, [xsize]
        sub      eax, [dialog_w]
        sar      eax, 1
        mov      [dialog_left], eax

; top = (ysize - h) / 2
        mov      eax, [ysize]
        sub      eax, [dialog_h]
        sar      eax, 1
        mov      [dialog_top], eax

; button row Y position
        mov      edx, eax
        add      edx, [dialog_h]
        sub      edx, DIALOG_BTN_BOTTOM_MARGIN
        sub      edx, DIALOG_BTN_H
        mov      [dialog_cancel_y], edx
        mov      [dialog_primary_y], edx

; button row X positions
        mov      eax, DIALOG_BTN_W
        shl      eax, 1
        add      eax, DIALOG_BTN_GAP
        mov      ecx, [dialog_w]
        sub      ecx, eax
        sar      ecx, 1
        add      ecx, [dialog_left]
        mov      [dialog_cancel_x], ecx

        add      ecx, DIALOG_BTN_W
        add      ecx, DIALOG_BTN_GAP
        mov      [dialog_primary_x], ecx

; OK only: in the middle
        cmp      dword [dialog_kind], DLG_SEND_ERROR
        jne      @f
        mov      ecx, [dialog_w]
        sub      ecx, DIALOG_BTN_W
        sar      ecx, 1
        add      ecx, [dialog_left]
        mov      [dialog_primary_x], ecx

  @@:

; join-dialog input box geometry
        cmp      dword [dialog_kind], DLG_JOIN
        jne      .no_join_box

        mov      eax, [dialog_left]
        add      eax, DIALOG_PAD
        mov      [dialog_join_box.left], eax

        mov      eax, [dialog_top]
        add      eax, DIALOG_JOIN_BOX_TOP
        mov      [dialog_join_box.top], eax

        mov      dword [dialog_join_box.width], DIALOG_W - DIALOG_PAD * 2

.no_join_box:
        ret


;;============================================================================;;
; dialog_draw_frame ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the border, card, and title of the dialog.                           ;;
;;============================================================================;;
dialog_draw_frame:
        push     eax ebx ecx edx esi ebp

; border
        mov      ebx, [dialog_left]
        dec      ebx
        shl      ebx, 16
        mov      eax, [dialog_w]
        add      eax, 2
        add      ebx, eax

        mov      ecx, [dialog_top]
        dec      ecx
        shl      ecx, 16
        mov      eax, [dialog_h]
        add      eax, 2
        add      ecx, eax

        mov      edx, [color_line]
        mcall    SF_DRAW_RECT, ebx, ecx, edx

; card
        mov      ebx, [dialog_left]
        shl      ebx, 16
        mov      eax, [dialog_w]
        add      ebx, eax

        mov      ecx, [dialog_top]
        shl      ecx, 16
        mov      eax, [dialog_h]
        add      ecx, eax

        mov      edx, [color_bg]
        mcall    SF_DRAW_RECT, ebx, ecx, edx

; title text
        mov      edx, str_dg_leave_title
        mov      esi, str_dg_leave_title.size
        cmp      dword [dialog_kind], DLG_JOIN
        jne      @f
        mov      edx, str_dg_join_title
        mov      esi, str_dg_join_title.size

  @@:
        cmp      dword [dialog_kind], DLG_DELETE
        jne      @f
        mov      edx, str_dg_delete_title
        mov      esi, str_dg_delete_title.size
        cmp      dword [delete_is_file], 0
        je       @f
        mov      edx, str_dg_delete_file_title
        mov      esi, str_dg_delete_file_title.size

  @@:
        cmp      dword [dialog_kind], DLG_REPLACE
        jne      @f
        mov      edx, str_dg_replace_title
        mov      esi, str_dg_replace_title.size

  @@:
        cmp      dword [dialog_kind], DLG_SEND_FILE
        jne      @f
        mov      edx, str_dg_send_file_title
        mov      esi, str_dg_send_file_title.size

  @@:
        cmp      dword [dialog_kind], DLG_SEND_ERROR
        jne      @f
        mov      edx, str_dg_send_error_title
        mov      esi, str_dg_send_error_title.size

  @@:
        cmp      dword [dialog_kind], DLG_QUIT
        jne      @f
        mov      edx, str_dg_quit_title
        mov      esi, str_dg_quit_title.size

  @@:
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_TITLE_TOP
        add      ecx, eax
        mov      ebp, [color_txt]
        call     draw_text_bold

        pop      ebp esi edx ecx ebx eax
        ret


;;============================================================================;;
; dialog_draw_leave_body ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the leave-dialog body: a static question, the room name, then        ;;
;? "Leaving..." or the error.                                                 ;;
;;============================================================================;;
dialog_draw_leave_body:
        push     eax ebx ecx edx esi edi ebp

; static line
        mov      edx, str_dg_leave_body1
        mov      esi, str_dg_leave_body1.size
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_BODY_TOP
        add      ecx, eax
        mov      ebp, [color_txt_secondary]
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

; room name (called under the lock by draw_main_window)
        mov      eax, leave_room_id
        call     find_room_by_id
        test     ebx, ebx
        jz       .status

        lea      edx, [ebx + Room.name]
        mov      esi, [ebx + Room.name_len]
        test     esi, esi
        jz       .status
        dec      esi
        test     esi, esi
        jz       .status

        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_BODY_TOP + SENDER_LINE_H + 4
        add      ecx, eax

        mov      eax, DIALOG_LEAVE_NAME_CHARS
        mov      ebx, COLOR_TXT_ACCENT
        mov      dword [dte_bold], 1
        call     draw_text_ellipsized
        mov      dword [dte_bold], 0

; the "?" follows the characters drawn
        mov      edi, eax
        imul     edi, FONT_CHAR_W
        add      edi, BOLD_X_OFFSET
        shl      edi, 16
        add      ecx, edi
        mcall    SF_DRAW_TEXT, ecx, [color_txt_secondary], str_question_mark, str_question_mark.size

.status:
        mov      edx, str_dg_leaving
        mov      esi, str_dg_leaving.size
        mov      ebp, [color_txt_secondary]
        cmp      dword [dialog_busy], 0
        jne      @f
        cmp      dword [dialog_failed], 0
        je       .done
        mov      edx, str_dg_leave_failed
        mov      esi, str_dg_leave_failed.size
        mov      ebp, COLOR_TXT_ERROR

  @@:
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_LEAVE_STATUS_TOP
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

.done:
        pop      ebp edi esi edx ecx ebx eax
        ret


;;============================================================================;;
; dialog_draw_delete_body ;///////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the delete-dialog body: the message's first line, or a file's icon   ;;
;? and name, then "Deleting..." or the error if the last try failed.          ;;
;;============================================================================;;
dialog_draw_delete_body:
        pushad

; the message, looked up again (called under the lock by draw_main_window)
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .error_line
        mov      eax, delete_event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .error_line
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_BODY_TOP
        add      ecx, eax
        mov      eax, DIALOG_DELETE_TEXT_CHARS

; a file: its icon and name, as in replies
        cmp      dword [ebx + Message.media_ptr], 0
        je       .text
        mov      edx, [color_bg]
        call     draw_file_ref
        jmp      .error_line

.text:
        push     eax
        mov      edx, [ebx + Message.body_ptr]
        mov      esi, [ebx + Message.body_len]
        dec      esi                                            ; drop NUL
        pop      eax
        jle      .error_line
        call     text_first_line
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized

.error_line:
        mov      edx, str_dg_deleting
        mov      esi, str_dg_deleting.size
        mov      ebp, [color_txt_secondary]
        cmp      dword [dialog_busy], 0
        jne      .status
        cmp      dword [dialog_failed], 0
        je       .done
        mov      edx, str_dg_delete_failed
        mov      esi, str_dg_delete_failed.size
        mov      ebp, COLOR_TXT_ERROR

.status:
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_DELETE_ERR_TOP
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

.done:
        popad
        ret


;;============================================================================;;
; dialog_draw_join_body ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the join-dialog body: a prompt label and the edit box.               ;;
;;============================================================================;;
dialog_draw_join_body:
        push     eax ebx ecx edx esi ebp

; prompt label
        mov      edx, str_dg_join_prompt
        mov      esi, str_dg_join_prompt.size
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_BODY_TOP
        add      ecx, eax
        mov      ebp, [color_txt_secondary]
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

; input box
        or       dword [dialog_join_box.flags], ed_focus
        push     dword dialog_join_box
        call     [edit_box_draw]

; "Joining..." while busy, else the error, if any
        mov      edx, str_dg_joining
        mov      esi, str_dg_joining.size
        mov      ebp, [color_txt_secondary]
        cmp      dword [dialog_busy], 0
        jne      .status
        mov      edx, [join_error_ptr]
        test     edx, edx
        jz       .done
        mov      esi, [join_error_len]
        mov      ebp, COLOR_TXT_ERROR

.status:
        mov      ecx, [dialog_left]
        add      ecx, DIALOG_PAD
        shl      ecx, 16
        mov      eax, [dialog_top]
        add      eax, DIALOG_JOIN_ERR_TOP
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

.done:
        pop      ebp esi edx ecx ebx eax
        ret


;;============================================================================;;
; dialog_draw_buttons ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the Cancel and primary buttons with centered labels: the primary     ;;
;? one alone for the send error.                                              ;;
;;============================================================================;;
dialog_draw_buttons:
        push     eax ebx ecx edx esi edi ebp
        cmp      dword [dialog_kind], DLG_SEND_ERROR
        je       .primary                                       ; OK only

; cancel button
        mov      ecx, [dialog_cancel_x]
        shl      ecx, 16
        add      ecx, DIALOG_BTN_W
        mov      edx, [dialog_cancel_y]
        shl      edx, 16
        add      edx, DIALOG_BTN_H
        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_DIALOG_CANCEL_ID, [color_btn]

        mov      eax, str_dg_cancel.size
        imul     eax, FONT_CHAR_W
        mov      ecx, DIALOG_BTN_W
        sub      ecx, eax
        sar      ecx, 1
        add      ecx, [dialog_cancel_x]
        shl      ecx, 16
        mov      eax, [dialog_cancel_y]
        add      eax, (DIALOG_BTN_H - 16) / 2
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, [color_btn_text], str_dg_cancel, str_dg_cancel.size

; primary button (leave, delete, replace, send, OK, close or join)
.primary:
        mov      ebx, COLOR_BTN_LEAVE
        mov      edx, str_dg_leave_confirm
        mov      esi, str_dg_leave_confirm.size
        mov      ebp, COLOR_BTN_LEAVE_TEXT
        cmp      dword [dialog_kind], DLG_DELETE
        jne      @f
        mov      edx, str_dg_delete_confirm
        mov      esi, str_dg_delete_confirm.size

  @@:
        cmp      dword [dialog_kind], DLG_REPLACE
        jne      @f
        mov      edx, str_dg_replace_confirm
        mov      esi, str_dg_replace_confirm.size

  @@:
        cmp      dword [dialog_kind], DLG_SEND_FILE
        jne      @f
        mov      ebx, COLOR_BTN_JOIN_CONFIRM
        mov      edx, str_dg_send_file_confirm
        mov      esi, str_dg_send_file_confirm.size
        mov      ebp, COLOR_BTN_JOIN_CONFIRM_TEXT

  @@:
        cmp      dword [dialog_kind], DLG_SEND_ERROR
        jne      @f
        mov      ebx, COLOR_BTN_JOIN_CONFIRM
        mov      edx, str_dg_ok
        mov      esi, str_dg_ok.size
        mov      ebp, COLOR_BTN_JOIN_CONFIRM_TEXT

  @@:
        cmp      dword [dialog_kind], DLG_QUIT
        jne      @f
        mov      edx, str_dg_quit_confirm                       ; red, like Leave
        mov      esi, str_dg_quit_confirm.size

  @@:
        cmp      dword [dialog_kind], DLG_JOIN
        jne      .primary_picked
        mov      ebx, COLOR_BTN_JOIN_CONFIRM
        mov      edx, str_dg_join_confirm
        mov      esi, str_dg_join_confirm.size
        mov      ebp, COLOR_BTN_JOIN_CONFIRM_TEXT

.primary_picked:
        push     edx esi ebp

        mov      ecx, [dialog_primary_x]
        shl      ecx, 16
        add      ecx, DIALOG_BTN_W
        mov      edx, [dialog_primary_y]
        shl      edx, 16
        add      edx, DIALOG_BTN_H
        mov      esi, ebx
        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_DIALOG_PRIMARY_ID, esi

        pop      ebp esi edx

; center the label on the button
        mov      eax, esi
        imul     eax, FONT_CHAR_W
        mov      ecx, DIALOG_BTN_W
        sub      ecx, eax
        sar      ecx, 1
        add      ecx, [dialog_primary_x]
        shl      ecx, 16
        mov      eax, [dialog_primary_y]
        add      eax, (DIALOG_BTN_H - 16) / 2
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi

        pop      ebp edi esi edx ecx ebx eax
        ret


;;============================================================================;;
; dialog_draw ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the currently-open dialog, if any.                                   ;;
;;============================================================================;;
dialog_draw:
        cmp      dword [dialog_kind], DLG_NONE
        jz       .done

        call     dialog_compute_layout
        call     dialog_draw_frame

        cmp      dword [dialog_kind], DLG_JOIN
        je       .join_body
        cmp      dword [dialog_kind], DLG_DELETE
        je       .delete_body
        cmp      dword [dialog_kind], DLG_REPLACE
        je       .replace_body
        cmp      dword [dialog_kind], DLG_SEND_FILE
        je       .send_file_body
        cmp      dword [dialog_kind], DLG_SEND_ERROR
        je       .send_error_body
        cmp      dword [dialog_kind], DLG_QUIT
        je       .quit_body
        call     dialog_draw_leave_body
        jmp      .buttons

.replace_body:
        call     dialog_draw_replace_body
        jmp      .buttons

.send_file_body:
        call     dialog_draw_send_file_body
        jmp      .buttons

.send_error_body:
        call     dialog_draw_send_error_body
        jmp      .buttons

.quit_body:
        call     dialog_draw_quit_body
        jmp      .buttons

.delete_body:
        call     dialog_draw_delete_body
        jmp      .buttons

.join_body:
        call     dialog_draw_join_body

.buttons:
        call     dialog_draw_buttons

.done:
        ret


;;============================================================================;;
; dialog_handle_key ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Processes a key event while a dialog is up.                                ;;
;?   Esc   -> cancel                                                          ;;
;?   Enter -> confirm                                                         ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ah = key code                                                         ;;
;< OUT: jumps to mainloop if the key was not consumed, otherwise to redraw    ;;
;<      or to the dialog's confirm action.                                    ;;
;;============================================================================;;
dialog_handle_key:
; no input while the worker runs the dialog's job
        cmp      dword [dialog_busy], 0
        jne      mainloop

; forward to the edit box first (if join)
        cmp      dword [dialog_kind], DLG_JOIN
        jne      .check_special

        push     dword dialog_join_box
        call     [edit_box_key]

.check_special:
        cmp      ah, KEY_ESC
        je       .cancel
        cmp      ah, KEY_ENTER
        je       .confirm
        jmp      mainloop

.cancel:
        call     dialog_close
        jmp      redraw

.confirm:
        mov      eax, [dialog_kind]
        cmp      eax, DLG_LEAVE
        je       .confirm_leave
        cmp      eax, DLG_JOIN
        je       .confirm_join
        cmp      eax, DLG_DELETE
        je       delete_do_it
        cmp      eax, DLG_REPLACE
        je       replace_do_it
        cmp      eax, DLG_SEND_FILE
        je       send_file_do_it
        cmp      eax, DLG_SEND_ERROR
        je       .cancel
        cmp      eax, DLG_QUIT
        je       exit
        jmp      mainloop

.confirm_leave:
        jmp      leave_do_it

.confirm_join:
; no point opening a dialog on an empty string
        cmp      dword [dialog_join_box.size], 0
        jne      join_do_it

        mov      dword [join_error_ptr], str_dg_join_empty_err
        mov      eax, str_dg_join_empty_err.size
        mov      [join_error_len], eax
        jmp      redraw


;;============================================================================;;
; dialog_handle_button ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Processes a button click while a dialog is up.                             ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ah = button ID                                                        ;;
;< OUT: jumps to mainloop if the button was not consumed, otherwise to redraw ;;
;<      or to the dialog's confirm action.                                    ;;
;;============================================================================;;
dialog_handle_button:
        cmp      dword [dialog_busy], 0
        jne      mainloop
        cmp      ah, BTN_DIALOG_CANCEL_ID
        je       .cancel
        cmp      ah, BTN_DIALOG_PRIMARY_ID
        je       .confirm
        jmp      mainloop

.cancel:
        call     dialog_close
        jmp      redraw

.confirm:
        mov      eax, [dialog_kind]
        cmp      eax, DLG_LEAVE
        je       .confirm_leave
        cmp      eax, DLG_JOIN
        je       .confirm_join
        cmp      eax, DLG_DELETE
        je       delete_do_it
        cmp      eax, DLG_REPLACE
        je       replace_do_it
        cmp      eax, DLG_SEND_FILE
        je       send_file_do_it
        cmp      eax, DLG_SEND_ERROR
        je       .cancel
        cmp      eax, DLG_QUIT
        je       exit
        jmp      mainloop

.confirm_leave:
        jmp      leave_do_it

.confirm_join:
        cmp      dword [dialog_join_box.size], 0
        jne      .confirm_join_go

        mov      dword [join_error_ptr], str_dg_join_empty_err
        mov      eax, str_dg_join_empty_err.size
        mov      [join_error_len], eax
        jmp      redraw

.confirm_join_go:
        jmp      join_do_it


;;============================================================================;;
; dialog_handle_mouse ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Routes mouse events to the dialog's edit box, if any.                      ;;
;;============================================================================;;
dialog_handle_mouse:
        cmp      dword [dialog_busy], 0
        jne      .done
        cmp      dword [dialog_kind], DLG_JOIN
        jne      .done

        push     dword dialog_join_box
        call     [edit_box_mouse]

.done:
        ret


;;============================================================================;;
; dialog_job_done ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Takes the worker's answer to the open dialog's job: closes the dialog on   ;;
;? success, otherwise shows its error.                                        ;;
;;----------------------------------------------------------------------------;;
;? Event handler, entered with jmp; it never returns.                         ;;
;;============================================================================;;
dialog_job_done:
        mov      dword [action_result_ready], 0
        mov      dword [dialog_busy], 0
        cmp      dword [action_result], 0
        jne      .failed
        call     dialog_close
        jmp      redraw

.failed:
        mov      dword [dialog_failed], 1
        jmp      redraw
