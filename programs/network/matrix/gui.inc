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
; layout_compute ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Translates window dimensions into named layout parameters.                 ;;
;;============================================================================;;
layout_compute:

; chat text X
        mov     eax, SIDEBAR_WIDTH
        add     eax, CHAT_LEFT_MARGIN
        mov     [chat_text_x], eax

; wrap width in chars
        mov     ecx, [xsize]                                    ; window width
        sub     ecx, eax
        sub     ecx, SCROLLBAR_WIDTH + CHAT_RIGHT_MARGIN        ; available width
        test    ecx, ecx
        jns     .wrap_ok
        xor     ecx, ecx                                        ; no space for chat text

.wrap_ok:
        mov     eax, ecx
        xor     edx, edx
        mov     ecx, FONT_CHAR_W
        div     ecx
        test    eax, eax
        jnz     .wrap_min_ok
        mov     eax, 1                                          ; minimum 1 char per line

.wrap_min_ok:
        mov     [chat_wrap_chars], eax

; visible chat height in pixels
        mov     eax, INPUTBOX_TOP
        sub     eax, CHAT_TOP_MARGIN
        test    eax, eax
        jns     .vis_ok
        xor     eax, eax

.vis_ok:
        mov     [chat_visible_h], eax
        ret


;;============================================================================;;
; draw_sender ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a message's sender name.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      edi = Y pixel                                                         ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_sender:
        push    ebx esi edx ecx edi eax

        mov     edx, [ebx + Message.sender_ptr]
        mov     esi, [ebx + Message.sender_len]
        test    esi, esi
        jz      .done
        dec     esi                                             ; drop trailing NUL
        test    esi, esi
        jz      .done

        mov     eax, [chat_wrap_chars]
        cmp     esi, eax
        jbe     .full

; truncate the sender name to fit the wrap width
        sub     eax, 3
        jns     @f
        xor     eax, eax
  @@:
        test    eax, eax
        jz      .dots_only

        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        mov     esi, eax                                        ; length
        mcall   SF_DRAW_TEXT, ecx, 0x00444499, edx, esi

; draw ellipsis at the end of the truncated name
        imul    eax, FONT_CHAR_W
        add     eax, [chat_text_x]
        shl     eax, 16
        add     eax, edi
        mov     ecx, eax
        mcall   SF_DRAW_TEXT, ecx, 0x00444499, str_ellipsis, 3
        jmp     .done

.dots_only:
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        mcall   SF_DRAW_TEXT, ecx, 0x00444499, str_ellipsis, 3
        jmp     .done

.full:
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        mcall   SF_DRAW_TEXT, ecx, 0x00444499, edx, esi

.done:
        pop     eax edi ecx edx esi ebx
        ret



draw_login_window:
        mcall    SF_REDRAW, SSF_BEGIN_DRAW

; draw window
        mcall    SF_CREATE_WINDOW, <100, WIN_W>, <100, WIN_H>, 0x34FFFFFF, 0, str_title

; get current window dimensions
        mcall    SF_THREAD_INFO, thread_info, -1
        mov      eax, [thread_info.box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.box.height]
        mov      [ysize], eax

; center the fields horizontally
        mov      eax, [xsize]
        sub      eax, LOGIN_FIELD_WIDTH
        sar      eax, 1
        mov      [user_input_box.left], eax
        mov      [pass_input_box.left], eax

; position the fields vertically
        mov      edi, [ysize]
        sub      edi, LOGIN_HEADING_GAP + LOGIN_LABEL_GAP * 2 + LOGIN_FIELD_GAP * 2
        sar      edi, 1
        add      edi, LOGIN_FORM_TOP_MARGIN

; heading, centered by its approximate text width
        mov      eax, str_login_heading.size
        imul     eax, FONT_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, 0x000000, str_login_heading, str_login_heading.size + 1

        add      edi, LOGIN_HEADING_GAP

; "Username" label
        mov      ecx, [user_input_box.left]
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, 0x00666666, str_username_label, str_username_label.size + 1

        add      edi, LOGIN_LABEL_GAP
        mov      [user_input_box.top], edi

        add      edi, LOGIN_FIELD_GAP

; "Password" label
        mov      ecx, [pass_input_box.left]
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, 0x00666666, str_password_label, str_password_label.size + 1

        add      edi, LOGIN_LABEL_GAP
        mov      [pass_input_box.top], edi

        add      edi, LOGIN_FIELD_GAP
        mov      [login_button_top], edi

; draw login form
        push     dword user_input_box
        call     [edit_box_draw]

        push     dword pass_input_box
        call     [edit_box_draw]

; draw login button, centered under the fields
        mov      ecx, [xsize]
        sub      ecx, LOGIN_BUTTON_W
        sar      ecx, 1
        shl      ecx, 16
        add      ecx, LOGIN_BUTTON_W             ; ecx = <X, W>

        mov      edx, [login_button_top]
        shl      edx, 16
        add      edx, LOGIN_BUTTON_H             ; edx = <Y, H>

        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_LOGIN_ID, 0xCCCCCC

; center the label text on the button 
        mov      ecx, [xsize]
        sub      ecx, LOGIN_BUTTON_W
        sar      ecx, 1
        add      ecx, 15
        shl      ecx, 16
        mov      eax, [login_button_top]
        add      eax, 6
        add      ecx, eax

        mcall    SF_DRAW_TEXT, ecx, 0x000000, str_login, str_login.size + 1

; draw the status/error message
        cmp      dword [login_error_flag], 0
        je       .no_status

        mov      eax, [login_status_len]
        imul     eax, FONT_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        shl      ecx, 16
        mov      eax, [login_button_top]
        add      eax, LOGIN_BUTTON_H + LOGIN_ERROR_GAP
        add      ecx, eax

        mov      edx, [login_status_ptr]
        mov      esi, [login_status_len]
        mcall    SF_DRAW_TEXT, ecx, 0x00CC0000, edx, esi

.no_status:
        mcall    SF_REDRAW, SSF_END_DRAW
        ret


draw_main_window:
        call     acquire_state_lock
        mcall    SF_REDRAW, SSF_BEGIN_DRAW

; draw window
        mcall    SF_CREATE_WINDOW, <100, WIN_W>, <100, WIN_H>, 0x34FFFFFF, 0, str_title

; get current window dimensions
        mcall    SF_THREAD_INFO, thread_info, -1
        mov      eax, [thread_info.box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.box.height]
        mov      [ysize], eax

        mov     eax, [active_room]
        call    find_room_by_index
        mov     [active_room_ptr], ebx


; ----------------------------
; SCROLLBAR
;-----------------------------

; calculate scrollbar position and size
        mov      eax, [xsize]
        sub      eax, SCROLLBAR_WIDTH + 8
        mov      [chat_scrollbar.x_pos], ax

        mov      eax, [ysize]
        sub      eax, TOP_Y + INPUTBOX_HEIGHT + MESSAGE_BLOCK_H
        mov      [chat_scrollbar.y_size], ax

; calculate visible messages
        xor      edx, edx
        mov      ecx, MESSAGE_BLOCK_H + 2
        div      ecx
        mov      [chat_visible_lines], eax
        mov      [chat_scrollbar.cur_area], eax

; get the current room's message count
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .no_active_room_scroll

        mov      eax, [ebx + Room.msg_count]
        jmp      .set_scroll_max

.no_active_room_scroll:
        xor      eax, eax

.set_scroll_max:
        mov      [chat_total_lines], eax
        mov      [chat_scrollbar.max_area], eax

        cmp      eax, [chat_visible_lines]               ; scrollbar needed?
        jbe      .sidebar

; Keep it within bounds
        mov      ecx, [chat_scroll_offset]
        add      ecx, [chat_visible_lines]
        cmp      ecx, eax
        jbe      @f
        mov      ecx, eax
        sub      ecx, [chat_visible_lines]
        mov      [chat_scroll_offset], ecx

  @@:
        mov      ecx, [chat_scroll_offset]
        mov      [chat_scrollbar.position], ecx

; draw scrollbar
        push     dword chat_scrollbar
        call     [scrollbar_draw]


; ----------------------------
; SIDEBAR
;-----------------------------

.sidebar:
; draw sidebar background
        mcall    SF_DRAW_RECT, <0, 150>, <0, WIN_H>, 0x00E0E0E0  ; Light grey

        mov      ebx, room_array             
        mov      ecx, [room_count]           
        test     ecx, ecx                    ; no rooms - skip straight to chat area
        jz       .rooms_done
        mov      edi, 30                     ; Y coordinate for the first button
        xor      ebp, ebp                    ; ebp = room index - this room's button ID

.draw_rooms:
        pusha                           

        mov      esi, 0x00D0D0D0             ; default button color (light grey)
        cmp      ebx, [active_room_ptr]      ; active room?    
        jne      .color_set
        mov      esi, 0x00FFFFFF             ; white for active room

.color_set:
; draw room button
        push     ebx
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, 25                     ; <Y, 25>
        mov      edx, ebp
        add      edx, ROOM_BUTTON_ID_BASE    ; button ID = base + room index   
        
        mcall    SF_DEFINE_BUTTON, <0, 150>, ecx, edx, esi 
        pop      ebx

; draw room name
        push     ebx
        
        lea      edx, [ebx + Room.name]
        mov      esi, [ebx + Room.name_len]
        
        mov      ecx, 10                     ; X coordinate
        shl      ecx, 16
        add      ecx, edi                    ; Y coordinate
        add      ecx, 6

        mcall    SF_DRAW_TEXT, ecx, 0x000000, edx, esi 
        
        pop      ebx
        
        popa                            

        add      ebx, sizeof.Room            ; next room
        add      edi, ROOM_BUTTON_H          ; update the Y coordinate for the next button
        inc      ebp                         ; next room's index/button ID
        dec      ecx                         
        jnz      .draw_rooms


; ----------------------------
; MAIN CHAT AREA
;-----------------------------

.rooms_done:
; display chat text
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .chat_done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx                       ; no messages?
        jz       .chat_done

        mov      eax, [chat_scroll_offset]
        sub      ecx, eax                       ; remaining messages to draw
        jle      .chat_done

; advance the pointer to the first message to draw
        mov      ebx, [ebx + Room.msg_array]
        imul     eax, sizeof.Message
        add      ebx, eax

        cmp      ecx, [chat_visible_lines]      ; more messages than visible lines?
        jbe      @f
        mov      ecx, [chat_visible_lines]

  @@:
        mov      edi, 30                        ; starting Y coordinate for the chat timeline

.msg_loop:
        pusha

; draw sender name
        mov      edx, [ebx + Message.sender_ptr]
        mov      esi, [ebx + Message.sender_len]

        push     ebx
        mov      ecx, 170                    ; X coordinate
        shl      ecx, 16                     
        add      ecx, edi                    ; Y coordinate

        mcall    SF_DRAW_TEXT, ecx, 0x00444499, edx, esi
        pop      ebx

        add      edi, 12                     ; shift down 12 pixels

; draw message body
        mov      edx, [ebx + Message.body_ptr]
        mov      esi, [ebx + Message.body_len]

        push     ebx
        mov      ecx, 170                    ; X coordinate
        shl      ecx, 16
        add      ecx, edi                    ; Y coordinate

        mcall    SF_DRAW_TEXT, ecx, 0x00000000, edx, esi
        pop      ebx

        test     dword [ebx + Message.flags], MESSAGE_FLAG_EDITED
        jz       .no_edited_marker
        mov      ecx, [ebx + Message.body_len]
        dec      ecx
        imul     ecx, FONT_CHAR_W
        add      ecx, 170
        shl      ecx, 16
        add      ecx, edi
        mcall    SF_DRAW_TEXT, ecx, 0x00000000, str_message_edited, str_message_edited.size

.no_edited_marker:

        popa

        add      ebx, sizeof.Message         ; next message
        add      edi, MESSAGE_BLOCK_H        ; update the Y coordinate for the next message
        dec      ecx
        jnz      .msg_loop

.chat_done:
; draw sync button
        mcall    SF_DEFINE_BUTTON, <530, 60>, <380, 20>, BTN_SYNC_ID, 0xCCCCCC
        mcall    SF_DRAW_TEXT, <545, 386>, 0x000000, str_sync, str_sync.size + 1

; draw send button
        mcall    SF_DEFINE_BUTTON, <530, 60>, <410, 20>, BTN_SEND_ID, 0xCCCCCC
        mcall    SF_DRAW_TEXT, <545, 416>, 0x000000, str_send, str_send.size + 1

; draw edit box
        push     dword send_input_box
        call     [edit_box_draw]

        mcall    SF_REDRAW, SSF_END_DRAW
        call     release_state_lock
        ret


sync_clicked:
        DEBUGF   1, " . sync worker is running\n"
        call     draw_main_window
        jmp      mainloop


login_clicked:
        call     matrix_login
        test     eax, eax
        jnz      .show_error

        DEBUGF   1, " . Uploading filters and fetching filter id...\n"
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
        mov      [current_window], 1            ; change login window to main window
        call     draw_main_window
        call     start_sync_worker
        ret

.show_error:
        mov      dword [pass_input_box.size], 0
        mov      dword [pass_input_box.pos], 0

        call     draw_login_window
        ret


send_clicked:
        mov      ecx, [send_input_box.size]
        test     ecx, ecx                       ; input empty?
        jz       .clear_and_draw

        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz      .clear_and_draw

        mov      esi, input_text
        mov      ecx, [send_input_box.size]
        call     matrix_send_message
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: failed to send message\n"
        jmp      .clear_and_draw

  @@:
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .clear_and_draw

; add the message to the room's own history
        sub      esp, sizeof.Message
        mov      dword [esp + Message.sender_ptr], str_you
        mov      dword [esp + Message.sender_len], str_you.size
        mov      dword [esp + Message.body_ptr], input_text
        mov      eax, [send_input_box.size]
        mov      [esp + Message.body_len], eax
        lea      esi, [send_context + network_context.ctx_event_id]
        lea      edi, [esp + Message.event_id]
        call     copy_asciiz

; if sync already added this event, skip the local echo
        mov      ebx, [active_room_ptr]
        lea      eax, [esp + Message.event_id]
        test     byte [eax], byte 0xFF
        jz       .skip_local_echo            ; empty event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jnz      .skip_local_echo

        mov      esi, esp
        mov      ebx, [active_room_ptr]
        call     append_message_to_room

.skip_local_echo:
        call     release_state_lock
        add      esp, sizeof.Message
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: could not append sent message\n"

  @@:
; display the latest messages
        call     acquire_state_lock
        mov      ecx, [ebx + Room.msg_count]
        mov      eax, [chat_visible_lines]
        cmp      ecx, eax                       ; more messages than visible lines?
        jbe      .send_state_done
        sub      ecx, eax                       ; max scroll offset
        mov      [chat_scroll_offset], ecx

.send_state_done:
        call     release_state_lock

.clear_and_draw:
        mov      [send_input_box.size], 0
        mov      [send_input_box.pos], 0
        push     dword send_input_box
        call     [edit_box_draw]
        
        call     redraw
        
        jmp      mainloop


;;============================================================================;;
; find_room_by_index ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds a room by its position in room_array                                 ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = room index                                                      ;;
;< OUT: ebx = Room* if in range, else 0                                       ;;
;;============================================================================;;
find_room_by_index:
        cmp      eax, [room_count]
        jae      .not_found

        mov      ebx, eax
        imul     ebx, sizeof.Room
        add      ebx, room_array
        ret

.not_found:
        xor      ebx, ebx
        ret

