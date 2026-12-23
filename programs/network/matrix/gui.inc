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

; send row, from the bottom of the window
        mov     edx, [ysize]
        sub     edx, SEND_ROW_H
        lea     eax, [edx + SEND_BTN_DY]
        mov     [send_btn_y], eax
        lea     eax, [edx + INPUTBOX_DY]
        mov     [send_input_box.top], eax

; the chat ends above the edit bar while editing
        cmp     dword [compose_mode], 0
        je      @f
        sub     edx, COMPOSE_BAR_H

  @@:
        mov     [separator_send_y], edx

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
        mov     eax, [separator_send_y]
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

        mov      eax, [send_btn_y]
        add      eax, BUTTON_LABEL_INSET_Y
        mov      [send_btn_lbl_y], eax

; message box x range, for hovering and right clicks
        mov      eax, [chat_text_x]
        sub      eax, MSG_BOX_PAD_X
        mov      [msg_box_left], eax
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN + SCROLLBAR_WIDTH + SCROLLBAR_GAP + MSG_BOX_GAP_RIGHT
        mov      [msg_box_right], eax

; input box position and width
        mov      eax, [chat_text_x]
        mov      [chat_input_left], eax

        mov      eax, [send_btn_x]
        sub      eax, CHAT_FILE_BTN_GAP + CHAT_FILE_BTN_W
        mov      [file_btn_x], eax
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

; keep the scroll position in range, e.g. after the window grew
        sub     eax, [sidebar_scrollbar.cur_area]
        jns     @f
        xor     eax, eax
  @@:
        cmp     [sidebar_scrollbar.position], eax
        jbe     @f
        mov     [sidebar_scrollbar.position], eax
  @@:
        ret


;;============================================================================;;
; window_fit_screen ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks the initial window position and size: WIN_W x WIN_H, made smaller    ;;
;? and moved up/left if the screen work area (sysfn 48.5) is smaller.         ;;
;;============================================================================;;
window_fit_screen:
        push     ebx ecx edx
        mcall    SF_STYLE_SETTINGS, SSF_GET_SCREEN_AREA

; x: eax = left << 16 + right
        movzx    ecx, ax
        shr      eax, 16
        sub      ecx, eax                                       ; largest size (sysfn 0 sizes are 1 less)
        mov      edx, WIN_W
        call     fit_window_span
        mov      [win_x], eax
        mov      [win_w], edx

; y: ebx = top << 16 + bottom
        movzx    ecx, bx
        shr      ebx, 16
        mov      eax, ebx
        sub      ecx, eax
        mov      edx, WIN_H
        call     fit_window_span
        mov      [win_y], eax
        mov      [win_h], edx

        pop      edx ecx ebx
        ret


;;============================================================================;;
; fit_window_span ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Fits the window on one axis: the wanted size, capped at the largest, and   ;;
;? WIN_OFFSET from the area start, or less if there isn't room.               ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = work area start                                                 ;;
;>      ecx = largest size                                                    ;;
;>      edx = wanted size                                                     ;;
;< OUT: eax = position                                                        ;;
;<      edx = size                                                            ;;
;? Clobbers ecx.                                                              ;;
;;============================================================================;;
fit_window_span:
        cmp      edx, ecx
        jbe      @f
        mov      edx, ecx
  @@:
        sub      ecx, edx                                       ; room left over
        cmp      ecx, WIN_OFFSET
        jbe      @f
        mov      ecx, WIN_OFFSET
  @@:
        add      eax, ecx
        ret


;;============================================================================;;
; define_window ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Begins drawing, defines the window and reads its client size into xsize /  ;;
;? ysize. Call SSF_END_DRAW after the content.                                ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 0 to draw the content                                           ;;
;<      eax = 1 to skip it: rolled up, only lost the focus, or just grown to  ;;
;?      the minimum size (that sends a new redraw)                            ;;
;;============================================================================;;
define_window:
        push     ebx ecx edx esi edi
        call     only_lost_focus
        test     eax, eax
        jnz      .frame_only

        mcall    SF_REDRAW, SSF_BEGIN_DRAW
        call     .frame
        mcall    SF_THREAD_INFO, thread_info, -1

; nothing to draw while rolled up
        test     [thread_info.wnd_state], WIN_STATE_ROLLED_UP
        jnz      .skip

; grow the window if the client area is below the minimum
        mov      edx, -1
        mov      eax, [thread_info.client_box.width]
        cmp      eax, WIN_MIN_CLIENT_W
        jge      @f
        mov      edx, WIN_MIN_CLIENT_W
        sub      edx, eax
        add      edx, [thread_info.box.width]
  @@:
        mov      esi, -1
        mov      eax, [thread_info.client_box.height]
        cmp      eax, WIN_MIN_CLIENT_H
        jge      @f
        mov      esi, WIN_MIN_CLIENT_H
        sub      esi, eax
        add      esi, [thread_info.box.height]
  @@:
        mov      eax, edx
        and      eax, esi
        cmp      eax, -1                                        ; both -1: big enough
        je       .size_ok
        mcall    SF_CHANGE_WINDOW, -1, -1, edx, esi
        jmp      .skip

.size_ok:
        call     window_is_active
        mov      [window_was_active], eax

; inactive, we get no mouse events to take the hand cursor back
        test     eax, eax
        jnz      @f
        call     set_cursor                                     ; eax = 0: the arrow
  @@:
        mov      eax, [thread_info.client_box.width]
        mov      [xsize], eax
        mov      eax, [thread_info.client_box.height]
        mov      [ysize], eax
        call     draw_window_margins
        xor      eax, eax
        pop      edi esi edx ecx ebx
        ret

; no SSF_BEGIN_DRAW: it deletes our buttons, and the click that brings the
; focus back must find them
.frame_only:
        mov      dword [window_was_active], 0
        xor      eax, eax
        call     set_cursor                                     ; the arrow
        call     .frame

.skip:
        mov      eax, 1
        pop      edi esi edx ecx ebx
        ret

.frame:
        mov      edx, WIN_STYLE
        add      edx, [sys_colors.work]
        mcall    SF_CREATE_WINDOW, <[win_x], [win_w]>, <[win_y], [win_h]>, edx, 0, str_title
        ret


;;============================================================================;;
; only_lost_focus ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the kernel asked for this redraw only because we lost the    ;;
;? focus: then the frame changes, but what we drew is still intact.           ;;
;;----------------------------------------------------------------------------;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;? Clears redraw_from_event. Clobbers ebx, ecx, edx.                          ;;
;;============================================================================;;
only_lost_focus:
        xor      eax, eax
        xchg     eax, [redraw_from_event]
        test     eax, eax
        jz       .no
        cmp      dword [window_was_active], 0
        je       .no

        mcall    SF_THREAD_INFO, thread_info, -1
        test     [thread_info.wnd_state], WIN_STATE_ROLLED_UP
        jnz      .no
        mov      eax, [thread_info.client_box.width]
        cmp      eax, [xsize]
        jne      .no
        mov      eax, [thread_info.client_box.height]
        cmp      eax, [ysize]
        jne      .no
        call     window_is_active
        xor      eax, 1
        ret

.no:
        xor      eax, eax
        ret


;;============================================================================;;
; window_is_active ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether our window is the active one (sysfn 18.7).                   ;;
;;----------------------------------------------------------------------------;;
;> IN : thread_info, read with sysfn 9                                        ;;
;< OUT: eax = 1 if active, 0 if not                                           ;;
;;============================================================================;;
window_is_active:
        push     ebx ecx edx
        mcall    SF_SYSTEM, SSF_GET_THREAD_SLOT, [thread_info.PID]
        mov      edx, eax                                       ; our slot
        mcall    SF_SYSTEM, SSF_GET_ACTIVE_WINDOW
        cmp      eax, edx
        sete     al
        movzx    eax, al
        pop      edx ecx ebx
        ret


;;============================================================================;;
; draw_exit_window ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the window while exit waits for the workers: why it waits, and that  ;;
;? closing it again quits at once.                                            ;;
;;============================================================================;;
draw_exit_window:
        pushad
        call     define_window
        test     eax, eax
        jnz      .done

        mov      ebx, [xsize]
        sub      ebx, WIN_MARGIN * 2
        add      ebx, WIN_MARGIN shl 16
        mov      ecx, [ysize]
        sub      ecx, WIN_MARGIN * 2
        add      ecx, WIN_MARGIN shl 16
        mcall    SF_DRAW_RECT, , , [color_bg]

; logging out, or still logging in
        mov      edx, str_exit_logout
        mov      esi, str_exit_logout.length
        cmp      dword [access_token_len], 0
        jne      @f
        mov      edx, str_exit_closing
        mov      esi, str_exit_closing.length

  @@:
        mov      ebx, [xsize]
        mov      eax, esi
        imul     eax, FONT_CHAR_W
        sub      ebx, eax
        sar      ebx, 1
        shl      ebx, 16
        mov      eax, [ysize]
        sub      eax, BODY_LINE_H
        sar      eax, 1
        add      ebx, eax
        mcall    SF_DRAW_TEXT, , [color_txt]

.done:
        mcall    SF_REDRAW, SSF_END_DRAW
        popad
        ret


;;============================================================================;;
; draw_window_margins ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Fills the WIN_MARGIN strips around the content, which the kernel no longer ;;
;? fills for us (WIN_STYLE has "don't fill the work area").                   ;;
;;============================================================================;;
draw_window_margins:
        pushad
        mov      edx, [color_bg]

; top and bottom
        mov      ebx, [xsize]                                   ; <0, xsize>
        mcall    SF_DRAW_RECT, ebx, WIN_MARGIN, edx
        mov      ecx, [ysize]
        sub      ecx, WIN_MARGIN
        shl      ecx, 16
        add      ecx, WIN_MARGIN
        mcall    SF_DRAW_RECT, ebx, ecx, edx

; left and right
        mov      ecx, WIN_MARGIN shl 16
        mov      eax, [ysize]
        sub      eax, WIN_MARGIN * 2
        add      ecx, eax                                       ; <WIN_MARGIN, ysize - 2 * WIN_MARGIN>
        mcall    SF_DRAW_RECT, WIN_MARGIN, ecx, edx
        mov      ebx, [xsize]
        sub      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, WIN_MARGIN
        mcall    SF_DRAW_RECT, ebx, ecx, edx

        popad
        ret


;;============================================================================;;
; theme_init ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Derives the UI colours from the system theme.                              ;;
;;============================================================================;;
theme_init:
        push     ebx ecx edx esi edi
        mcall    SF_STYLE_SETTINGS, SSF_GET_COLORS, sys_colors, sizeof.system_colors

; system colours, without the top byte
        mov      eax, [sys_colors.work]
        and      eax, 0x00FFFFFF
        mov      [color_bg], eax
        mov      eax, [sys_colors.work_graph]
        and      eax, 0x00FFFFFF
        mov      [color_line], eax
        mov      eax, [sys_colors.work_button]
        and      eax, 0x00FFFFFF
        mov      [color_btn], eax
        mov      eax, [sys_colors.work_button_text]
        and      eax, 0x00FFFFFF
        or       eax, FONT_ATTR
        mov      [color_btn_text], eax
        mov      esi, [sys_colors.work_text]
        and      esi, 0x00FFFFFF                                ; esi = text
        mov      eax, esi
        or       eax, FONT_ATTR
        mov      [color_txt], eax

; dark theme: background luma, (2R + 5G + B) / 8
        mov      eax, [color_bg]
        movzx    ecx, ah                                        ; G
        movzx    edx, al                                        ; B
        shr      eax, 16                                        ; R
        lea      eax, [eax * 2 + edx]
        lea      ecx, [ecx * 4 + ecx]
        add      eax, ecx
        xor      ecx, ecx
        cmp      eax, THEME_DARK_LUMA * 8
        setb     cl
        mov      [theme_dark], ecx

; secondary text
        mov      eax, esi
        mov      ebx, [color_bg]
        mov      ecx, THEME_MIX_SECONDARY
        call     mix_color
        mov      edi, eax                                       ; edi = raw secondary
        or       eax, FONT_ATTR
        mov      [color_txt_secondary], eax
        mov      eax, edi
        or       eax, FONT_ATTR_SMALL
        mov      [color_txt_edited], eax

; shades of the background
        mov      ebx, esi
        mov      eax, [color_bg]
        mov      ecx, THEME_MIX_SHADE
        call     mix_color
        mov      [color_bg_sidebar], eax
        mov      [color_bg_status], eax
        mov      [color_bg_hover], eax

        mov      eax, [color_bg]
        mov      ecx, THEME_MIX_ROOM
        call     mix_color
        mov      [color_btn_room], eax
        mov      [color_bg_card], eax
        mov      [chat_scrollbar.bg_color], eax
        mov      [sidebar_scrollbar.bg_color], eax

; tints
        mov      eax, [color_bg]
        mov      ebx, COLOR_RAW_ACCENT
        mov      ecx, THEME_MIX_TINT
        call     mix_color
        mov      [color_bg_loading], eax
        mov      eax, [color_bg_card]
        mov      ecx, THEME_MIX_FILE_BTN
        call     mix_color
        mov      [color_bg_file_btn], eax

        mov      eax, [color_bg]
        mov      ebx, COLOR_RAW_ERROR
        call     mix_color
        mov      [color_bg_sync_error], eax

        mov      eax, [color_bg]
        mov      ebx, COLOR_RAW_AMBER
        mov      ecx, THEME_MIX_WARNING
        call     mix_color
        mov      [color_bg_warning], eax

        mov      eax, FONT_ATTR or COLOR_RAW_WARNING
        cmp      [theme_dark], 0
        je       @f
        mov      eax, FONT_ATTR or COLOR_RAW_WARNING_LIGHT
  @@:
        mov      [color_txt_warning], eax

; scrollbars
        mov      eax, [color_bg]
        mov      [chat_scrollbar.front_color], eax
        mov      [sidebar_scrollbar.front_color], eax
        mov      [chat_scrollbar.line_color], edi
        mov      [sidebar_scrollbar.line_color], edi

; sender names: lightened on a dark theme
        xor      edx, edx
  @@:
        mov      eax, [sender_palette + edx * 4]
        cmp      [theme_dark], 0
        je       .sender_set
        mov      ebx, 0x00FFFFFF
        mov      ecx, THEME_MIX_SENDER
        call     mix_color
  .sender_set:
        or       eax, FONT_ATTR
        mov      [sender_colors + edx * 4], eax
        inc      edx
        cmp      edx, NUM_SENDER_COLORS
        jb       @b

; login fields, sunken as in SETUP: work_light inside, the left and top
; edge 1/8 darker, the right and bottom edge lighter
        mov      eax, [sys_colors.work_light]
        and      eax, 0x00FFFFFF
        mov      [color_field], eax
        mov      edx, eax
        shr      edx, 3
        and      edx, 0x1F1F1F
        mov      ecx, eax
        sub      ecx, edx
        mov      [color_field_dark], ecx
        or       eax, 0x1F1F1F
        mov      [color_field_light], eax
        mov      eax, esi
        mov      ebx, [color_field]
        mov      ecx, THEME_MIX_SECONDARY
        call     mix_color
        or       eax, FONT_ATTR
        mov      [color_field_hint], eax                        ; placeholder text

; login edit boxes: their border is the dark edge, draw_login_field_edges
; draws the light one over it
        mov      eax, [color_field]
        mov      ebx, esi
        mov      ecx, THEME_MIX_SELECTION
        call     mix_color
        mov      ebx, eax                                       ; selection
        mov      eax, [color_field]
        mov      ecx, [color_field_dark]                        ; focused border
        mov      edx, ecx                                       ; blurred border
        push     esi
        or       esi, EDIT_FONT_ATTR                            ; text
        mov      edi, user_input_box
        call     .set_edit_box
        mov      edi, pass_input_box
        call     .set_edit_box
        pop      esi

; other edit boxes
        mov      eax, [color_bg]
        mov      ebx, esi
        mov      ecx, THEME_MIX_SELECTION
        call     mix_color
        mov      ebx, eax                                       ; selection
        mov      eax, [color_bg]
        mov      ecx, COLOR_RAW_ACCENT                          ; focused border
        mov      edx, [color_line]                              ; blurred border
        or       esi, EDIT_FONT_ATTR                            ; text
        mov      edi, dialog_join_box
        call     .set_edit_box

; the send box has no border
        mov      ecx, eax
        mov      edx, eax
        mov      edi, send_input_box
        call     .set_edit_box

        pop      edi esi edx ecx ebx
        ret

.set_edit_box:
        mov      ed_color, eax
        mov      shift_color, ebx
        mov      ed_focus_border_color, ecx
        mov      ed_blur_border_color, edx
        mov      ed_text_color, esi
        ret


;;============================================================================;;
; mix_color ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Mixes two colours, channel by channel.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = colour A (0x00RRGGBB)                                           ;;
;>      ebx = colour B (0x00RRGGBB)                                           ;;
;>      ecx = share of B, in sixteenths (0..16)                               ;;
;< OUT: eax = A + (B - A) * ecx / 16                                          ;;
;;============================================================================;;
mix_color:
        push     ebx ecx edx esi edi ebp
        mov      ebp, ecx
        mov      esi, eax
        mov      edi, ebx
        xor      ebx, ebx                                       ; result
        xor      ecx, ecx                                       ; channel shift
.channel:
        mov      eax, edi
        shr      eax, cl
        movzx    eax, al
        mov      edx, esi
        shr      edx, cl
        movzx    edx, dl
        sub      eax, edx
        imul     eax, ebp
        sar      eax, 4
        add      eax, edx
        shl      eax, cl
        or       ebx, eax
        add      cl, 8
        cmp      cl, 24
        jb       .channel

        mov      eax, ebx
        pop      ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; hash_sender_color ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Deterministically maps the sender MXID to one of NUM_SENDER_COLORS colors. ;;
;? Uses FNV-1a: same MXID always yields the same index, similar MXIDs yield   ;;
;? different indices.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : [ds_sender_ptr], [ds_sender_len]                                      ;;
;< OUT: ebp = color, with FONT_ATTR                                           ;;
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
        mov      ebp, [sender_colors + eax * 4]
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
;? Draws a message's timestamp, or "not sent" for a failed echo.              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      edi = Y pixel (the sender line's Y)                                   ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
draw_timestamp:
        push    ebx edi

; X after the sender name
        mov      eax, [ds_drawn_len]
        imul     eax, FONT_CHAR_W
        add      eax, [chat_text_x]
        add      eax, TIMESTAMP_GAP_CHARS * FONT_CHAR_W
        shl      eax, 16
        add      eax, edi
        push     eax

        mov      eax, [ebx + Message.origin_ts]
        test     eax, eax
        jz       .no_time

        call     format_timestamp
        pop      ecx
        mcall    SF_DRAW_TEXT, ecx, [color_txt_secondary], ts_buf, TIMESTAMP_WIDTH_CHARS
        jmp      .done

; no time until the server confirms it
.no_time:
        pop      ecx
        test     dword [ebx + Message.flags], MESSAGE_FLAG_FAILED
        jz       .done
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_ERROR, str_not_sent, str_not_sent.size

.done:
        pop     edi ebx
        ret


;;============================================================================;;
; draw_send_placeholder ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Placeholder in the empty send box. Called after every box_lib call that    ;;
;? may draw the box: it clears the background, placeholder included.          ;;
;;============================================================================;;
draw_send_placeholder:
        pushad
        mov      edi, send_input_box
        mov      edx, str_send_placeholder
        mov      esi, str_send_placeholder.size
        mov      ecx, [color_txt_secondary]
        call     draw_input_placeholder
        popad
        ret


;;============================================================================;;
; draw_user_placeholder ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The username box's placeholder, as draw_send_placeholder.                  ;;
;;============================================================================;;
draw_user_placeholder:
        pushad
        mov      edi, user_input_box
        mov      edx, str_user_placeholder
        mov      esi, str_user_placeholder.size
        mov      ecx, [color_field_hint]
        call     draw_input_placeholder
        popad
        ret


;;============================================================================;;
; draw_input_placeholder ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a placeholder in an edit box if it is empty.                         ;;
;;----------------------------------------------------------------------------;;
;> IN : edi = edit_box                                                        ;;
;>      edx = text                                                            ;;
;>      esi = its length                                                      ;;
;>      ecx = its colour, with the font bits                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx.                                                         ;;
;;============================================================================;;
draw_input_placeholder:
        cmp      dword ed_size, 0
        jne      .done
        mov      ebx, ed_left
        add      ebx, EDIT_BOX_TEXT_PAD_X
        shl      ebx, 16
        add      ebx, ed_top
        add      ebx, EDIT_BOX_TEXT_PAD_Y
        mcall    SF_DRAW_TEXT

.done:
        ret


;;============================================================================;;
; draw_text_ellipsized ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws text at a position, ellipsizing with "..." if it exceeds max_chars.  ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text ptr                                                        ;;
;>      esi = text length in bytes (excluding NUL)                            ;;
;>      ecx = packed <x, y>                                                   ;;
;>      eax = max characters allowed                                          ;;
;>      ebx = text color                                                      ;;
;< OUT: eax = characters drawn                                                ;;
;;============================================================================;;
draw_text_ellipsized:
        push    ebx ecx edx esi edi ebp
        mov     ebp, ebx                        ; color for draw_dte
        mov     edi, eax                        ; max characters

        xor     eax, eax
        test    esi, esi
        jz      .done

; fits as-is?
        call    utf8_length
        cmp     eax, edi
        jbe     .full

; keep max - 3 characters, then "..."
        mov     eax, edi
        sub     eax, ELLIPSIS_CHARS
        jns     @f
        xor     eax, eax

  @@:
        push    eax                             ; characters kept
        call    utf8_prefix
        test    eax, eax
        jz      .dots
        mov     esi, eax
        push    ecx
        call    draw_dte
        pop     ecx

.dots:
        mov     eax, [esp]
        imul    eax, FONT_CHAR_W
        shl     eax, 16
        add     ecx, eax
        mov     edx, str_ellipsis
        mov     esi, ELLIPSIS_CHARS
        call    draw_dte
        pop     eax
        add     eax, ELLIPSIS_CHARS
        jmp     .done

.full:
        push    eax
        call    draw_dte
        pop     eax

.done:
        pop     ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; draw_outer_frame ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the 1-px rectangle just outside the content area.                    ;;
;;============================================================================;;
draw_outer_frame:
        push     eax ebx ecx edx

        mov      edx, [color_line]

; top
        mov      ebx, WIN_FRAME_GAP shl 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN
        add      ebx, eax
        mov      ecx, WIN_FRAME_GAP shl 16
        add      ecx, WIN_FRAME_GAP
        mcall    SF_DRAW_LINE, ebx, ecx, edx

; bottom
        mov      ebx, WIN_FRAME_GAP shl 16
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
        mov      ebx, WIN_FRAME_GAP shl 16
        add      ebx, WIN_FRAME_GAP
        mov      ecx, WIN_FRAME_GAP shl 16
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
        mov      ecx, WIN_FRAME_GAP shl 16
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

        mov      edx, [color_line]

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
        mov      ecx, [separator_send_y]
        shl      ecx, 16
        add      ecx, [separator_send_y]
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
        mov     dword [load_older_shown], 0
        mov     dword [status_icon], 0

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

; idle with history left: offer to load it, the room may be too short to scroll
        cmp     dword [ebx + Room.prev_batch_len], 0
        jne     .load_older

        cmp     dword [ebx + Room.msg_count], 0
        je      .done

.start_of_room:
        mov     edi, str_room_start
        mov     dword [status_len], str_room_start.size
        mov     eax, [color_bg_status]
        mov     [status_bg], eax
        mov     dword [status_fg], COLOR_TXT_ACCENT
        jmp     .draw

.load_older:
        mov     dword [load_older_shown], 1
        mov     dword [status_icon], icon_reload
        mov     eax, [color_bg_warning]
        mov     [status_bg], eax
        mov     eax, [color_txt_warning]
        mov     [status_fg], eax

; why it stopped too, if the strip is wide enough
        mov     edi, str_load_older_long
        mov     dword [status_len], str_load_older_long.size
        mov     eax, [xsize]
        sub     eax, SIDEBAR_WIDTH + PANEL_GAP + WIN_MARGIN * 2 + SCROLLBAR_WIDTH + SCROLLBAR_GAP
        cmp     eax, str_load_older_long.size * FONT_CHAR_W + FILE_ICON_SIZE + STRIP_ICON_GAP + STRIP_TEXT_PAD * 2
        jae     .draw
        mov     edi, str_load_older
        mov     dword [status_len], str_load_older.size
        jmp     .draw

.loading:
        mov     edi, str_loading_hist
        mov     dword [status_len], str_loading_hist.size
        mov     eax, [color_bg_loading]
        mov     [status_bg], eax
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
        mov     eax, [color_bg_sync_error]
        mov     [status_bg], eax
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
        cmp     dword [status_icon], 0
        je      @f
        add     ecx, FILE_ICON_SIZE + STRIP_ICON_GAP    ; the icon goes left of the text
  @@:
        sar     ecx, 1
        sub     eax, ecx                                ; text X, or the icon's

        cmp     dword [status_icon], 0
        je      .text
        push    eax esi
        mov     edx, eax
        shl     edx, 16
        add     edx, WIN_MARGIN + CHAT_HEADER_H + (LOADING_STRIP_H - FILE_ICON_SIZE) / 2
        mov     esi, [status_icon]
        mov     ebx, [status_bg]
        mov     eax, [status_fg]
        and     eax, 0x00FFFFFF                         ; without the font bits
        call    draw_mono_icon
        pop     esi eax
        add     eax, FILE_ICON_SIZE + STRIP_ICON_GAP

.text:
        shl     eax, 16
        add     eax, WIN_MARGIN + CHAT_HEADER_H + (LOADING_STRIP_H - 16) / 2
        mov     ecx, eax

        mov     edx, edi
        mcall   SF_DRAW_TEXT, ecx, [status_fg], edx, esi

.done:
        pop     edi esi edx ecx ebx
        ret


;;============================================================================;;
; load_older_at_mouse ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Whether the mouse is on the "Load older messages" strip.                   ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if it is, 0 if not                                            ;;
;;============================================================================;;
load_older_at_mouse:
        push     ebx ecx edx
        xor      ecx, ecx
        cmp      dword [load_older_shown], 0
        je       .done
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION
        movsx    edx, ax                                        ; y
        sar      eax, 16                                        ; x

        sub      edx, WIN_MARGIN + CHAT_HEADER_H
        cmp      edx, LOADING_STRIP_H
        jae      .done

        sub      eax, WIN_MARGIN + SIDEBAR_WIDTH + PANEL_GAP
        mov      ebx, [xsize]
        sub      ebx, SIDEBAR_WIDTH + PANEL_GAP + WIN_MARGIN * 2 + SCROLLBAR_WIDTH + SCROLLBAR_GAP
        cmp      eax, ebx
        jae      .done
        inc      ecx

.done:
        mov      eax, ecx
        pop      edx ecx ebx
        ret


;;============================================================================;;
; load_older_click ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Starts loading older messages if the mouse is on the "Load older           ;;
;? messages" strip. A fresh start: the chain and auto limits reset.           ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = 1 if the mouse was on the strip, 0 if not                       ;;
;;============================================================================;;
load_older_click:
        call     load_older_at_mouse
        test     eax, eax
        jz       .done
        push     ebx
        mov      dword [pag_chain_count], 0
        mov      dword [auto_pag_count], 0
        call     acquire_state_lock                             ; sets eax
        call     maybe_enqueue_pagination
        call     release_state_lock
        call     draw_room_status_strip                         ; now "Loading..."
        pop      ebx
        mov      eax, 1

.done:
        ret



;;============================================================================;;
; draw_compose_mark ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a bar in its sender's colour left of the message edited or replied   ;;
;? to, if this is it.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* (its box in msg_box_top / msg_box_bottom)              ;;
;;============================================================================;;
draw_compose_mark:
        cmp      dword [compose_mode], 0
        je       .done
        pushad
        lea      esi, [ebx + Message.event_id]
        mov      edi, compose_event_id

.compare:
        mov      al, [esi]
        cmp      al, [edi]
        jne      .not_it
        inc      esi
        inc      edi
        test     al, al
        jnz      .compare

        call     message_sender_color
        and      eax, 0x00FFFFFF
        mov      edx, eax
        mov      ebx, [msg_box_left]
        shl      ebx, 16
        add      ebx, COMPOSE_MARK_W
        mov      ecx, [msg_box_top]
        mov      eax, [msg_box_bottom]
        sub      eax, ecx
        shl      ecx, 16
        add      ecx, eax
        mcall    SF_DRAW_RECT

.not_it:
        popad

.done:
        ret


;;============================================================================;;
; draw_compose_bar ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the bar between the chat and the input row: "Editing message" or     ;;
;? "Replying to name: first line", then the Esc hint.                         ;;
;;============================================================================;;
draw_compose_bar:
        pushad
        mov      ebx, (WIN_MARGIN + SIDEBAR_WIDTH + 1) shl 16
        mov      eax, [xsize]
        sub      eax, WIN_MARGIN * 2 + SIDEBAR_WIDTH + 1
        add      ebx, eax
        mov      ecx, [separator_send_y]
        inc      ecx
        shl      ecx, 16
        add      ecx, COMPOSE_BAR_H - 1
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_status]

; ecx = where the next part goes, ebp = characters left for it
        mov      ecx, [chat_text_x]
        shl      ecx, 16
        add      ecx, [separator_send_y]
        add      ecx, 1 + (COMPOSE_BAR_H - 16) / 2
        mov      ebp, [chat_wrap_chars]
        sub      ebp, str_compose_hint.size

        mov      edx, str_compose_editing
        mov      esi, str_compose_editing.size
        cmp      dword [compose_mode], COMPOSE_REPLY
        jne      .last_part
        mov      edx, str_compose_replying
        mov      esi, str_compose_replying.size
        mov      eax, ebp
        mov      ebx, [color_txt_secondary]
        call     .part

; the name, in its colour (called under the lock by draw_main_window)
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .hint
        mov      eax, compose_event_id
        call     find_message_by_event_id
        test     ebx, ebx
        jz       .hint
        push     ebx
        call     message_sender_color
        push     eax
        mov      eax, [active_room_ptr]
        call     message_sender_name
        pop      ebx
        mov      eax, COMPOSE_NAME_CHARS
        cmp      eax, ebp
        jle      @f
        mov      eax, ebp

  @@:
        call     .part
        pop      ebx

; a file: ": ", its icon and name
        cmp      dword [ebx + Message.media_ptr], 0
        je       .reply_text
        push     ebx
        mov      word [reply_line], ': '
        mov      edx, reply_line
        mov      esi, 2
        mov      eax, ebp
        mov      ebx, [color_txt_secondary]
        call     .part
        pop      ebx
        mov      eax, ebp
        mov      edx, [color_bg_status]
        call     draw_file_ref
        sub      ebp, eax
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax
        jmp      .hint

; ": " and the first line, one character more than fits so a longer one gets "..."
.reply_text:
        mov      edi, reply_line
        mov      word [edi], ': '
        add      edi, 2
        mov      edx, [ebx + Message.body_ptr]
        mov      esi, [ebx + Message.body_len]
        dec      esi                                            ; drop NUL
        jle      .first_line_done
        call     text_first_line
        lea      eax, [ebp + 1]
        cmp      eax, REPLY_TEXT_CHARS_MAX
        jbe      @f
        mov      eax, REPLY_TEXT_CHARS_MAX

  @@:
        call     utf8_prefix
        push     ecx
        mov      ecx, eax
        mov      esi, edx
        cld
        rep      movsb
        pop      ecx

.first_line_done:
        mov      edx, reply_line
        mov      esi, edi
        sub      esi, reply_line

.last_part:
        mov      eax, ebp
        mov      ebx, [color_txt_secondary]
        call     .part

.hint:
        mcall    SF_DRAW_TEXT, ecx, [color_txt_secondary], str_compose_hint, str_compose_hint.size
        popad
        ret

; edx/esi (UTF-8) in colour ebx, at most eax characters, then ecx and ebp move past it
.part:
        cmp      eax, ELLIPSIS_CHARS + 1
        jl       .part_done                                     ; no room
        call     draw_text_ellipsized
        sub      ebp, eax
        imul     eax, FONT_CHAR_W
        shl      eax, 16
        add      ecx, eax

.part_done:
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
        mov     ebx, [color_txt]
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
        mov     ebx, [color_txt_secondary]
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
; draw_unread_badge ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a room's unread count ("99+" above 99) right-aligned on its sidebar  ;;
;? button, red when the user was mentioned.                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Room*                                                           ;;
;>      edi = Y of the room button                                            ;;
;< OUT: eax = pixels the badge takes from the room name                       ;;
;;============================================================================;;
draw_unread_badge:
        push     ebx ecx edx esi edi

; badge text
        mov      eax, [ebx + Room.unread_count]
        push     edi
        mov      edi, badge_text
        cmp      eax, 99
        jbe      @f
        mov      dword [badge_text], '99+'
        add      edi, 3
        jmp      .have_text

  @@:
        call     itoa_decimal

.have_text:
        sub      edi, badge_text
        mov      esi, edi                           ; characters
        pop      edi

        mov      edx, COLOR_BADGE_BG
        cmp      dword [ebx + Room.highlight_count], 0
        je       @f
        mov      edx, COLOR_BADGE_MENTION_BG

  @@:
; box, right-aligned on the name line
        mov      eax, esi
        imul     eax, FONT_CHAR_W
        add      eax, BADGE_PAD_X * 2               ; badge width
        push     eax
        mov      ebx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_W - SIDEBAR_BUTTON_PAD_X
        sub      ebx, eax                           ; badge left
        push     ebx
        shl      ebx, 16
        add      ebx, eax
        mov      ecx, edi
        add      ecx, SIDEBAR_BUTTON_PAD_Y - BADGE_PAD_Y
        shl      ecx, 16
        add      ecx, BADGE_H
        mcall    SF_DRAW_RECT, ebx, ecx, edx

; count
        pop      ebx
        add      ebx, BADGE_PAD_X
        shl      ebx, 16
        add      ebx, edi
        add      ebx, SIDEBAR_BUTTON_PAD_Y
        mcall    SF_DRAW_TEXT, ebx, COLOR_BADGE_TEXT, badge_text, esi

        pop      eax
        add      eax, BADGE_GAP

        pop      edi esi edx ecx ebx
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

        mov      esi, [color_btn_room]
        cmp      ebx, [active_room_ptr]
        jne      .color_set
        mov      esi, [color_bg]

.color_set:
; draw room button
        push     ebx
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mov      edx, [ebx + Room.button]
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

; unread badge, never on the open room
        mov      dword [badge_reserve], 0
        cmp      ebx, [active_room_ptr]
        je       .no_badge
        cmp      dword [ebx + Room.unread_count], 0
        je       .no_badge
        call     draw_unread_badge
        mov      [badge_reserve], eax

.no_badge:
; draw room name, bold and shortened when it has a badge
        push     ebx
        lea      edx, [ebx + Room.name]
        mov      esi, [ebx + Room.name_len]
        test     esi, esi
        jz       .no_room_name
        dec      esi

        mov      eax, SIDEBAR_BUTTON_W - SIDEBAR_BUTTON_TEXT_PAD
        sub      eax, [badge_reserve]
        push     edx
        xor      edx, edx
        mov      ecx, FONT_CHAR_W
        div      ecx                                ; characters that fit
        pop      edx

        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_PAD_X
        shl      ecx, 16
        add      ecx, edi
        add      ecx, SIDEBAR_BUTTON_PAD_Y
        mov      ebx, [color_txt]
        cmp      dword [badge_reserve], 0
        setne    byte [dte_bold]
        call     draw_text_ellipsized
        mov      dword [dte_bold], 0

.no_room_name:
        pop      ebx

.skip:
        popa

        add      ebx, sizeof.Room
        add      edi, SIDEBAR_BUTTON_H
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
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

; notice box
        mov      ebx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH - SIDEBAR_CONTENT_MARGIN * 2
        mov      ecx, [sidebar_list_bottom]
        add      ecx, SIDEBAR_NOTICE_GAP
        shl      ecx, 16
        add      ecx, SIDEBAR_NOTICE_H - SIDEBAR_NOTICE_GAP
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_warning]

; two lines of text
        mov      edi, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_NOTICE_PAD
        shl      edi, 16
        add      edi, [sidebar_list_bottom]
        add      edi, SIDEBAR_NOTICE_GAP + SIDEBAR_NOTICE_PAD
        mcall    SF_DRAW_TEXT, edi, [color_txt_warning], str_room_limit_1, str_room_limit_1.size
        add      edi, SENDER_LINE_H
        mcall    SF_DRAW_TEXT, edi, [color_txt_warning], str_room_limit_2, str_room_limit_2.size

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
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

; clear bottom strip
        mov      ebx, WIN_MARGIN
        shl      ebx, 16
        add      ebx, SIDEBAR_WIDTH
        mov      ecx, [sidebar_list_bottom]
        sub      ecx, SIDEBAR_BUTTON_H
        shl      ecx, 16
        add      ecx, SIDEBAR_BUTTON_H
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

; clear below the last room
        mov      eax, [room_count]
        imul     eax, SIDEBAR_BUTTON_H
        add      eax, [sidebar_list_top]
        sub      eax, [sidebar_scrollbar.position]
        mov      ecx, [sidebar_list_bottom]
        sub      ecx, eax
        jle      @f
        shl      eax, 16
        add      ecx, eax
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

  @@:
; draw buttons on top
        call     draw_sidebar_rooms

        mov      eax, [sidebar_scrollbar.max_area]
        cmp      eax, [sidebar_scrollbar.cur_area]
        jbe      .no_scrollbar

        mov      dword [sidebar_scrollbar.all_redraw], 1
        push     dword sidebar_scrollbar
        call     [scrollbar_draw]
        jmp      .done

; all rooms fit: clear where the scrollbar was
.no_scrollbar:
        movzx    ebx, [sidebar_scrollbar.x_pos]
        shl      ebx, 16
        add      ebx, SIDEBAR_SCROLLBAR_W
        mov      ecx, [sidebar_list_top]
        mov      eax, [sidebar_list_bottom]
        sub      eax, ecx
        shl      ecx, 16
        add      ecx, eax
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

.done:
        call     draw_sidebar_notice
        call     release_state_lock
        ret


;;============================================================================;;
; clamp_chat_scroll ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Limits chat_scroll_offset to chat_bottom_index (also resolves 0x7FFFFFFF). ;;
;;============================================================================;;
clamp_chat_scroll:
        push     eax

        call     chat_bottom_index
        cmp      [chat_scroll_offset], eax
        jbe      @f
        mov      [chat_scroll_offset], eax

  @@:
        pop      eax
        ret


;;============================================================================;;
; chat_bottom_index ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the scroll offset that shows the newest messages: the first index    ;;
;? from which all remaining messages fit in the chat area.                    ;;
;? If the last message alone is taller than the area, that is its index.      ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = message index in the active room, 0 if there are no messages    ;;
;;============================================================================;;
chat_bottom_index:
        push     ebx ecx edx esi

        xor      esi, esi
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .done
        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .done

; walk back from the last message
        dec      ecx
        mov      esi, ecx
        mov      eax, ecx
        imul     eax, sizeof.Message
        mov      ebx, [ebx + Room.msg_array]
        add      ebx, eax
        xor      edx, edx                               ; accumulated height

.scan:
        push     ecx edx
        call     measure_message
        pop      edx ecx
        add      edx, eax
        cmp      edx, [chat_visible_h]
        ja       .done
        mov      esi, ecx                               ; this one still fits
        test     ecx, ecx
        jz       .done
        dec      ecx
        sub      ebx, sizeof.Message
        jmp      .scan

.done:
        mov      eax, esi
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; update_chat_scrollbar ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sets the chat scrollbar fields, in messages. The visible part is what fits ;;
;? at the bottom, so scrolling stops exactly at chat_bottom_index.            ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax.                                                              ;;
;;============================================================================;;
update_chat_scrollbar:
        push     ebx

        xor      eax, eax
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       @f
        mov      eax, [ebx + Room.msg_count]

  @@:
        mov      [chat_scrollbar.max_area], eax
        mov      ebx, eax
        call     chat_bottom_index
        sub      ebx, eax
        jnz      @f
        inc      ebx                                    ; no messages, keep it non-zero

  @@:
        mov      [chat_scrollbar.cur_area], ebx
        mov      eax, [chat_scroll_offset]
        mov      [chat_scrollbar.position], eax

        pop      ebx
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
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg]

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
        mov      eax, [separator_send_y]
        sub      eax, WIN_MARGIN
        sub      eax, CHAT_HEADER_H
        add      ecx, eax
        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg]

; draw the header & status strip
        call     draw_chat_header
        call     draw_room_status_strip

; scrollbar geometry & fields
        mov      ax, WIN_MARGIN + CHAT_HEADER_H + 12
        mov      [chat_scrollbar.y_pos], ax
        mov      eax, [chat_visible_h]
        mov      [chat_scrollbar.y_size], ax

        call     update_chat_scrollbar

; message list
        call     draw_message_list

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
; draw_message_list ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the active room's messages, starting at chat_scroll_offset. The      ;;
;? caller must hold state_lock.                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi, edi, ebp.                                ;;
;;============================================================================;;
draw_message_list:
        mov      dword [msg_hit_count], 0
        xor      eax, eax
        xchg     eax, [hover_body_ptr]
        mov      [hover_prev], eax
        call     chat_mouse_y
        mov      [hover_mouse_y], eax
        mov      dword [file_btn_hover], 0

; a full draw remembers what it showed, links and buttons included
; a partial repaint keeps them: they haven't moved
        mov      dword [dwt_record_links], 0
        cmp      dword [msg_draw_partial], 0
        jne      @f
        mov      dword [dwt_record_links], 1
        mov      dword [link_hit_count], 0
        mov      dword [file_hit_count], 0
        call     drawn_state
        mov      [drawn_room], eax
        mov      [drawn_count], ecx
        mov      [drawn_offset], edx

  @@:
        mov      ebx, [active_room_ptr]
        test     ebx, ebx
        jz       .done

        mov      ecx, [ebx + Room.msg_count]
        test     ecx, ecx
        jz       .done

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

; stop if the sender line doesn't fit
; a message crossing the bottom is drawn clipped
        mov      eax, edi
        add      eax, SENDER_LINE_H
        cmp      eax, [separator_send_y]
        ja       .done

; its box: the message and half the gap on each side, clipped above the send row
        mov      eax, edi
        sub      eax, MESSAGE_GAP / 2
        mov      [msg_box_top], eax
        mov      eax, edi
        add      eax, [msg_loop_h]
        sub      eax, MESSAGE_GAP / 2
        cmp      eax, [separator_send_y]
        jbe      .box_clipped
        mov      eax, [separator_send_y]

.box_clipped:
        mov      [msg_box_bottom], eax

; highlighted: the menu's message while it is open, otherwise the one under the mouse
        xor      ecx, ecx
        mov      eax, [ebx + Message.body_ptr]
        cmp      dword [menu_pid], 0
        je       .hover_by_mouse
        cmp      eax, [menu_body_ptr]
        jne      .hover_known
        inc      ecx
        jmp      .hover_known

.hover_by_mouse:
        mov      edx, [hover_mouse_y]
        cmp      edx, [msg_box_top]
        jl       .hover_known
        cmp      edx, [msg_box_bottom]
        jge      .hover_known
        inc      ecx

.hover_known:
        test     ecx, ecx
        jz       .record_hit
        mov      [hover_body_ptr], eax

; remember the box, for hovering and right clicks
.record_hit:
        mov      edx, [msg_hit_count]
        cmp      edx, MSG_HIT_MAX
        jae      .hit_done
        imul     edx, sizeof.MsgHit
        add      edx, msg_hits
        mov      [edx + MsgHit.body_ptr], eax
        mov      esi, [msg_box_top]
        mov      [edx + MsgHit.top], esi
        mov      esi, [msg_box_bottom]
        mov      [edx + MsgHit.bottom], esi
        inc      dword [msg_hit_count]

.hit_done:
; a partial repaint draws only the old and the new hovered message
        cmp      dword [msg_draw_partial], 0
        je       .background
        test     ecx, ecx
        jnz      .background
        cmp      eax, [hover_prev]
        jne      .advance

.background:
        mov      edx, [color_bg_hover]
        test     ecx, ecx
        jnz      .fill
        cmp      dword [msg_draw_partial], 0
        je       .draw_sender                                   ; already cleared
        mov      edx, [color_bg]

.fill:
        push     ebx edi
        mov      eax, [msg_box_left]
        mov      ebx, [msg_box_right]
        sub      ebx, eax
        shl      eax, 16
        add      ebx, eax                                       ; <x, w>
        mov      ecx, [msg_box_top]
        mov      eax, [msg_box_bottom]
        sub      eax, ecx
        shl      ecx, 16
        add      ecx, eax                                       ; <y, h>
        mcall    SF_DRAW_RECT, ebx, ecx, edx
        pop      edi ebx

.draw_sender:
        call     draw_compose_mark

; draw sender name
        call     draw_sender
        call     draw_timestamp
        add      edi, SENDER_LINE_H
        add      edi, SENDER_BODY_GAP

; a reply shows what it answers first
        cmp      byte [ebx + Message.reply_to], 0
        je       @f
        call     draw_reply_context
        add      edi, BODY_LINE_H

  @@:
; a file shows its card, then the caption
        cmp      dword [ebx + Message.media_ptr], 0
        je       @f
        call     draw_file_card
        add      edi, FILE_CARD_H + FILE_CARD_GAP

  @@:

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
        mov      eax, [ebx + Message.mentions]
        mov      [md_mentions], eax
        call     parse_markdown
        pop      edi ecx ebx

        mov      eax, [chat_text_x]
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        test     dword [ebx + Message.flags], MESSAGE_FLAG_PENDING or MESSAGE_FLAG_SAVING
        setnz    byte [draw_dimmed]
        call     draw_wrapped_text
        mov      dword [draw_dimmed], 0
        jmp      .body_drawn

.no_body:
        mov      dword [dwt_last_line_len], 0

.body_drawn:
; edited marker (placed at the end of the message body if fits, or on the next line if not)
        call     message_marker
        test     edx, edx
        jz       .advance

; skip the marker if the message is clipped
        mov      eax, [msg_loop_y]
        add      eax, [msg_loop_h]
        sub      eax, MESSAGE_GAP
        cmp      eax, [separator_send_y]
        ja       .advance

; Y of the top of the last line: the body's, or the marker's own
        mov      edi, [msg_loop_y]
        add      edi, [msg_loop_h]
        sub      edi, MESSAGE_GAP
        sub      edi, BODY_LINE_H

; X end of last body line
        mov      eax, [dwt_last_line_len]
        imul     eax, FONT_CHAR_W
        add      eax, [chat_text_x]

; marker font width
        call     message_marker
        mov      ecx, esi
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
        jmp      .draw_marker

.edited_overflow:
        mov      eax, [chat_text_x]
        shl      eax, 16
        add      eax, edi

.draw_marker:
        push     ebx
        push     eax
        call     message_marker
        pop      ebx                                            ; <x, y>
        mcall    SF_DRAW_TEXT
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

.done:
; links may have moved under a still mouse
        cmp      dword [msg_draw_partial], 0
        jne      @f
        call     update_link_cursor

  @@:
        ret


;;============================================================================;;
; chat_mouse_y ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Mouse y, if the mouse is over the message column.                          ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = mouse y in the client area, or -1                               ;;
;;============================================================================;;
chat_mouse_y:
        push     ebx ecx
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION
        movsx    ecx, ax                                        ; y
        sar      eax, 16                                        ; x
        cmp      eax, [msg_box_left]
        jl       .outside
        cmp      eax, [msg_box_right]
        jge      .outside
        mov      eax, ecx
        pop      ecx ebx
        ret

.outside:
        or       eax, -1
        pop      ecx ebx
        ret


;;============================================================================;;
; message_at_mouse ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the drawn message under the mouse, from msg_hits.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = its body_ptr, or 0                                              ;;
;;============================================================================;;
message_at_mouse:
        push     ecx esi
        call     chat_mouse_y
        mov      esi, msg_hits
        mov      ecx, [msg_hit_count]

.find:
        test     ecx, ecx
        jz       .none
        cmp      eax, [esi + MsgHit.top]
        jl       .next
        cmp      eax, [esi + MsgHit.bottom]
        jl       .found

.next:
        add      esi, sizeof.MsgHit
        dec      ecx
        jmp      .find

.found:
        mov      eax, [esi + MsgHit.body_ptr]
        pop      esi ecx
        ret

.none:
        xor      eax, eax
        pop      esi ecx
        ret


;;============================================================================;;
; link_at_mouse ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the drawn link piece under the mouse, from link_hits.                ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = its LinkHit, or 0                                               ;;
;;============================================================================;;
link_at_mouse:
        push     ebx ecx edx esi
        mcall    SF_MOUSE_GET, SSF_WINDOW_POSITION
        movsx    edx, ax                                        ; y
        sar      eax, 16                                        ; x
        mov      esi, link_hits
        mov      ecx, [link_hit_count]

.find:
        test     ecx, ecx
        jz       .none
        cmp      eax, [esi + LinkHit.left]
        jl       .next
        cmp      eax, [esi + LinkHit.right]
        jge      .next
        mov      ebx, [esi + LinkHit.top]
        cmp      edx, ebx
        jl       .next
        add      ebx, BODY_LINE_H
        cmp      edx, ebx
        jl       .found

.next:
        add      esi, sizeof.LinkHit
        dec      ecx
        jmp      .find

.found:
        mov      eax, esi
        pop      esi edx ecx ebx
        ret

.none:
        xor      eax, eax
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; update_link_cursor ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Shows the hand cursor while the mouse is over a link, a download button    ;;
;? or the "Load older messages" strip, the arrow otherwise. The arrow while   ;;
;? a dialog covers the chat or the window is inactive.                        ;;
;;============================================================================;;
update_link_cursor:
        pushad
        xor      eax, eax
        cmp      dword [window_was_active], 0
        je       @f
        cmp      dword [dialog_kind], DLG_NONE
        jne      @f
        call     link_at_mouse
        test     eax, eax
        jnz      .hand
        call     load_older_at_mouse
        test     eax, eax
        jnz      .hand
        call     file_button_at_mouse
        test     eax, eax
        jz       @f

.hand:
        mov      eax, [cursor_hand]

  @@:
        call     set_cursor
        popad
        ret


;;============================================================================;;
; set_cursor ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sets our window's cursor. Calls the kernel only when it changes: setting   ;;
;? redraws the pointer.                                                       ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = cursor handle, or 0 for the arrow                               ;;
;< OUT: none                                                                  ;;
;? Preserves all registers.                                                   ;;
;;============================================================================;;
set_cursor:
        pushad
        cmp      eax, [cursor_shown]
        je       .done
        mov      [cursor_shown], eax
        mov      ecx, eax
        mcall    SF_MOUSE_GET, SSF_SET_CURSOR

.done:
        popad
        ret


;;============================================================================;;
; update_hover ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Moves the hover highlight when the mouse is over another message or goes   ;;
;? on or off a download button, by repainting just the messages it changes.   ;;
;? Not while the message menu is open.                                        ;;
;;============================================================================;;
update_hover:
        pushad
        cmp      dword [menu_pid], 0
        jne      .done
        cmp      dword [dialog_kind], DLG_NONE                  ; it covers the chat
        jne      .done
        cmp      dword [sync_dirty], 0                          ; a full redraw is coming anyway
        jne      .done
        call     message_at_mouse
        cmp      eax, [hover_body_ptr]
        jne      .repaint
        call     file_button_at_mouse
        test     eax, eax
        jz       @f
        mov      eax, [eax + FileHit.body_ptr]

  @@:
        cmp      eax, [file_btn_hover]
        je       .done

.repaint:
        call     acquire_state_lock

; repaint in place only if the messages are where the last full draw put them
        call     drawn_state
        cmp      eax, [drawn_room]
        jne      .stale
        cmp      ecx, [drawn_count]
        jne      .stale
        cmp      edx, [drawn_offset]
        jne      .stale

        mov      dword [msg_draw_partial], 1
        call     draw_message_list
        mov      dword [msg_draw_partial], 0
        call     release_state_lock
        jmp      .done

.stale:
        mov      dword [sync_dirty], 1                          ; the main loop redraws the chat
        call     release_state_lock

.done:
        popad
        ret


;;============================================================================;;
; drawn_state ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? What draw_message_list would show. The caller holds state_lock.            ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: eax = active room                                                     ;;
;<      ecx = its message count                                               ;;
;<      edx = chat_scroll_offset                                              ;;
;;============================================================================;;
drawn_state:
        mov      eax, [active_room_ptr]
        xor      ecx, ecx
        test     eax, eax
        jz       @f
        mov      ecx, [eax + Room.msg_count]

  @@:
        mov      edx, [chat_scroll_offset]
        ret


;;============================================================================;;
; draw_text_bold ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a string twice, the second time offset by BOLD_X_OFFSET px to the    ;;
;? right, creating a bold effect.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text ptr                                                        ;;
;>      esi = text length in bytes                                            ;;
;>      ecx = packed <x, y>                                                   ;;
;>      ebp = text color                                                      ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
draw_text_bold:
        call    utf8_length
        mov     esi, eax                                ; the font takes characters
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
; draw_text_bold_spaced ;/////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws bold text: each character twice, BOLD_X_OFFSET apart, like           ;;
;? draw_text_bold, but the next one BOLD_CHAR_W further, so the letters       ;;
;? don't touch. The text is (characters * BOLD_CHAR_W) wide.                  ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = <x, y>                                                          ;;
;>      ecx = colour, with the font bits                                      ;;
;>      edx = UTF-8 text                                                      ;;
;>      esi = its length in bytes                                             ;;
;;============================================================================;;
draw_text_bold_spaced:
        pushad
        mov      edi, esi                                       ; bytes left

.next_char:
        test     edi, edi
        jz       .done
        mov      esi, edi
        mov      eax, 1
        call     utf8_prefix
        mov      ebp, eax                                       ; its bytes
        mov      esi, 1                                         ; the font takes characters
        mcall    SF_DRAW_TEXT
        add      ebx, BOLD_X_OFFSET shl 16
        mcall    SF_DRAW_TEXT
        add      ebx, (BOLD_CHAR_W - BOLD_X_OFFSET) shl 16
        add      edx, ebp
        sub      edi, ebp
        jmp      .next_char

.done:
        popad
        ret


;;============================================================================;;
; message_sender_color ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The colour a message's sender is drawn in: the accent for our own, else    ;;
;? one picked from the MXID.                                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = colour, with FONT_ATTR                                          ;;
;;============================================================================;;
message_sender_color:
        push     ecx edx esi ebp
        mov      eax, [ebx + Message.sender_ptr]
        mov      [ds_sender_ptr], eax
        mov      eax, [ebx + Message.sender_len]
        dec      eax                                            ; drop NUL
        mov      [ds_sender_len], eax
        mov      ebp, [color_txt_secondary]
        jle      .done
        call     hash_sender_color
        call     message_is_ours
        test     eax, eax
        jz       .done
        mov      ebp, COLOR_TXT_ACCENT

.done:
        mov      eax, ebp
        pop      ebp esi edx ecx
        ret


;;============================================================================;;
; message_is_ours ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the user sent a message.                                     ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = 1 if so, 0 if not                                               ;;
;;============================================================================;;
message_is_ours:
        push     ecx esi edi
        xor      eax, eax
        mov      ecx, [ebx + Message.sender_len]
        dec      ecx                                            ; drop NUL
        jle      .done
        cmp      ecx, [user_id_len]
        jne      .done
        mov      esi, [ebx + Message.sender_ptr]
        mov      edi, user_id_buf
        cld
        repe     cmpsb
        jne      .done
        inc      eax

.done:
        pop      edi esi ecx
        ret


;;============================================================================;;
; message_sender_name ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? The name shown for a message's sender, our own too: the display name in    ;;
;? the room, with the MXID after it if that name is ambiguous, else the MXID. ;;
;? Valid until the next call. The caller must hold state_lock.                ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      eax = Room* the message is in                                         ;;
;< OUT: edx = name pointer                                                    ;;
;<      esi = name length in bytes, 0 if the message has no sender            ;;
;;============================================================================;;
message_sender_name:
        push     eax ecx edi
        mov      edi, eax
        mov      edx, [ebx + Message.sender_ptr]
        mov      ecx, [ebx + Message.sender_len]
        dec      ecx                                            ; drop NUL
        jg       @f
        xor      esi, esi
        jmp      .done

  @@:
        mov      esi, edx
        call     find_member
        mov      esi, ecx                                       ; the MXID
        test     eax, eax
        jz       .done
        cmp      dword [eax + Member.name_len], 0
        je       .done
        mov      ecx, eax                                       ; Member*
        mov      edx, edi
        call     name_is_ambiguous
        lea      edx, [ecx + Member.name]
        mov      esi, [ecx + Member.name_len]
        test     eax, eax
        jz       .done

; "name (MXID)"
        mov      eax, ecx
        mov      ecx, esi
        mov      esi, edx
        mov      edi, sender_name_buf
        cld
        rep      movsb
        mov      word [edi], ' ('
        add      edi, 2
        mov      ecx, [eax + Member.mxid_len]
        lea      esi, [eax + Member.mxid]
        rep      movsb
        mov      byte [edi], ')'
        mov      edx, sender_name_buf
        lea      esi, [edi + 1]
        sub      esi, edx

.done:
        pop      edi ecx eax
        ret


;;============================================================================;;
; draw_sender ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a message's sender name.                                             ;;
;? Clobbers ebp.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;>      edi = Y pixel                                                         ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_sender:
        push    ebx esi edx ecx edi eax

        cmp     dword [ebx + Message.sender_len], 1         ; just the NUL
        jle     .done
        call    message_sender_color
        mov     ebp, eax
        mov     eax, [active_room_ptr]
        call    message_sender_name

; leave room for the timestamp on the same line
        mov     eax, [chat_wrap_chars]
        sub     eax, SENDER_SUFFIX_CHARS + TIMESTAMP_GAP_CHARS
        jns     @f
        xor     eax, eax

  @@:
        mov     ecx, [chat_text_x]
        shl     ecx, 16
        add     ecx, edi
        mov     ebx, ebp
        mov     dword [dte_bold], 1
        call    draw_text_ellipsized
        mov     dword [dte_bold], 0
        mov     [ds_drawn_len], eax                     ; in characters

.done:
        pop     eax edi ecx edx esi ebx
        ret


;;============================================================================;;
; draw_reply_context ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws "> name: start of the original" for a reply, one line, shortened to  ;;
;? fit. The original is looked up now, so it shows once pagination loads it.  ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* (the reply)                                            ;;
;>      edi = Y pixel                                                         ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_reply_context:
        pushad

; clipped at the bottom like body lines
        mov      eax, edi
        add      eax, BODY_LINE_H
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        cmp      eax, edx
        ja       .done
        mov      ebp, edi

        lea      eax, [ebx + Message.reply_to]
        mov      ebx, [active_room_ptr]
        call     find_message_by_event_id
        mov      edi, reply_line
        mov      word [edi], '> '
        add      edi, 2
        test     ebx, ebx
        jz       .not_loaded

; the original's sender (at most 255 bytes, an MXID)
        mov      eax, [active_room_ptr]
        call     message_sender_name
        mov      ecx, esi
        mov      esi, edx
        cld
        rep      movsb
        mov      word [edi], ': '
        add      edi, 2

; a file: its icon and name after that
        cmp      dword [ebx + Message.media_ptr], 0
        je       .text
        push     ebx
        mov      esi, edi
        sub      esi, reply_line
        mov      edx, reply_line
        mov      ecx, [chat_text_x]
        shl      ecx, 16
        add      ecx, ebp
        mov      eax, [chat_wrap_chars]
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized
        pop      ebx
        mov      edx, eax
        imul     edx, FONT_CHAR_W
        shl      edx, 16
        add      ecx, edx
        neg      eax
        add      eax, [chat_wrap_chars]

; on the message's background: the highlight if it has it
        mov      edx, [color_bg]
        mov      esi, [ebx + Message.body_ptr]
        cmp      esi, [hover_body_ptr]
        jne      @f
        mov      edx, [color_bg_hover]

  @@:
        call     draw_file_ref
        jmp      .done

; its first line, one character more than fits so a longer one gets "..."
.text:
        call     message_text
        test     esi, esi
        jz       .draw
        call     text_first_line
        mov      eax, [chat_wrap_chars]
        inc      eax
        cmp      eax, REPLY_TEXT_CHARS_MAX
        jbe      @f
        mov      eax, REPLY_TEXT_CHARS_MAX

  @@:
        call     utf8_prefix
        mov      ecx, eax
        mov      esi, edx
        rep      movsb
        jmp      .draw

.not_loaded:
        mov      esi, str_reply_not_loaded
        mov      ecx, str_reply_not_loaded.size
        cld
        rep      movsb

.draw:
        mov      esi, edi
        sub      esi, reply_line
        mov      edx, reply_line
        mov      ecx, [chat_text_x]
        shl      ecx, 16
        add      ecx, ebp
        mov      eax, [chat_wrap_chars]
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized

.done:
        popad
        ret


;;============================================================================;;
; draw_login_field ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a login edit box as a sunken field, as in SETUP: a frame in          ;;
;? work_graph a pixel outside the box, the box (its border is the field's     ;;
;? dark left and top edge), then the light right and bottom edge.             ;;
;;----------------------------------------------------------------------------;;
;> IN : edi = edit_box                                                        ;;
;;============================================================================;;
draw_login_field:
        pushad
        mov      ebx, ed_left
        sub      ebx, LOGIN_BOX_X
        mov      eax, ebx
        add      eax, LOGIN_FIELD_W - 1
        shl      ebx, 16
        add      ebx, eax                                       ; <x0, x1>
        mov      ecx, ed_top
        dec      ecx
        mov      eax, ecx
        add      eax, LOGIN_FIELD_H - 1
        shl      ecx, 16
        add      ecx, eax                                       ; <y0, y1>
        mov      edx, [color_line]
        call     draw_frame

        push     edi
        call     [edit_box_draw]
        call     draw_login_field_edges
        popad
        ret


;;============================================================================;;
; draw_login_field_edges ;////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws the light right and bottom edge of a login field over the border     ;;
;? box_lib drew there: after each time box_lib draws the box.                 ;;
;;----------------------------------------------------------------------------;;
;> IN : edi = edit_box                                                        ;;
;;============================================================================;;
draw_login_field_edges:
        pushad
        mov      edx, [color_field_light]

; right: the column of the box's right border, under its top row
        mov      ebx, ed_left
        add      ebx, ed_width
        mov      eax, ebx
        shl      ebx, 16
        add      ebx, eax
        mov      ecx, ed_top
        inc      ecx
        mov      eax, ecx
        add      eax, LOGIN_FIELD_H - 4
        shl      ecx, 16
        add      ecx, eax
        mcall    SF_DRAW_LINE

; bottom: the row of the box's bottom border, right of its left column
        mov      ecx, ed_top
        add      ecx, LOGIN_FIELD_H - 3
        mov      eax, ecx
        shl      ecx, 16
        add      ecx, eax
        mov      ebx, ed_left
        inc      ebx
        mov      eax, ed_left
        add      eax, ed_width
        shl      ebx, 16
        add      ebx, eax
        mcall    SF_DRAW_LINE
        popad
        ret


;;============================================================================;;
; login_fields_redrawn ;//////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? After box_lib may have redrawn a login box (a key, the mouse): its light   ;;
;? edges and the username placeholder again.                                  ;;
;;============================================================================;;
login_fields_redrawn:
        pushad
        mov      edi, user_input_box
        call     draw_login_field_edges
        mov      edi, pass_input_box
        call     draw_login_field_edges
        call     draw_user_placeholder
        popad
        ret


;;============================================================================;;
; draw_frame ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a 1-px rectangle.                                                    ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = <x0, x1>, ecx = <y0, y1>, edx = colour                          ;;
;;============================================================================;;
draw_frame:
        pushad
        mov      esi, ebx
        mov      edi, ecx

; top and bottom
        shr      ecx, 16
        mov      eax, ecx
        shl      ecx, 16
        add      ecx, eax                                       ; <y0, y0>
        mcall    SF_DRAW_LINE
        movzx    ecx, di
        mov      eax, ecx
        shl      ecx, 16
        add      ecx, eax                                       ; <y1, y1>
        mcall    SF_DRAW_LINE

; left and right
        mov      ecx, edi
        shr      ebx, 16
        mov      eax, ebx
        shl      ebx, 16
        add      ebx, eax                                       ; <x0, x0>
        mcall    SF_DRAW_LINE
        movzx    ebx, si
        mov      eax, ebx
        shl      ebx, 16
        add      ebx, eax                                       ; <x1, x1>
        mcall    SF_DRAW_LINE
        popad
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_login_window ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_login_window:
        call     theme_init

        call     define_window
        test     eax, eax
        jnz      .end_draw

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

        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg]

; the column: the fields centred, edi = Y of its top
        mov      eax, [xsize]
        sub      eax, LOGIN_FIELD_W
        sar      eax, 1
        add      eax, LOGIN_BOX_X                               ; the box, inside the frame
        mov      [user_input_box.left], eax
        mov      [pass_input_box.left], eax

        mov      edi, [ysize]
        sub      edi, LOGIN_FORM_H
        sar      edi, 1
        sub      edi, LOGIN_GLYPH_TOP                           ; the letters centred

; the heading, bold
        mov      ebx, [xsize]
        sub      ebx, str_login_heading.length * BOLD_CHAR_W
        sar      ebx, 1
        shl      ebx, 16
        add      ebx, edi
        mov      ecx, [color_txt]
        mov      edx, str_login_heading
        mov      esi, str_login_heading.size
        call     draw_text_bold_spaced
        add      edi, LOGIN_HEADING_TO_LABEL

; "Username" over its field; the letters start a pixel into their cell, so
; the cell a pixel left of the frame
        mov      ebx, [user_input_box.left]
        sub      ebx, LOGIN_BOX_X + 1
        shl      ebx, 16
        add      ebx, edi
        mcall    SF_DRAW_TEXT, , [color_txt_secondary], str_username_label, str_username_label.size
        add      edi, LOGIN_LABEL_TO_FIELD
        lea      eax, [edi + 1]                                 ; the box, inside the frame
        mov      [user_input_box.top], eax
        add      edi, LOGIN_FIELD_TO_LABEL

; "Password" the same way
        mov      ebx, [pass_input_box.left]
        sub      ebx, LOGIN_BOX_X + 1
        shl      ebx, 16
        add      ebx, edi
        mcall    SF_DRAW_TEXT, , [color_txt_secondary], str_password_label, str_password_label.size
        add      edi, LOGIN_LABEL_TO_FIELD
        lea      eax, [edi + 1]
        mov      [pass_input_box.top], eax
        add      edi, LOGIN_FIELD_TO_BUTTON

        push     edi
        mov      edi, user_input_box
        call     draw_login_field
        mov      edi, pass_input_box
        call     draw_login_field
        call     draw_user_placeholder
        pop      edi

; the button, centred; the kernel adds a pixel of border
        mov      ebx, [xsize]
        sub      ebx, LOGIN_BUTTON_W
        sar      ebx, 1
        shl      ebx, 16
        add      ebx, LOGIN_BUTTON_W - 1
        mov      ecx, edi
        shl      ecx, 16
        add      ecx, LOGIN_BUTTON_H - 1
        mcall    SF_DEFINE_BUTTON, , , BTN_LOGIN_ID, [color_btn]

; its label in the middle
        shr      ebx, 16
        add      ebx, (LOGIN_BUTTON_W - str_login.length * FONT_CHAR_W) / 2
        shl      ebx, 16
        add      ebx, edi
        add      ebx, (LOGIN_BUTTON_H - LOGIN_TEXT_H) / 2
        mcall    SF_DRAW_TEXT, , [color_btn_text], str_login, str_login.size
        add      edi, LOGIN_BUTTON_TO_STATUS

; draw the status/error message, "Logging in..." while the worker logs in
        mov      edx, str_logging_in
        mov      esi, str_logging_in.size
        cmp      dword [login_in_progress], 0
        jne      @f
        mov      edx, [login_status_ptr]
        test     edx, edx
        jz       .no_status
        mov      esi, [login_status_len]

; may be the server's error text, so measure it in characters
  @@:
        call     utf8_length
        push     edx
        mov      esi, eax
        mov      eax, [xsize]
        sub      eax, 2 * WIN_MARGIN
        xor      edx, edx
        mov      ecx, FONT_CHAR_W
        div      ecx                                            ; characters that fit
        cmp      esi, eax
        jbe      @f
        mov      esi, eax                                       ; the rest is cut off

  @@:
        pop      edx
        mov      eax, esi
        imul     eax, FONT_CHAR_W
        mov      ecx, [xsize]
        sub      ecx, eax
        sar      ecx, 1
        shl      ecx, 16
        add      ecx, edi

; pick color and draw the message
        cmp      dword [login_in_progress], 0
        jne      @f
        cmp      dword [login_error_flag], 0
        jne      .err_msg

  @@:

        mcall    SF_DRAW_TEXT, ecx, [color_txt_secondary], edx, esi
        jmp      .no_status

.err_msg:
        mcall    SF_DRAW_TEXT, ecx, COLOR_TXT_ERROR, edx, esi

.no_status:
        call     draw_outer_frame

.end_draw:
        mcall    SF_REDRAW, SSF_END_DRAW
        ret


;;============================================================================;;
; draw_post_denied ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws post denied message in place of the input box and Send button,       ;;
;? centred across them.                                                       ;;
;;----------------------------------------------------------------------------;;
;> IN : none                                                                  ;;
;< OUT: none                                                                  ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;============================================================================;;
draw_post_denied:
        mov      eax, [send_btn_x]
        add      eax, CHAT_SEND_BTN_W
        add      eax, [send_input_box.left]
        sub      eax, str_post_denied.size * FONT_CHAR_W
        sar      eax, 1                                 ; centred X
        shl      eax, 16
        add      eax, [send_input_box.top]
        add      eax, EDIT_BOX_TEXT_PAD_Y
        mov      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, [color_txt_secondary], str_post_denied, str_post_denied.size
        ret


;;============================================================================;;
;;----------------------------------------------------------------------------;;
; draw_main_window ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;;============================================================================;;
draw_main_window:
        call     acquire_state_lock
        call     theme_init

        call     define_window
        test     eax, eax
        jnz      .end_draw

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

        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg]

        call     layout_compute

        mov      eax, [active_room]
        call     find_room_by_index
        mov      [active_room_ptr], ebx

; by default, start at the bottom
        test     ebx, ebx
        jz       @f
        cmp      dword [ebx + Room.scroll_offset], ROOM_SCROLL_BOTTOM
        jne      @f
        mov      dword [chat_scroll_offset], CHAT_SCROLL_BOTTOM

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
        call     clamp_chat_scroll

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
        call     update_chat_scrollbar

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

        mcall    SF_DRAW_RECT, ebx, ecx, [color_bg_sidebar]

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
        mov      ebp, [color_txt]
        call     draw_text_bold

; "+" button
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_W
        sub      ecx, SIDEBAR_JOIN_BTN_W
        shl      ecx, 16
        add      ecx, SIDEBAR_JOIN_BTN_W                        ; ecx = <x, w>

        mov      edx, WIN_MARGIN + SIDEBAR_JOIN_BTN_TOP
        shl      edx, 16
        add      edx, SIDEBAR_JOIN_BTN_H                        ; edx = <y, h>

        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_JOIN_ID, [color_btn]

; "+" glyph centered on the button
        mov      ecx, WIN_MARGIN + SIDEBAR_CONTENT_MARGIN + SIDEBAR_BUTTON_W
        sub      ecx, SIDEBAR_JOIN_BTN_W
        add      ecx, (SIDEBAR_JOIN_BTN_W - FONT_CHAR_W) / 2
        shl      ecx, 16
        mov      eax, WIN_MARGIN + SIDEBAR_JOIN_BTN_TOP
        add      eax, (SIDEBAR_JOIN_BTN_H - SIDEBAR_JOIN_LBL_GLYPH_H) / 2
        add      ecx, eax
        mcall    SF_DRAW_TEXT, ecx, [color_btn_text], str_plus, 1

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

        call     draw_message_list

; the input row, or why the user can't post
        call     active_room_can_send
        test     eax, eax
        jnz      .input_row
        call     draw_post_denied
        jmp      .input_done

.input_row:
; draw send button
        mov      ecx, [send_btn_x]
        shl      ecx, 16
        add      ecx, CHAT_SEND_BTN_W
        mov      edx, [send_btn_y]
        shl      edx, 16
        add      edx, CHAT_SEND_BTN_H
        mcall    SF_DEFINE_BUTTON, ecx, edx, BTN_SEND_ID, [color_btn]

        mov      edx, str_send
        mov      esi, str_send.size
        cmp      dword [compose_mode], COMPOSE_NONE
        je       @f
        call     draw_compose_bar
        cmp      dword [compose_mode], COMPOSE_EDIT
        jne      @f
        mov      edx, str_save
        mov      esi, str_save.size

  @@:
        mov      ecx, [send_btn_lbl_x]
        shl      ecx, 16
        add      ecx, [send_btn_lbl_y]
        mcall    SF_DRAW_TEXT, ecx, [color_btn_text], edx, esi

        call     draw_file_send_button

; draw edit box
        push     dword send_input_box
        call     [edit_box_draw]

        call     draw_send_placeholder

.input_done:
; separators, on top of content
        call     draw_separators

; dialog on top of everything
        call     dialog_draw

.end_draw:
        mcall    SF_REDRAW, SSF_END_DRAW
        call     release_state_lock
        ret
