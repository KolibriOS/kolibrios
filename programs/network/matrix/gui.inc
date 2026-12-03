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
        mov     eax, WIN_MARGIN
        add     eax, SIDEBAR_WIDTH
        add     eax, CHAT_LEFT_MARGIN
        add     eax, PANEL_GAP
        mov     [chat_text_x], eax

; wrap width in chars
        mov     ecx, [xsize]                                    ; window width
        sub     ecx, eax
        sub     ecx, SCROLLBAR_WIDTH + CHAT_RIGHT_MARGIN        ; available width
        sub     ecx, WIN_MARGIN                                 ; right frame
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

; header text width in chars
        mov     ecx, [xsize]
        sub     ecx, [chat_text_x]
        sub     ecx, SCROLLBAR_WIDTH
        sub     ecx, CHAT_RIGHT_MARGIN
        sub     ecx, CHAT_HEADER_BTN_W
        sub     ecx, CHAT_HEADER_BTN_GAP
        sub     ecx, WIN_MARGIN
        test    ecx, ecx
        jns     .hdr_ok
        xor     ecx, ecx

.hdr_ok:
        mov     eax, ecx
        xor     edx, edx
        mov     ecx, FONT_CHAR_W
        div     ecx
        test    eax, eax
        jnz     .hdr_min_ok
        mov     eax, 1                                          ; minimum 1 char per line

.hdr_min_ok:
        mov     [chat_header_wrap_chars], eax

; visible chat height in pixels
        mov     eax, SEPARATOR_SEND_Y
        sub     eax, WIN_MARGIN
        sub     eax, CHAT_TOP_MARGIN
        sub     eax, CHAT_HEADER_H
        test    eax, eax
        jns     .vis_ok
        xor     eax, eax

.vis_ok:
        mov     [chat_visible_h], eax

; send button X position
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        sub      eax, SCROLLBAR_WIDTH
        sub      eax, SCROLLBAR_GAP
        sub      eax, CHAT_SEND_BTN_GAP
        sub      eax, CHAT_SEND_BTN_W
        mov      [send_btn_x], eax

; send button label offset
        mov      eax, [send_btn_x]
        add      eax, BUTTON_LABEL_INSET_X
        mov      [send_btn_lbl_x], eax

        mov      eax, CHAT_SEND_BTN_Y
        add      eax, BUTTON_LABEL_INSET_Y
        mov      [send_btn_lbl_y], eax

; input box position and width
        mov      eax, [chat_text_x]
        mov      [chat_input_left], eax

        mov      eax, [send_btn_x]
        sub      eax, [chat_text_x]
        sub      eax, CHAT_INPUT_SEND_GAP
        mov      [chat_input_width], eax

        mov      eax, [chat_input_left]
        mov      [send_input_box.left], eax
        mov      eax, [chat_input_width]
        mov      [send_input_box.width], eax

; sidebar scrollbar geometry
        mov     eax, WIN_MARGIN
        add     eax, SIDEBAR_WIDTH
        sub     eax, SIDEBAR_SCROLLBAR_GAP
        sub     eax, SIDEBAR_SCROLLBAR_W
        mov     [sidebar_scrollbar.x_pos], ax

        mov     ax, WIN_MARGIN + SIDEBAR_TOP_MARGIN
        mov     [sidebar_scrollbar.y_pos], ax

; space for the room limit notice below the list, if it is shown
        xor     edx, edx
        cmp     dword [room_limit_hit], 0
        je      @f
        mov     edx, SIDEBAR_NOTICE_H

  @@:
; visible sidebar height
        mov     eax, [ysize]
        sub     eax, WIN_MARGIN
        sub     eax, SIDEBAR_TOP_MARGIN
        sub     eax, SIDEBAR_BOTTOM_MARGIN
        sub     eax, WIN_MARGIN
        sub     eax, edx
        mov     [sidebar_scrollbar.y_size], ax
        mov     [sidebar_scrollbar.cur_area], eax

; sidebar visible region in window coordinates
        mov      eax, WIN_MARGIN
        add      eax, SIDEBAR_TOP_MARGIN
        mov      [sidebar_list_top], eax

        mov      eax, [ysize]
        sub      eax, WIN_MARGIN
        sub      eax, SIDEBAR_BOTTOM_MARGIN
        sub      eax, edx
        mov      [sidebar_list_bottom], eax

; total content height
        mov     eax, [room_count]
        imul    eax, SIDEBAR_BUTTON_H
        mov     [sidebar_scrollbar.max_area], eax

        ret


;;============================================================================;;
; theme_init ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Initializes the theme colors from system settings.                         ;;
;;============================================================================;;
theme_init:
        mcall    SF_STYLE_SETTINGS, SSF_GET_COLORS, sys_colors, sizeof.system_colors
        mov      eax, [sys_colors.frame]
        mov      [theme_border_color], eax
        ret


;;============================================================================;;
; hash_sender_color ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Deterministically maps the sender MXID to one of NUM_SENDER_COLORS colors. ;;
;? Uses FNV-1a — same MXID always yields the same index, similar MXIDs yield  ;;
;? different indices.                                                         ;;
;-----------------------------------------------------------------------------;;
;> IN : [ds_sender_ptr], [ds_sender_len]                                      ;;
;< OUT: ebp = raw color (no FONT_ATTR)                                        ;;
;? Clobbers eax, edx, esi, ecx.                                               ;;
;;============================================================================;;
hash_sender_color:
        mov      esi, [ds_sender_ptr]
        mov      ecx, [ds_sender_len]
        test     ecx, ecx
        jz       .empty

        mov      eax, 2166136261                ; FNV-1a offset basis
.hash_loop:
        movzx    edx, byte [esi]
        xor      eax, edx
        imul     eax, 16777619                  ; FNV-1a prime
        inc      esi
        dec      ecx
        jnz      .hash_loop

        and      eax, NUM_SENDER_COLORS - 1
        mov      ebp, [sender_palette + eax * 4]
        or       ebp, FONT_ATTR
        ret

.empty:
        mov      ebp, COLOR_TXT_ACCENT
        ret


;;============================================================================;;
; scroll_by_wheel ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Advances a scroll position. Shared by the sidebar and main chat.           ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = signed wheel delta.                                             ;;
;>      ebx = step per notch (pixels)                                         ;;
;>      ecx = current position                                                ;;
;>      edx = max_area                                                        ;;
;>      esi = cur_area                                                        ;;
;< OUT: eax = new clamped position                                            ;;
;<      edx = 1 if position changed, 0 otherwise                              ;;
;? Clobbers eax, edx.                                                         ;;
;;============================================================================;;
scroll_by_wheel:
        push     ecx

        imul     eax, ebx                                ; delta * step
        add      eax, ecx                                ; + current

        mov      ecx, edx
        sub      ecx, esi                                ; ecx = max - cur
        test     ecx, ecx
        jns      @f
        xor      ecx, ecx

  @@:
        cmp      eax, ecx
        jl       @f
        mov      eax, ecx

  @@:
        test     eax, eax
        jns      @f
        xor      eax, eax

  @@:
        pop      ecx
        xor      edx, edx
        cmp      eax, ecx
        je       .done
        mov      edx, 1
.done:
        ret


;;============================================================================;;
; format_timestamp ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Formats Unix seconds as "HH:MM" in local time (UTC + TIMEZONE_OFFSET_MIN). ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = Unix time in seconds                                            ;;
;< OUT: ts_buf filled with a 5-character NUL-terminated string                ;;
;? Clobbers eax, ebx, ecx, edx.                                               ;;
;;============================================================================;;
format_timestamp:
        push     edi
        mov      ebx, [timezone_offset_min]
        imul     ebx, 60
        add      eax, ebx
        xor      edx, edx
        mov      ecx, 86400
        div      ecx                             ; edx = seconds since local midnight
        mov      eax, edx

        xor      edx, edx
        mov      ecx, 3600
        div      ecx                             ; eax = hours
        mov      ebx, eax
        mov      eax, edx

        xor      edx, edx
        mov      ecx, 60
        div      ecx                             ; eax = minutes
        mov      edi, eax

; write hours
        mov      eax, ebx
        xor      edx, edx
        mov      ecx, 10
        div      ecx                             ; eax = tens, edx = ones
        add      al, '0'
        mov      [ts_buf], al
        add      dl, '0'
        mov      [ts_buf + 1], dl
        mov      byte [ts_buf + 2], ':'

; write minutes
        mov      eax, edi
        xor      edx, edx
        mov      ecx, 10
        div      ecx
        add      al, '0'
        mov      [ts_buf + 3], al
        add      dl, '0'
        mov      [ts_buf + 4], dl
        mov      byte [ts_buf + 5], 0

        pop      edi
        ret


;;============================================================================;;
; draw_timestamp ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a message's timestamp in the chat window.                            ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      edi = Y pixel (the sender line's Y)                                   ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
draw_timestamp:
        push    ebx edi

        mov     eax, [ebx + Message.origin_ts]
        test    eax, eax
        jz      .done                                   ; no timestamp yet

        call    format_timestamp

; compute X position
        mov      eax, [ds_drawn_len]
        imul     eax, FONT_CHAR_W
        add      eax, [chat_text_x]
        add      eax, TIMESTAMP_GAP_CHARS * FONT_CHAR_W
        shl      eax, 16
        add      eax, edi
        mov      ecx, eax

        mov      edx, ts_buf
        mov      esi, TIMESTAMP_WIDTH_CHARS
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, edx, esi

.done:
        pop     edi ebx
        ret


;;============================================================================;;
; draw_text_ellipsized ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws text at a position, ellipsizing with "..." if it exceeds max_chars.  ;;
;-----------------------------------------------------------------------------;;
;> IN : edx = text ptr                                                        ;;
;>      esi = text length (excluding NUL)                                     ;;
;>      ecx = packed <x, y>                                                   ;;
;>      eax = max chars allowed                                               ;;
;>      ebx = text color                                                      ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi, edi, ebp                                 ;;
;;============================================================================;;
draw_text_ellipsized:
        push    ebx edi ebp

        test    esi, esi
        jz      .done

; fits as-is?
        cmp     esi, eax
        jbe     .full

; truncate
        sub     eax, ELLIPSIS_CHARS
        jns     @f
        xor     eax, eax

  @@:
        mov     edi, ecx                        ; save position
        mov     ebp, ebx                        ; save color

        test    eax, eax
        jz      .dots_only

; draw the truncated prefix
        push    eax
        mov     esi, eax
        mov     ecx, edi
        call    draw_dte

; advance position for the dots
        pop     eax
        imul    eax, FONT_CHAR_W
        shl     eax, 16
        add     edi, eax
        mov     ecx, edi
        mov     edx, str_ellipsis
        mov     esi, 3
        call    draw_dte
        jmp     .done

.dots_only:
        mov     ecx, edi
        mov     edx, str_ellipsis
        mov     esi, 3
        call    draw_dte
        jmp     .done

.full:
        mov     ebp, ebx
        call    draw_dte

.done:
        pop     ebp edi ebx
        ret


;;============================================================================;;
; draw_outer_frame ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the 1-px rectangle just outside the content area.                    ;;
;;============================================================================;;
draw_outer_frame:
        push     eax ebx ecx edx

        mov      edx, [theme_border_color]

; top
        mov      ebx, (WIN_MARGIN - 1) shl 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        add      ebx, eax
        mov      ecx, (WIN_MARGIN - 1) shl 16
        add      ecx, WIN_MARGIN - 1
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; bottom
        mov      ebx, (WIN_MARGIN - 1) shl 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        add      ebx, eax
        mov      ecx, [ysize]
        sub      ecx, WIN_MARGIN
        shl      ecx, 16
        add      ecx, [ysize]
        sub      ecx, WIN_MARGIN
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; left
        mov      ebx, (WIN_MARGIN - 1) shl 16
        add      ebx, WIN_MARGIN - 1
        mov      ecx, (WIN_MARGIN - 1) shl 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN
        add      ecx, eax
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; right
        mov      ebx, [xsize]
        sub      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, [xsize]
        sub      ebx, WIN_MARGIN
        mov      ecx, (WIN_MARGIN - 1) shl 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN
        add      ecx, eax
        mcall    SF_DRAW_LINE, ebx, ecx, edx

        pop      edx ecx ebx eax
        ret


;;============================================================================;;
; draw_inner_separators ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the three lines that separate the main window's panes.               ;;
;;============================================================================;;
draw_inner_separators:
        push     eax ebx ecx edx

        mov      edx, [theme_border_color]

; sidebar | chat
        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH
        shl      ebx, 16
        add      ebx, WIN_MARGIN + SIDEBAR_WIDTH
        mov      ecx, WIN_MARGIN shl 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN
        add      ecx, eax
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; header | content
        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        add      ebx, eax
        mov      ecx, (WIN_MARGIN + CHAT_HEADER_H - 1) shl 16
        add      ecx, WIN_MARGIN + CHAT_HEADER_H - 1
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; content | send row
        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        add      ebx, eax
        mov      ecx, SEPARATOR_SEND_Y shl 16
        add      ecx, SEPARATOR_SEND_Y
        mcall    SF_DRAW_LINE, ebx, ecx, edx

        pop      edx ecx ebx eax
        ret


;;============================================================================;;
; draw_separators ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws outer frame + all inner separators.                                  ;;
;;============================================================================;;
draw_separators:
        call     draw_outer_frame
        call     draw_inner_separators
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_room_status_strip ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_room_status_strip:
        push    ebx ecx edx esi edi

; a sync error takes priority, and is shown even without an active room
        mov     eax, [sync_error]
        cmp     eax, SYNC_ERR_NETWORK
        je      .sync_network
        cmp     eax, SYNC_ERR_TOO_LARGE
        je      .sync_too_large
        cmp     eax, SYNC_ERR_BAD_JSON
        je      .sync_bad_json
        cmp     eax, SYNC_ERR_LOGGED_OUT
        je      .sync_logged_out

        mov     ebx, [active_room_ptr]
        test    ebx, ebx
        jz      .done

; decide which message, if any, to show
        cmp     dword [ebx + Room.pag_state], 1
        je      .loading

; is the room exhausted AND the user at the top?
        cmp     dword [chat_scroll_offset], 0
        jne     .done

        cmp     dword [ebx + Room.pag_state], 2
        je      .start_of_room

        cmp     dword [ebx + Room.prev_batch_len], 0
        jne     .done

        cmp     dword [ebx + Room.msg_count], 0
        je      .done

.start_of_room:
        mov     edi, str_room_start
        mov     dword [status_len], str_room_start.size
        mov     dword [status_bg], COLOR_STATUS_BG
        mov     dword [status_fg], COLOR_TXT_ACCENT
        jmp     .draw

.loading:
        mov     edi, str_loading_hist
        mov     dword [status_len], str_loading_hist.size
        mov     dword [status_bg], COLOR_LOADING_BG
        mov     dword [status_fg], COLOR_TXT_ACCENT
        jmp     .draw

.sync_network:
        mov     edi, str_sync_err_network
        mov     dword [status_len], str_sync_err_network.size
        jmp     .sync_error

.sync_too_large:
        mov     edi, str_sync_err_too_large
        mov     dword [status_len], str_sync_err_too_large.size
        jmp     .sync_error

.sync_bad_json:
        mov     edi, str_sync_err_bad_json
        mov     dword [status_len], str_sync_err_bad_json.size
        jmp     .sync_error

.sync_logged_out:
        mov     edi, str_sync_err_logged_out
        mov     dword [status_len], str_sync_err_logged_out.size

.sync_error:
        mov     dword [status_bg], COLOR_SYNC_ERROR_BG
        mov     dword [status_fg], COLOR_TXT_ERROR

.draw:
; strip background
        mov     ebx, WIN_MARGIN + SIDEBAR_WIDTH + PANEL_GAP
        shl     ebx, 16
        mov     eax, [xsize]
        sub     eax, SIDEBAR_WIDTH
        sub     eax, PANEL_GAP
        sub     eax, WIN_MARGIN * 2
        sub     eax, SCROLLBAR_WIDTH + SCROLLBAR_GAP
        add     ebx, eax                                ; ebx = <x, w>

        mov     ecx, WIN_MARGIN + CHAT_HEADER_H
        shl     ecx, 16
        add     ecx, LOADING_STRIP_H
        mov     edx, [status_bg]
        mcall   SF_DRAW_RECT, ebx, ecx, edx

        mov     esi, [status_len]

; center the text on the strip
        mov     eax, [xsize]
        sub     eax, SCROLLBAR_WIDTH
        sub     eax, SCROLLBAR_GAP
        add     eax, SIDEBAR_WIDTH
        add     eax, PANEL_GAP
        sar     eax, 1                                  ; strip center X

        mov     ecx, esi
        imul    ecx, FONT_CHAR_W
        sar     ecx, 1
        sub     eax, ecx                                ; text X

        shl     eax, 16
        add     eax, WIN_MARGIN + CHAT_HEADER_H + (LOADING_STRIP_H - 16) / 2
        mov     ecx, eax

        mov     edx, edi
        mcall   SF_DRAW_TEXT, ecx, [status_fg], edx, esi

.done:
        pop     edi esi edx ecx ebx
        ret



;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_chat_header ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_chat_header:
        push    ebx esi edx ecx edi eax

; drop the previous Leave button
        mcall   SF_DEFINE_BUTTON, , , BTN_LEAVE_ID or BT_DEL

        mov     ebx, [active_room_ptr]
        test    ebx, ebx
        jz      .done

; room name
        lea     edx, [ebx + Room.name]
        mov     esi, [ebx + Room.name_len]
        test    esi, esi
        jz      .no_name
        dec     esi                                             ; drop NUL
        test    esi, esi
        jz      .no_name

        mov     eax, [chat_header_wrap_chars]
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, WIN_MARGIN + CHAT_HEADER_PAD_TOP
        mov     ebx, COLOR_TXT_PRIMARY
        mov     dword [dte_bold], 1
        call    draw_text_ellipsized
        mov     dword [dte_bold], 0

.no_name:

; room topic
        mov     ebx, [active_room_ptr]
        lea     edx, [ebx + Room.topic]
        mov     esi, [ebx + Room.topic_len]
        test    esi, esi
        jz      .leave_btn
        dec     esi
        test    esi, esi
        jz      .leave_btn

        mov     eax, [chat_header_wrap_chars]
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, WIN_MARGIN + CHAT_HEADER_PAD_TOP + SENDER_LINE_H + CHAT_HEADER_SUB_GAP
        mov     ebx, COLOR_TXT_SECONDARY
        call    draw_text_ellipsized

.leave_btn:
; draw the leave button
        mov     ebx, [active_room_ptr]
        test    ebx, ebx
        jz      .done

        mov     ecx, [xsize]
        sub     ecx, WIN_MARGIN
        sub     ecx, SCROLLBAR_WIDTH
        sub     ecx, CHAT_RIGHT_MARGIN
        sub     ecx, CHAT_HEADER_BTN_W
        shl     ecx, 16
        add     ecx, CHAT_HEADER_BTN_W        ; ecx = <x, w>

; vertical position and height
        mov     edx, WIN_MARGIN + CHAT_HEADER_BTN_TOP
        shl     edx, 16
        add     edx, CHAT_HEADER_BTN_H        ; edx = <y, h>

        mcall   SF_DEFINE_BUTTON, ecx, edx, BTN_LEAVE_ID, COLOR_BTN_LEAVE

; label centered on the button
        mov     ecx, [xsize]
        sub     ecx, WIN_MARGIN
        sub     ecx, SCROLLBAR_WIDTH
        sub     ecx, CHAT_RIGHT_MARGIN
        sub     ecx, CHAT_HEADER_BTN_W
        add     ecx, (CHAT_HEADER_BTN_W - (str_leave.size * FONT_CHAR_W)) / 2
        shl     ecx, 16
        mov     eax, WIN_MARGIN + CHAT_HEADER_BTN_TOP
        add     eax, CHAT_HEADER_BTN_LBL_Y
        add     ecx, eax

        mcall   SF_DRAW_TEXT, ecx, COLOR_BTN_LEAVE_TEXT, str_leave, str_leave.size

.done:
        pop     eax edi ecx edx esi ebx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_sidebar_rooms ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_sidebar_rooms:
        push     ebx ecx edx esi edi ebp

; drop every previous room button
        mov      edx, ROOM_BUTTON_ID_BASE or BT_DEL

  @@:
        mcall    SF_DEFINE_BUTTON, , , edx
        inc      edx
        cmp      edx, (ROOM_BUTTON_ID_BASE + ROOM_ARRAY_CAPACITY) or BT_DEL
        jb       @b

        mov      ebx, room_array
        mov      ecx, [room_count]
        test     ecx, ecx
        jz       .done

; Y of the first room, shifted up by the current scroll offset
        mov      edi, [sidebar_list_top]
        sub      edi, [sidebar_scrollbar.position]
        xor      ebp, ebp

.draw_rooms:
        pusha

; skip if top edge is above the visible pane
        cmp      edi, [sidebar_list_top]
        jl       .skip

; skip if bottom edge is below the visible pane
        mov      eax, edi
        add      eax, SIDEBAR_BUTTON_H
        cmp      eax, [sidebar_list_bottom]
        jg       .skip

        mov      esi, COLOR_BTN_ROOM
        cmp      ebx, [active_room_ptr]
        jne      .color_set
        mov      esi, COLOR_BTN_FACE_ACTIVE

.color_set:
; draw room button
        push     ebx
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mov      edx, ebp
        add      edx, ROOM_BUTTON_ID_BASE
        mcall    SF_DEFINE_BUTTON, <WIN_MARGIN + SIDEBAR_CONTENT_MARGIN, SIDEBAR_BUTTON_W>, ecx, edx, esi
        pop      ebx

; accent bar on the left edge of the active room
        cmp      ebx, [active_room_ptr]
        jne      .no_accent

        push     ebx
        mov      ebx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_ACCENT_W
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_RAW_ACCENT
        pop      ebx

.no_accent:

; draw room name
        push     ebx
        lea      edx, [ebx + Room.name]
        mov      esi, [ebx + Room.name_len]
        test     esi, esi
        jz       .no_room_name
        dec      esi

        mov      eax, ((SIDEBAR_BUTTON_W - SIDEBAR_BUTTON_TEXT_PAD) / FONT_CHAR_W)
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_PAD_X
        shl      ecx, 16
        add      ecx, edi
        add      ecx, SIDEBAR_BUTTON_PAD_Y
        mov      ebx, COLOR_BTN_ROOM_TEXT
        call     draw_text_ellipsized

.no_room_name:
        pop      ebx

.skip:
        popa

        add      ebx, sizeof.Room
        add      edi, SIDEBAR_BUTTON_H
        inc      ebp
        dec      ecx
        jnz      .draw_rooms

.done:
        pop      ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; draw_sidebar_notice ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the "room limit reached" notice below the room list, once rooms have ;;
;? been dropped. layout_compute reserves the space for it.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_sidebar_notice:
        cmp      dword [room_limit_hit], 0
        je       .done

        push     eax ebx ecx edx esi edi

; clear the reserved area, the list may have been drawn there before
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH
        mov      ecx, [sidebar_list_bottom]
        shl      ecx, 16
        add      ecx, SIDEBAR_NOTICE_H
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_SIDEBAR

; notice box
        mov      ebx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH - SIDEBAR_CONTENT_MARGIN * 2
        mov      ecx, [sidebar_list_bottom]
        add      ecx, SIDEBAR_NOTICE_GAP
        shl      ecx, 16
        add      ecx, SIDEBAR_NOTICE_H - SIDEBAR_NOTICE_GAP
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_WARNING_BG

; two lines of text
        mov      edi, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_NOTICE_PAD
        shl      edi, 16
        add      edi, [sidebar_list_bottom]
        add      edi, SIDEBAR_NOTICE_GAP + SIDEBAR_NOTICE_PAD
        mcall    SF_DRAW_TEXT, edi, COLOR_TXT_WARNING, str_room_limit_1, str_room_limit_1.size
        add      edi, SENDER_LINE_H
        mcall    SF_DRAW_TEXT, edi, COLOR_TXT_WARNING, str_room_limit_2, str_room_limit_2.size

        pop      edi esi edx ecx ebx eax

.done:
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; redraw_sidebar ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
redraw_sidebar:
        call     acquire_state_lock
        call     layout_compute

; clear top strip
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH
        mov      ecx, [sidebar_list_top]
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_SIDEBAR

; clear bottom strip
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH
        mov      ecx, [sidebar_list_bottom]
        sub      ecx, SIDEBAR_BUTTON_H
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_SIDEBAR

; draw buttons on top
        call     draw_sidebar_rooms

        mov      eax, [sidebar_scrollbar.max_area]
        cmp      eax, [sidebar_scrollbar.cur_area]
        jbe      .done

        mov      dword [sidebar_scrollbar.all_redraw], 1
        push     dword sidebar_scrollbar
        call     [scrollbar_draw]

.done:
        call     draw_sidebar_notice
        call     release_state_lock
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; clamp_chat_scroll ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
clamp_chat_scroll:
        push     ebx ecx edx esi edi

        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .set_zero

        cmp      [chat_scroll_offset], ecx
        jb       .done                                  ; in range, no clamp needed

; walk backward from the last message
        mov      ebx, [ebx + Room.msg_array]
        mov      eax, ecx
        dec      eax
        imul     eax, sizeof.Message
        add      ebx, eax
        mov      ecx, eax
        xor      edx, edx

.scan:
        push     ecx edx
        call     measure_message
        pop      edx ecx
        add      edx, eax
        cmp      edx, [chat_visible_h]
        ja       .overshoot
        test     ecx, ecx
        jz       .found
        sub      ecx, sizeof.Message
        sub      ebx, sizeof.Message
        jmp      .scan

.overshoot:
        add      ecx, sizeof.Message

.found:
        mov      eax, ecx
        xor      edx, edx
        mov      ecx, sizeof.Message
        div      ecx
        mov      [chat_scroll_offset], eax
        jmp      .done

.set_zero:
        mov      dword [chat_scroll_offset], 0

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; redraw_chat ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
redraw_chat:
        call     acquire_state_lock

        call     layout_compute

; ensure chat_scroll_offset is a valid index (may be 0x7FFFFFFF sentinel)
        call     clamp_chat_scroll

; clear the entire chat content area
        cmp      dword [rc_clear_header], 0
        jz       .skip_header_clear

        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH + PANEL_GAP
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, SIDEBAR_WIDTH
        sub      eax, PANEL_GAP
        sub      eax, WIN_MARGIN * 2
        add      ebx, eax

        mov      ecx, WIN_MARGIN
        shl      ecx, 16
        add      ecx, CHAT_HEADER_H
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_CHAT

        mov      dword [rc_clear_header], 0

.skip_header_clear:
; clear the chat content area
        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH + PANEL_GAP
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, SIDEBAR_WIDTH
        sub      eax, PANEL_GAP
        sub      eax, WIN_MARGIN * 2
        add      ebx, eax

        mov      ecx, WIN_MARGIN + CHAT_HEADER_H
        shl      ecx, 16
        mov      eax, SEPARATOR_SEND_Y
        sub      eax, WIN_MARGIN
        sub      eax, CHAT_HEADER_H
        add      ecx, eax
        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_CHAT

; draw the header & status strip
        call     draw_chat_header
        call     draw_room_status_strip

; scrollbar geometry & fields
        mov      ax, WIN_MARGIN + CHAT_HEADER_H + 12
        mov      [chat_scrollbar.y_pos], ax
        mov      eax, [chat_visible_h]
        mov      [chat_scrollbar.y_size], ax

        mov      dword [chat_total_h], 0
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .total_done
        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .total_done
        mov      ebx, [ebx + Room.msg_array]
        push     ecx

.total_loop:
        push     ecx ebx
        call     measure_message
        pop      ebx ecx
        add      [chat_total_h], eax
        add      ebx, sizeof.Message
        dec      ecx
        jnz      .total_loop
        pop      ecx

.total_done:
        mov      eax, [active_room_ptr]
        test     eax, eax
        jz       .no_max
        mov      eax, [eax + Room.msg_count]
        jmp      .set_max

.no_max:
        xor      eax, eax

.set_max:
        mov      [chat_scrollbar.max_area], eax

        mov      ecx, [chat_total_h]
        test     ecx, ecx
        jz       .cur_min
        mov      eax, [chat_scrollbar.max_area]
        test     eax, eax
        jz       .cur_min
        imul     eax, [chat_visible_h]
        xor      edx, edx
        div      ecx
        test     eax, eax
        jnz      .cur_set

.cur_min:
        mov      eax, 1

.cur_set:
        mov      [chat_scrollbar.cur_area], eax

        mov      eax, [chat_scroll_offset]
        mov      [chat_scrollbar.position], eax

; message list
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .chat_done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .chat_done

; starting index
        mov      eax, [chat_scroll_offset]
        cmp      eax, ecx
        jb       @f
        xor      eax, eax

  @@:
        sub      ecx, eax
        mov      [msg_loop_remaining], ecx

        imul     eax, sizeof.Message
        add      eax, [ebx + Room.msg_array]
        mov      [msg_loop_cur], eax

        mov      ebx, [msg_loop_cur]
        mov      ecx, [msg_loop_remaining]
        mov      dword [chat_slice_h], 0

.slice_loop:
        push     ecx ebx
        call     measure_message
        pop      ebx ecx
        add      [chat_slice_h], eax
        mov      eax, [chat_slice_h]
        cmp      eax, [chat_visible_h]
        jae      .slice_done
        add      ebx, sizeof.Message
        dec      ecx
        jnz      .slice_loop

.slice_done:
        mov      eax, [chat_slice_h]
        cmp      eax, [chat_visible_h]
        jae      .full_viewport
        mov      edi, [chat_visible_h]
        sub      edi, eax
        add      edi, CHAT_CONTENT_TOP
        jmp      .have_start_y

.full_viewport:
        mov      edi, CHAT_CONTENT_TOP

.have_start_y:
        mov      [msg_loop_y], edi

.msg_loop:
        mov      ebx, [msg_loop_cur]
        mov      edi, [msg_loop_y]

; measure height of this message
        call     measure_message
        mov      [msg_loop_h], eax

; stop if this message would extend into the send strip
        mov      eax, edi
        add      eax, [msg_loop_h]
        cmp      eax, SEPARATOR_SEND_Y
        ja       .chat_done

        call     draw_sender
        call     draw_timestamp
        add      edi, SENDER_LINE_H
        add      edi, SENDER_BODY_GAP

        mov      esi, [ebx + Message.body_ptr]
        mov      ecx, [ebx + Message.body_len]
        test     ecx, ecx
        jz       .no_body
        dec      ecx
        test     ecx, ecx
        jz       .no_body

        push     ebx ecx edi
        call     parse_markdown
        pop      edi ecx ebx

        mov      eax, [chat_text_x]
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        call     draw_wrapped_text
        jmp      .body_drawn

.no_body:
        mov      dword [dwt_last_line_len], 0

.body_drawn:
; edited marker (placed at the end of the message body if fits, or on the next line if not)
        test     dword [ebx + Message.flags], MESSAGE_FLAG_EDITED
        jz       .advance

; Y of the top of the last body line
        mov      edi, [msg_loop_y]
        add      edi, [msg_loop_h]
        sub      edi, MESSAGE_GAP
        sub      edi, BODY_LINE_H

; X end of last body line
        mov      eax, [dwt_last_line_len]
        imul     eax, FONT_CHAR_W
        add      eax, [chat_text_x]

; marker font width
        mov      ecx, str_message_edited.size
        imul     ecx, FONT_SMALL_CHAR_W

; right edge of the text column
        mov      edx, [xsize]
        sub      edx, SCROLLBAR_WIDTH
        sub      edx, CHAT_RIGHT_MARGIN

; does it fit on the last body line?
        mov      esi, eax
        add      esi, ecx
        cmp      esi, edx
        ja       .edited_overflow

; inline
        shl      eax, 16
        add      eax, edi
        mov      ecx, eax
        push     ebx
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_EDITED, str_message_edited, str_message_edited.size
        pop      ebx
        jmp      .advance

.edited_overflow:
        mov      eax, [chat_text_x]
        shl      eax, 16
        add      eax, edi
        add      eax, BODY_LINE_H
        mov      ecx, eax
        push     ebx
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_EDITED, str_message_edited, str_message_edited.size
        pop      ebx

.advance:
        mov      eax, [msg_loop_cur]
        add      eax, sizeof.Message
        mov      [msg_loop_cur], eax

        mov      eax, [msg_loop_y]
        add      eax, [msg_loop_h]
        mov      [msg_loop_y], eax

        dec      dword [msg_loop_remaining]
        jnz      .msg_loop

.chat_done:
; separator
        call     draw_separators

; draw the scrollbar
        mov      eax, [chat_scrollbar.max_area]
        cmp      eax, [chat_scrollbar.cur_area]
        jbe      .done

        mov      dword [chat_scrollbar.all_redraw], 1
        push     dword chat_scrollbar
        call     [scrollbar_draw]

.done:
        call     release_state_lock
        ret


;;============================================================================;;
; draw_text_bold ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a string twice, the second time offset by BOLD_X_OFFSET px to the    ;;
;? right, creating a bold effect.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text ptr                                                        ;;
;>      esi = text length                                                     ;;
;>      ecx = packed <x, y>                                                   ;;
;>      ebp = text color                                                      ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
draw_text_bold:
        mov     [bold_ecx], ecx
        mov     [bold_edx], edx
        mov     [bold_esi], esi
        mcall   SF_DRAW_TEXT, ecx, ebp, edx, esi

        mov     ecx, [bold_ecx]
        add     ecx, BOLD_X_OFFSET shl 16
        mov     edx, [bold_edx]
        mov     esi, [bold_esi]
        mcall   SF_DRAW_TEXT, ecx, ebp, edx, esi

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
        dec     esi                                         ; drop trailing NUL
        test    esi, esi
        jz      .done

        mov     [ds_sender_ptr], edx
        mov     [ds_sender_len], esi

; is this user's own message?
        cmp     esi, [user_id_len]
        jne     .try_lookup

        push    edi edx esi
        mov     edi, edx
        mov     esi, user_id_buf
        mov     ecx, [ds_sender_len]
        cld
        repe    cmpsb
        pop     esi edx edi
        jne     .try_lookup

        mov     edx, str_you
        mov     esi, str_you.size
        mov     ebp, COLOR_TXT_ACCENT
        jmp     .have_name

.try_lookup:
        call    hash_sender_color
        mov     esi, [ds_sender_ptr]
        mov     ecx, [ds_sender_len]
        call    find_member
        test    eax, eax
        jz      .no_match

        lea     edx, [eax + Member.name]
        mov     esi, [eax + Member.name_len]
        jmp     .have_name

.no_match:
        mov     edx, [ds_sender_ptr]
        mov     esi, [ds_sender_len]

.have_name:
; reserve room for the timestamp on the same line
        mov     eax, [chat_wrap_chars]
        sub     eax, TIMESTAMP_WIDTH_CHARS + TIMESTAMP_GAP_CHARS
        cmp     esi, eax
        jbe     .full

; truncate the sender name to fit the wrap width
        sub     eax, ELLIPSIS_CHARS
        jns     @f
        xor     eax, eax
  @@:
        test    eax, eax
        jz      .dots_only

; visible length
        mov     [ds_drawn_len], eax
        add     dword [ds_drawn_len], ELLIPSIS_CHARS

        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        mov     esi, eax
        call    draw_text_bold

; ellipsis X
        mov     eax, [ds_drawn_len]
        sub     eax, ELLIPSIS_CHARS
        imul    eax, FONT_CHAR_W
        add     eax, [chat_text_x]
        shl     eax, 16
        add     eax, edi
        mov     ecx, eax
        mov     edx, str_ellipsis
        mov     esi, 3
        call    draw_text_bold
        jmp     .done

.dots_only:
        mov     dword [ds_drawn_len], 3
        mov     edx, str_ellipsis
        mov     esi, 3
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        call    draw_text_bold
        jmp     .done

.full:
        mov     [ds_drawn_len], esi
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        call    draw_text_bold

.done:
        pop     eax edi ecx edx esi ebx
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_login_window ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_login_window:
        mcall    SF_REDRAW, SSF_BEGIN_DRAW
        
        call     theme_init

; draw login window (frame color as window background)
        mov      edx, 0x34000000
        add      edx, [sys_colors.work]
        mcall    SF_CREATE_WINDOW, <WINDOW_SPAWN_X, WIN_W>, <WINDOW_SPAWN_Y, WIN_H>, edx, 0, str_title

; get current window dimensions
        mcall    SF_THREAD_INFO, thread_info, -1
        mov      eax, [thread_info.client_box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.client_box.height]
        mov      [ysize], eax

; draw the inner card
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN * 2
        add      ebx, eax                    ; ebx = <card_x, card_w>

        mov      ecx, WIN_MARGIN
        shl      ecx, 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN * 2
        add      ecx, eax                    ; ecx = <card_y, card_h>

        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_WINDOW

; center the fields horizontally
        mov      eax, [xsize]
        sub      eax, LOGIN_FIELD_WIDTH
        sar      eax, 1
        mov      [user_input_box.left], eax
        mov      [pass_input_box.left], eax

; position the fields vertically
        mov      edi, [ysize]
        sub      edi, LOGIN_HEADING_GAP + LOGIN_LABEL_GAP * 2 + LOGIN_FIELD_GAP * 2 + LOGIN_BUTTON_TOP_GAP
        sar      edi, 1
        add      edi, LOGIN_FORM_TOP_MARGIN

; heading, centered by its approximate text width
        mov      eax, str_login_heading.size
        imul     eax, FONT_HEADING_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_HEADING, str_login_heading, str_login_heading.size

; bold the heading
        mov      eax, str_login_heading.size
        imul     eax, FONT_HEADING_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        add      ecx, FONT_HEADING_BOLD_DX                      ; +1 in X
        shl      ecx, 16
        add      ecx, edi
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_HEADING, str_login_heading, str_login_heading.size

        add      edi, LOGIN_HEADING_GAP

; "Username" label
        mov      ecx, [user_input_box.left]
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, str_username_label, str_username_label.size

        add      edi, LOGIN_LABEL_GAP
        mov      [user_input_box.top], edi

        add      edi, LOGIN_FIELD_GAP

; "Password" label
        mov      ecx, [pass_input_box.left]
        shl      ecx, 16
        add      ecx, edi

        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, str_password_label, str_password_label.size

        add      edi, LOGIN_LABEL_GAP
        mov      [pass_input_box.top], edi

        add      edi, LOGIN_FIELD_GAP
        add      edi, LOGIN_BUTTON_TOP_GAP
        mov      [login_button_top], edi

; draw login form
        push     dword user_input_box
        call     [edit_box_draw]

; username placeholder text
        cmp      dword [user_input_box.size], 0
        jne      @f

        mov      edx, str_user_placeholder
        mov      esi, str_user_placeholder.size
        mov      ecx, [user_input_box.left]
        add      ecx, EDIT_BOX_TEXT_PAD_X
        shl      ecx, 16
        mov      eax, [user_input_box.top]
        add      eax, EDIT_BOX_TEXT_PAD_Y
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, edx, esi

  @@:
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

        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_LOGIN_ID, COLOR_BTN_LOGIN

; center the label text on the button 
        mov      ecx, [xsize]
        sub      ecx, LOGIN_BUTTON_W
        sar      ecx, 1
        add      ecx, LOGIN_BTN_LABEL_DX
        shl      ecx, 16
        mov      eax, [login_button_top]
        add      eax, LOGIN_BTN_LABEL_DY
        add      ecx, eax

        mcall    SF_DRAW_TEXT, ecx, COLOR_BTN_LOGIN_TEXT, str_login, str_login.size

; draw the status/error message
        mov      edx, [login_status_ptr]
        test     edx, edx
        jz       .no_status

        mov      eax, [login_status_len]
        imul     eax, FONT_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        shl      ecx, 16
        mov      eax, [login_button_top]
        add      eax, LOGIN_BUTTON_H + LOGIN_ERROR_GAP
        add      ecx, eax
        mov      esi, [login_status_len]

; pick color and draw the message
        cmp      dword [login_error_flag], 0
        jne      .err_msg

        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, edx, esi
        jmp      .no_status

.err_msg:
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_ERROR, edx, esi

.no_status:
        call     draw_outer_frame
        mcall    SF_REDRAW, SSF_END_DRAW
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_main_window ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_main_window:
        call     acquire_state_lock
        mcall    SF_REDRAW, SSF_BEGIN_DRAW

        call     theme_init

; draw main window
        mov      edx, 0x34000000
        add      edx, [sys_colors.work]
        mcall    SF_CREATE_WINDOW, <WINDOW_SPAWN_X, WIN_W>, <WINDOW_SPAWN_Y, WIN_H>, edx, 0, str_title

; get current window dimensions (drawable area)
        mcall    SF_THREAD_INFO, thread_info, -1
        mov      eax, [thread_info.client_box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.client_box.height]
        mov      [ysize], eax

; paint chat background
        mov      ebx, WIN_MARGIN + SIDEBAR_WIDTH + PANEL_GAP
        shl      ebx, 16
        mov      eax, [xsize]
        sub      eax, SIDEBAR_WIDTH
        sub      eax, PANEL_GAP
        sub      eax, WIN_MARGIN * 2
        add      ebx, eax                    ; ebx = <chat_x, chat_w>

        mov      ecx, WIN_MARGIN
        shl      ecx, 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN * 2
        add      ecx, eax                    ; ecx = <chat_y, chat_h>

        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_CHAT

        call     layout_compute

        mov      eax, [active_room]
        call     find_room_by_index
        mov      [active_room_ptr], ebx

; by default, start at the bottom
        test     ebx, ebx
        jz       @f
        cmp      dword [ebx + Room.scroll_offset], 0xFFFFFFFF
        jne      @f
        mov      dword [chat_scroll_offset], 0x7FFFFFFF

; ----------------------------
; SCROLLBAR
;-----------------------------

  @@:
; calculate scrollbar horizontal position and vertical size
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        sub      eax, SCROLLBAR_WIDTH + SCROLLBAR_GAP
        mov      [chat_scrollbar.x_pos], ax

        mov      eax, [chat_visible_h]
        mov      [chat_scrollbar.y_size], ax

        mov      ax, WIN_MARGIN + CHAT_HEADER_H + 12
        mov      [chat_scrollbar.y_pos], ax

; total content height in pixels
        mov      dword [chat_total_h], 0
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .total_done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .total_done

        mov      ebx, [ebx + Room.msg_array]
        push     ecx

.total_loop:
        push     ecx ebx
        call     measure_message
        pop      ebx ecx
        add      [chat_total_h], eax
        add      ebx, sizeof.Message
        dec      ecx
        jnz      .total_loop

        pop      ecx

.total_done:
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .no_msg_count
        mov      ecx, [ebx + Room.msg_count]
        jmp      .have_msg_count

.no_msg_count:
        xor      ecx, ecx

.have_msg_count:
        cmp      [chat_scroll_offset], ecx
        jb       @f

; walk backwards from the last message
        test     ecx, ecx
        jz       .zero_scroll

        mov      ebx, [active_room_ptr]
        mov      ebx, [ebx + Room.msg_array]
        mov      eax, ecx
        dec      eax                             ; index of last message
        imul     eax, sizeof.Message
        add      ebx, eax                        ; last message
        mov      ecx, eax
        xor      edx, edx                        ; accumulated height

.bottom_scan:
        push     ecx edx
        call     measure_message
        pop      edx ecx
        add      edx, eax
        cmp      edx, [chat_visible_h]
        ja       .bottom_overshoot
        test     ecx, ecx
        jz       .bottom_found
        sub      ecx, sizeof.Message
        sub      ebx, sizeof.Message
        jmp      .bottom_scan

.bottom_overshoot:
        add      ecx, sizeof.Message            ; exclude the overflowing one

.bottom_found:
        mov      eax, ecx
        xor      edx, edx
        mov      ecx, sizeof.Message
        div      ecx                            ; eax = message index
        mov      [chat_scroll_offset], eax
        jmp      @f

.zero_scroll:
        mov      dword [chat_scroll_offset], 0

  @@:
; persist the clamped offset
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       @f
        mov      eax, [chat_scroll_offset]
        mov      [ebx + Room.scroll_offset], eax

; auto-paginate if the room is too sparse to fill the view
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       @f

        cmp      dword [ebx + Room.pag_state], 0
        jne      @f

        cmp      dword [ebx + Room.prev_batch_len], 0
        je       @f

; does the room's content fill the visible height?
        mov      eax, [chat_total_h]
        cmp      eax, [chat_visible_h]
        jae      @f

        cmp      dword [auto_pag_count], MAX_AUTO_PAG_PER_REDRAW                ; limit auto-paginations per redraw
        jae      @f
        inc      dword [auto_pag_count]

; not full? request more histroy
        mov      dword [ebx + Room.pag_state], 1
        lea      eax, [ebx + Room.id]
        call     enqueue_pag_job
        test     eax, eax
        jz       @f
        mov      dword [ebx + Room.pag_state], 0                                ; queue was full

  @@:
; populate scrollbar fields
        mov      eax, [active_room_ptr]
        test     eax, eax
        jz       .no_max
        mov      eax, [eax + Room.msg_count]
        jmp      .set_max

.no_max:
        xor      eax, eax

.set_max:
        mov      [chat_scrollbar.max_area], eax

; compute scrollbar current area
        mov      ecx, [chat_total_h]
        test     ecx, ecx
        jz       .cur_min
        mov      eax, [chat_scrollbar.max_area]
        test     eax, eax
        jz       .cur_min
        imul     eax, [chat_visible_h]
        xor      edx, edx
        div      ecx
        test     eax, eax
        jnz      .cur_set

.cur_min:
        mov      eax, 1

.cur_set:
        mov      [chat_scrollbar.cur_area], eax

; compute scrollbar position
        mov      eax, [chat_scroll_offset]
        mov      [chat_scrollbar.position], eax

; scrollbar needed?
        mov      eax, [chat_scrollbar.max_area]
        cmp      eax, [chat_scrollbar.cur_area]
        jbe      .sidebar

        mov      dword [chat_scrollbar.all_redraw], 1
        push     dword chat_scrollbar
        call     [scrollbar_draw]


; ----------------------------
; SIDEBAR
;-----------------------------

.sidebar:
; draw sidebar background
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH          ; ebx = <sidebar_x, sidebar_w>

        mov      ecx, WIN_MARGIN
        shl      ecx, 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN * 2
        add      ecx, eax                    ; ecx = <sidebar_y, sidebar_h>

        mcall    SF_DRAW_RECT, ebx, ecx, COLOR_BG_SIDEBAR

; sidebar scrollbar
        mov      eax, [sidebar_scrollbar.max_area]
        cmp      eax, [sidebar_scrollbar.cur_area]
        jbe      @f

        mov      dword [sidebar_scrollbar.all_redraw], 1
        push     dword sidebar_scrollbar
        call     [scrollbar_draw]

  @@:
; sidebar header:
; sidebar header label
        mov      edx, str_rooms_label
        mov      esi, str_rooms_label.size
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN
        shl      ecx, 16
        mov      eax, WIN_MARGIN + (SIDEBAR_HEADER_H - 16) / 2
        add      ecx, eax
        mov      ebp, COLOR_TXT_PRIMARY
        call     draw_text_bold

; "+" button
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_W
        sub      ecx, SIDEBAR_JOIN_BTN_W
        shl      ecx, 16
        add      ecx, SIDEBAR_JOIN_BTN_W                        ; ecx = <x, w>

        mov      edx, WIN_MARGIN + SIDEBAR_JOIN_BTN_TOP
        shl      edx, 16
        add      edx, SIDEBAR_JOIN_BTN_H                        ; edx = <y, h>

        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_JOIN_ID, COLOR_BTN_JOIN

; "+" glyph centered on the button
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_W
        sub      ecx, SIDEBAR_JOIN_BTN_W
        add      ecx, (SIDEBAR_JOIN_BTN_W - FONT_CHAR_W) / 2
        shl      ecx, 16
        mov      eax, WIN_MARGIN + SIDEBAR_JOIN_BTN_TOP
        add      eax, (SIDEBAR_JOIN_BTN_H - SIDEBAR_JOIN_LBL_GLYPH_H) / 2
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, COLOR_BTN_JOIN_TEXT, str_plus, 1

; draw room list
        call     draw_sidebar_rooms
        call     draw_sidebar_notice

; draw chat header
        call     draw_chat_header

; draw status strip
        call     draw_room_status_strip

; ----------------------------
; MAIN CHAT AREA
;-----------------------------

.rooms_done:
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .chat_done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .chat_done

; starting index
        mov      eax, [chat_scroll_offset]
        cmp      eax, ecx
        jb       @f
        xor      eax, eax

  @@:
        sub      ecx, eax
        mov      [msg_loop_remaining], ecx

        imul     eax, sizeof.Message
        add      eax, [ebx + Room.msg_array]
        mov      [msg_loop_cur], eax

; compute height of the slice that'll be drawn on viewport
        mov      ebx, [msg_loop_cur]
        mov      ecx, [msg_loop_remaining]
        mov      dword [chat_slice_h], 0

.slice_loop:
        push     ecx ebx
        call     measure_message
        pop      ebx ecx
        add      [chat_slice_h], eax
        mov      eax, [chat_slice_h]
        cmp      eax, [chat_visible_h]
        jae      .slice_done
        add      ebx, sizeof.Message
        dec      ecx
        jnz      .slice_loop

.slice_done:
; if the slice is shorter than the viewport, pad the top
        mov      eax, [chat_slice_h]
        cmp      eax, [chat_visible_h]
        jae      .full_viewport

        mov      edi, [chat_visible_h]
        sub      edi, eax
        add      edi, CHAT_CONTENT_TOP
        jmp      .have_start_y

.full_viewport:
        mov      edi, CHAT_CONTENT_TOP

.have_start_y:
        mov      [msg_loop_y], edi

.msg_loop:
        mov      ebx, [msg_loop_cur]
        mov      edi, [msg_loop_y]

; measure height of this message
        call     measure_message
        mov      [msg_loop_h], eax

; stop if this message would extend into the send strip
        mov      eax, edi
        add      eax, [msg_loop_h]
        cmp      eax, SEPARATOR_SEND_Y
        ja       .chat_done

; draw sender name
        call     draw_sender
        call     draw_timestamp
        add      edi, SENDER_LINE_H
        add      edi, SENDER_BODY_GAP

; draw wrapped body
        mov      esi, [ebx + Message.body_ptr]
        mov      ecx, [ebx + Message.body_len]
        test     ecx, ecx
        jz       .no_body
        dec      ecx                             ; drop trailing NUL
        test     ecx, ecx
        jz       .no_body

; scan the body for styling, fills style_runs
        push     ebx ecx edi
        call     parse_markdown
        pop      edi ecx ebx

        mov      eax, [chat_text_x]
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        call     draw_wrapped_text
        jmp      .body_drawn

.no_body:
        mov      dword [dwt_last_line_len], 0

.body_drawn:
; edited marker (placed at the end of the message body if fits, or on the next line if not)
        test     dword [ebx + Message.flags], MESSAGE_FLAG_EDITED
        jz       .advance

; Y of the top of the last body line
        mov      edi, [msg_loop_y]
        add      edi, [msg_loop_h]
        sub      edi, MESSAGE_GAP
        sub      edi, BODY_LINE_H

; X end of last body line
        mov      eax, [dwt_last_line_len]
        imul     eax, FONT_CHAR_W
        add      eax, [chat_text_x]

; marker font width
        mov      ecx, str_message_edited.size
        imul     ecx, FONT_SMALL_CHAR_W

; right edge of the text column
        mov      edx, [xsize]
        sub      edx, SCROLLBAR_WIDTH
        sub      edx, CHAT_RIGHT_MARGIN

; does it fit on the last body line?
        mov      esi, eax
        add      esi, ecx
        cmp      esi, edx
        ja       .edited_overflow

; inline
        shl      eax, 16
        add      eax, edi
        mov      ecx, eax
        push     ebx
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_EDITED, str_message_edited, str_message_edited.size
        pop      ebx
        jmp      .advance

.edited_overflow:
        mov      eax, [chat_text_x]
        shl      eax, 16
        add      eax, edi
        add      eax, BODY_LINE_H
        mov      ecx, eax
        push     ebx
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_EDITED, str_message_edited, str_message_edited.size
        pop      ebx

.advance:
        mov      eax, [msg_loop_cur]
        add      eax, sizeof.Message
        mov      [msg_loop_cur], eax

        mov      eax, [msg_loop_y]
        add      eax, [msg_loop_h]
        mov      [msg_loop_y], eax

        dec      dword [msg_loop_remaining]
        jnz      .msg_loop

.chat_done:
; draw send button
        mov      ecx, [send_btn_x]
        shl      ecx, 16
        add      ecx, CHAT_SEND_BTN_W
        mov      edx, CHAT_SEND_BTN_Y
        shl      edx, 16
        add      edx, CHAT_SEND_BTN_H
        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_SEND_ID, COLOR_BTN_SEND

        mov      ecx, [send_btn_lbl_x]
        shl      ecx, 16
        add      ecx, [send_btn_lbl_y]
        mcall    SF_DRAW_TEXT, ecx, COLOR_BTN_SEND_TEXT, str_send, str_send.size

; draw edit box
        push     dword send_input_box
        call     [edit_box_draw]

; placeholder when the input is empty
        cmp      dword [send_input_box.size], 0
        jne      @f

        mov      edx, str_send_placeholder
        mov      esi, str_send_placeholder.size
        mov      ecx, [send_input_box.left]
        add      ecx, EDIT_BOX_TEXT_PAD_X
        shl      ecx, 16
        mov      eax, [send_input_box.top]
        add      eax, EDIT_BOX_TEXT_PAD_Y
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_SECONDARY, edx, esi

  @@:
; separators, on top of content
        call     draw_separators

; dialog on top of everything
        call     dialog_draw

        mcall    SF_REDRAW, SSF_END_DRAW
        call     release_state_lock
        ret



;;============================================================================;;
;;----------------------------------------------------------------------------;;
; join_do_it / join_clicked ;/////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
join_do_it:
        cmp      dword [dialog_join_box.size], 0
        je       .empty

        lea      eax, [dialog_join_input]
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
        mov      [current_window], 1
        call     draw_main_window
        call     start_sync_worker
        call     start_pag_worker
        ret

.show_error:
        mov      dword [pass_input_box.size], 0
        mov      dword [pass_input_box.pos], 0
        and      dword [pass_input_box.flags], not 2
        or       dword [user_input_box.flags], 2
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
        jmp      .send_failed

  @@:
        mov      dword [send_retry_len], 0
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .clear_and_draw

; add the message to the room's own history
        sub      esp, sizeof.Message
        mov      dword [esp + Message.origin_ts], 0                             ; refreshed on next sync
        mov      dword [esp + Message.flags], 0
        mov      dword [esp + Message.edit_ts], 0
        mov      dword [esp + Message.sender_ptr], user_id_buf
        mov      eax, [user_id_len]
        mov      [esp + Message.sender_len], eax
        mov      dword [esp + Message.body_ptr], input_text
        mov      eax, [send_input_box.size]
        mov      [esp + Message.body_len], eax
        lea      esi, [send_context + network_context.ctx_event_id]
        lea      edi, [esp + Message.event_id]
        call     copy_asciiz

; if sync already added this event, skip the local echo
        call     acquire_state_lock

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
        add      esp, sizeof.Message
        test     eax, eax
        jz       @f
        DEBUGF   1, " !Error: could not append sent message\n"

  @@:
; scroll so the newest message is at the bottom of the view
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .scroll_done

        mov      ecx, [ebx + Room.msg_count]
        test    ecx, ecx
        jz       .scroll_done

        dec      ecx                            ; last index
        mov      edx, [ebx + Room.msg_array]
        xor      esi, esi                       ; accumulated height

.scroll_back:
        cmp      ecx, 0
        jl       .scroll_at_top

        push     edx ecx
        mov      ebx, ecx
        imul     ebx, sizeof.Message
        add      ebx, edx
        call     measure_message
        pop      ecx edx

        add      esi, eax
        cmp      esi, [chat_visible_h]
        jae      .scroll_done

        mov      [chat_scroll_offset], ecx
        dec      ecx
        jmp      .scroll_back

.scroll_at_top:
        mov      dword [chat_scroll_offset], 0

.scroll_done:
        call     release_state_lock

.clear_and_draw:
        mov      [send_input_box.size], 0
        mov      [send_input_box.pos], 0
        or       dword [send_input_box.flags], 2                ; refocus after send
        push     dword send_input_box
        call     [edit_box_draw]
        jmp      redraw

.send_failed:
; remember the failed message for a retry
        mov      ecx, [send_input_box.size]
        mov      [send_retry_len], ecx
        mov      esi, input_text
        mov      edi, send_retry_text
        cld
        rep      movsb
        jmp      redraw


;;============================================================================;;
; remove_room_from_array ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Frees a room's message storage and compacts it out of room_array.          ;;
;-----------------------------------------------------------------------------;;
;> IN : ebx = Room* to remove                                                 ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
remove_room_from_array:
        pusha

        test    ebx, ebx
        jz      .done

; free every message's text block
        mov     esi, [ebx + Room.msg_array]
        test    esi, esi
        jz      .free_array

        mov     ecx, [ebx + Room.msg_count]
        test    ecx, ecx
        jz      .free_array

.free_loop:
        push    ebx ecx esi
        mov     edx, [esi + Message.sender_ptr]
        test    edx, edx
        jz      .next_msg
        mcall   SF_SYS_MISC, SSF_MEM_FREE, edx

.next_msg:
        pop     esi ecx ebx
        add     esi, sizeof.Message
        dec     ecx
        jnz     .free_loop

.free_array:
        mov     edx, [ebx + Room.msg_array]
        test    edx, edx
        jz      .shift
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_FREE, edx
        pop     ebx

.shift:
; shift subsequent rooms down
        mov     eax, [room_count]
        test    eax, eax
        jz      .done

        dec     eax                                     ; index of last room
        imul    eax, sizeof.Room
        add     eax, room_array                         ; pointer to last room

        cmp     ebx, eax
        je      .shrink                                 ; removing the last room, nothing to shift

.shift_loop:
        cmp     ebx, eax
        jae     .shrink

        push    eax
        lea     esi, [ebx + sizeof.Room]
        mov     edi, ebx
        mov     ecx, sizeof.Room
        cld
        rep     movsb
        pop     eax

        add     ebx, sizeof.Room
        jmp     .shift_loop

.shrink:
        dec     dword [room_count]

.done:
        popa
        ret


;;============================================================================;;
; remove_room ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Removes a room and keeps the active room selection valid. If the active    ;;
;? room itself is removed, the room that takes its slot (or the new last      ;;
;? room) becomes active. The caller must hold state_lock.                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ecx, edx.                                                    ;;
;;============================================================================;;
remove_room:
; index of the room being removed
        mov      eax, ebx
        sub      eax, room_array
        xor      edx, edx
        mov      ecx, sizeof.Room
        div      ecx

        call     remove_room_from_array

        mov      ecx, [room_count]
        test     ecx, ecx
        jz       .no_rooms

        mov      edx, [active_room]
        cmp      edx, eax
        jb       .set_ptr                               ; before the removed room, unchanged
        ja       .shift_down                            ; after it, moved down one slot

; the active room itself was removed, select the room now in its slot
        cmp      edx, ecx
        jb       @f
        lea      edx, [ecx - 1]                         ; it was the last room

  @@:
        mov      [active_room], edx
        imul     edx, sizeof.Room
        add      edx, room_array
        mov      [active_room_ptr], edx
        mov      eax, [edx + Room.scroll_offset]
        cmp      eax, 0xFFFFFFFF
        jne      @f
        mov      eax, 0x7FFFFFFF

  @@:
        mov      [chat_scroll_offset], eax
        ret

.shift_down:
        dec      edx
        mov      [active_room], edx

.set_ptr:
        imul     edx, sizeof.Room
        add      edx, room_array
        mov      [active_room_ptr], edx
        ret

.no_rooms:
        mov      dword [active_room], 0
        mov      dword [active_room_ptr], 0
        mov      dword [chat_scroll_offset], 0
        ret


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

