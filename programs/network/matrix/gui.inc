;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              Matrix Client for KolibriOS                    ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


draw_window:
        mcall    SF_REDRAW, SSF_BEGIN_DRAW

; draw window
        mcall    SF_CREATE_WINDOW, <100, WIN_W>, <100, WIN_H>, 0x34FFFFFF, 0, str_title

; get current window dimensions
        mcall    SF_THREAD_INFO, thread_info, -1
        mov      eax, [thread_info.box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.box.height]
        mov      [ysize], eax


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
        mov      ebx, room_array
        mov      ecx, [room_count]

.find_active_room_scroll:
        mov      eax, [ebx + Room.id]
        cmp      eax, [active_room]                     ; active room?
        je       .found_active_room_scroll
        add      ebx, sizeof.Room
        dec      ecx
        jnz      .find_active_room_scroll
        xor      eax, eax
        jmp      .set_scroll_max

.found_active_room_scroll:
        mov      eax, [ebx + Room.msg_count]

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
        mov      edi, 30                     ; Y coordinate for the first button                     

.draw_rooms:
        pusha                           

        mov      esi, 0x00D0D0D0             ; default button color (light grey)
        mov      eax, [ebx + Room.id]
        cmp      [active_room], eax          ; active room?    
        jne      .color_set
        mov      esi, 0x00FFFFFF             ; white for active room

.color_set:
; draw room button
        push     ebx
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, 25                     ; <Y, 25>
        mov      edx, [ebx + Room.id]
        
        mcall    SF_DEFINE_BUTTON, <0, 150>, ecx, edx, esi 
        pop      ebx

; draw room name
        push     ebx
        
        mov      edx, [ebx + Room.name_ptr]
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
        dec      ecx                         
        jnz      .draw_rooms


; ----------------------------
; MAIN CHAT AREA
;-----------------------------

; display chat text
        mov      ebx, room_array
        mov      ecx, [room_count]

.find_active_room:
        mov      eax, [ebx + Room.id]
        cmp      eax, [active_room]             ; active room?
        je       .draw_messages
        add      ebx, sizeof.Room
        dec      ecx
        jnz      .find_active_room
        jmp      .chat_done

.draw_messages:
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

        popa

        add      ebx, sizeof.Message         ; next message
        add      edi, MESSAGE_BLOCK_H        ; update the Y coordinate for the next message
        dec      ecx
        jnz      .msg_loop

.chat_done:
; draw send button
        mcall    SF_DEFINE_BUTTON, <530, 60>, <410, 20>, BTN_SEND_ID, 0xCCCCCC
        mcall    SF_DRAW_TEXT, <545, 416>, 0x000000, str_send, str_send.size + 1

; draw edit box
        push     dword edit1
        call     [edit_box_draw]

        mcall    SF_REDRAW, SSF_END_DRAW
        ret


send_clicked:
        mov      ecx, [edit1.size]
        test     ecx, ecx                       ; input empty?
        jz       .clear_and_draw

        mov      ebx, room_array
        mov      edx, [room_count]
        mov      eax, [active_room]

.find_room:
        cmp      eax, [ebx + Room.id]           ; active room?
        je       .found_room
        add      ebx, sizeof.Room
        dec      edx
        jnz      .find_room
        jmp      .clear_and_draw

.found_room:
        push     ebx
        mov      ecx, [edit1.size]
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, ecx        ; allocate heap memory for the typed text
        pop      ebx
        
        test     eax, eax                   
        jz      .clear_and_draw

; copy the typed text
        mov      edi, eax                               ; destination: heap memory
        mov      esi, input_text                        ; source
        mov      ecx, [edit1.size]
        rep movsb

        push     eax                                    ; string pointer
        push     dword [edit1.size]                     ; string size

        mov      eax, [ebx + Room.msg_count]
        inc      eax
        push     eax                                    ; new message count
        
        imul     eax, sizeof.Message                    ; calculate new array size
        push     ebx
        mcall    SF_SYS_MISC, SSF_MEM_ALLOC, eax        ; allocate new array memory
        pop      ebx

; copy old messages to the new array
        mov      edi, eax                               ; destination: new array
        mov      ecx, [ebx + Room.msg_count]
        imul     ecx, sizeof.Message                    ; calculate size of old array
        test     ecx, ecx
        jz       .skip_copy                             ; no old messages to copy
        
        mov      esi, [ebx + Room.msg_array]            ; source
        rep movsb

.skip_copy:
; add the new message at the end of the array
        mov      dword [edi + Message.sender_ptr], str_you
        mov      dword [edi + Message.sender_len], str_you.size + 1
        
        pop      ecx                            ; new message count
        pop      edx                            ; string size
        pop      esi                            ; string pointer
        
        mov      dword [edi + Message.body_ptr], esi
        mov      dword [edi + Message.body_len], edx

; update the Room data
        mov      [ebx + Room.msg_array], eax
        mov      [ebx + Room.msg_count], ecx

; display the latest messages
        mov      eax, [chat_visible_lines]
        cmp      ecx, eax                       ; more messages than visible lines?
        jbe      .clear_and_draw
        sub      ecx, eax                       ; max scroll offset
        mov      [chat_scroll_offset], ecx

.clear_and_draw:
        mov      [edit1.size], 0
        mov      [edit1.pos], 0
        push     dword edit1
        call     [edit_box_draw]
        
        call     draw_window
        
        jmp      mainloop