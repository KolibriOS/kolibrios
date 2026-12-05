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
; draw_file_card ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws a file message's card: icon, name, and size or state.                ;;
;? Drawn only whole, so typed text can never look like one.                   ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message* (with media)                                           ;;
;>      edi = top Y                                                           ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_file_card:
        pushad

; drawn whole or not at all
        lea      eax, [edi + FILE_CARD_H]
        mov      edx, [chat_visible_h]
        add      edx, CHAT_CONTENT_TOP
        cmp      eax, edx
        ja       .done
        mov      [card_top], edi
        mov      eax, [chat_text_x]
        mov      [card_left], eax
        mov      eax, [ebx + Message.media_ptr]
        mov      [card_media], eax

; the longer line, in characters
        call     media_name
        mov      edx, eax
        call     strlen_asciiz
        mov      esi, eax
        call     utf8_length
        mov      ecx, eax
        mov      eax, [card_media]
        call     file_card_line
        cmp      ecx, esi
        jae      @f
        mov      ecx, esi

  @@:
; at most what fits in FILE_CARD_MAX_W and the chat
        mov      eax, [xsize]
        sub      eax, SCROLLBAR_WIDTH + CHAT_RIGHT_MARGIN
        sub      eax, [card_left]
        cmp      eax, FILE_CARD_MAX_W
        jle      @f
        mov      eax, FILE_CARD_MAX_W

  @@:
        sub      eax, FILE_CARD_TEXT_X + FILE_CARD_PAD_X
        jle      .done
        xor      edx, edx
        mov      esi, FONT_CHAR_W
        div      esi
        cmp      ecx, eax
        jbe      @f
        mov      ecx, eax

  @@:
        mov      [card_text_chars], ecx

; border, then the fill inside it
        imul     ebx, ecx, FONT_CHAR_W
        add      ebx, FILE_CARD_TEXT_X + FILE_CARD_PAD_X
        mov      eax, [card_left]
        shl      eax, 16
        add      ebx, eax                                       ; <x, w>
        mov      ecx, [card_top]
        shl      ecx, 16
        add      ecx, FILE_CARD_H                               ; <y, h>
        mov      edx, [color_line]
        mcall    SF_DRAW_RECT
        add      ebx, (1 shl 16) - 2
        add      ecx, (1 shl 16) - 2
        mov      edx, [color_bg_card]
        mcall    SF_DRAW_RECT

; the icon, in the accent colour on the card
        mov      [card_palette], edx
        mov      dword [card_palette + 4], COLOR_RAW_ACCENT
        mov      eax, [card_media]
        mov      eax, [eax + MediaInfo.kind]
        mov      ebx, [media_icons + eax * 4]
        mov      ecx, (FILE_ICON_SIZE shl 16) + FILE_ICON_SIZE
        mov      edx, [card_left]
        add      edx, FILE_CARD_PAD_X
        shl      edx, 16
        add      edx, [card_top]
        add      edx, (FILE_CARD_H - FILE_ICON_SIZE) / 2
        mov      esi, 1                                         ; bits per pixel
        mov      edi, card_palette
        xor      ebp, ebp                                       ; rows follow each other
        mcall    SF_PUT_IMAGE_EXT

; the name
        mov      eax, [card_media]
        call     media_name
        mov      edx, eax
        call     strlen_asciiz
        mov      esi, eax
        mov      ecx, [card_left]
        add      ecx, FILE_CARD_TEXT_X
        shl      ecx, 16
        add      ecx, [card_top]
        add      ecx, FILE_CARD_PAD_Y
        mov      eax, [card_text_chars]
        mov      ebx, [color_txt]
        call     draw_text_ellipsized

; then the size or state
        mov      eax, [card_media]
        call     file_card_line
        mov      ecx, [card_left]
        add      ecx, FILE_CARD_TEXT_X
        shl      ecx, 16
        add      ecx, [card_top]
        add      ecx, FILE_CARD_PAD_Y + BODY_LINE_H
        mov      eax, [card_text_chars]
        mov      ebx, [color_txt_secondary]
        call     draw_text_ellipsized

.done:
        popad
        ret


;;============================================================================;;
; file_card_line ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? A file card's second line: the size, else the kind, or                     ;;
;? "Unavailable" when the file can't be saved.                                ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = MediaInfo*                                                      ;;
;< OUT: edx = text                                                            ;;
;<      esi = length                                                          ;;
;;============================================================================;;
file_card_line:
        push     eax edi
        mov      edx, str_media_unavailable
        mov      esi, str_media_unavailable.size
        cmp      byte [eax + sizeof.MediaInfo], 0       ; the link
        je       .done
        mov      esi, [eax + MediaInfo.size]
        cmp      esi, -1
        jne      .size

; no size: the kind
        mov      eax, [eax + MediaInfo.kind]
        mov      edx, [media_labels + eax * 4]
        mov      eax, edx
        call     strlen_asciiz
        mov      esi, eax
        jmp      .done

.size:
        mov      eax, esi
        mov      edi, card_line
        call     format_size
        mov      esi, edi
        mov      edx, card_line
        sub      esi, edx

.done:
        pop      edi eax
        ret
