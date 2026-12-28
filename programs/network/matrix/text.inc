;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


struct style_run
        offset          dd ?
        length          dd ?
        style           dd ?
        color           dd ?                    ; a mention's text colour
ends


;;============================================================================;;
; wrap_next_line ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the byte length of the next wrapped line of text.                    ;;
;?                                                                            ;;
;? Prefers to break at a space so words stay intact. Falls back to a          ;;
;? mid-word break only when a single unbroken token is wider than the line.   ;;
;? Counts UTF-8 characters and never splits one. A line feed ends the line.   ;;
;? Clobbers eax.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text ptr                                                        ;;
;>      ecx = remaining byte count (trailing NUL excluded)                    ;;
;>      edx = max characters per line                                         ;;
;< OUT: [wrap_line_len]   = bytes belonging to this line (0 if skipping only) ;;
;<      [wrap_line_next]  = bytes to skip to reach start of next line         ;;
;<      [wrap_line_used]  = 1 if this is a line (even an empty one), 0 if     ;;
;<                          only a leading space was skipped                  ;;
;;============================================================================;;
wrap_next_line:
        push    ebx

        test    ecx, ecx
        jz      .empty

; blank line?
        cmp     byte [esi], ' '
        jne     .no_lead
        mov     dword [wrap_line_len], 0
        mov     dword [wrap_line_next], 1
        mov     dword [wrap_line_used], 0
        pop     ebx
        ret

.no_lead:
        mov     dword [wrap_line_used], 1
; bytes taken by the first edx characters
        push    edx esi
        mov     eax, edx
        mov     edx, esi
        mov     esi, ecx
        call    utf8_prefix
        pop     esi edx

; a line feed within the line, or right after it, ends the line there
        xor     ebx, ebx

.find_lf:
        cmp     ebx, ecx
        jae     .no_lf
        cmp     ebx, eax
        ja      .no_lf
        cmp     byte [esi + ebx], 10
        je      .found_lf
        inc     ebx
        jmp     .find_lf

.found_lf:
        lea     eax, [ebx + 1]                          ; skip the line feed
        mov     [wrap_line_next], eax
        test    ebx, ebx
        jz      @f
        cmp     byte [esi + ebx - 1], 13
        jne     @f
        dec     ebx                                     ; and the CR of a CRLF

  @@:
        mov     [wrap_line_len], ebx
        pop     ebx
        ret

.no_lf:
; whole remainder fits on one line?
        cmp     eax, ecx
        jae     .whole_rest

; scan backward from the last byte that fits, looking for a space
        mov     ebx, eax
        dec     ebx

.find_space:
        cmp     byte [esi + ebx], ' '
        je      .found_space
        test    ebx, ebx
        jz      .hard_break
        dec     ebx
        jmp     .find_space

.found_space:
        mov     [wrap_line_len], ebx

; advance past the break space and any adjacent spaces
        lea     eax, [ebx + 1]

.eat_spaces:
        cmp     eax, ecx
        jae     .store_next
        cmp     byte [esi + eax], ' '
        jne     .store_next
        inc     eax
        jmp     .eat_spaces

.store_next:
        mov     [wrap_line_next], eax
        pop     ebx
        ret

.hard_break:
        mov     [wrap_line_len], eax
        mov     [wrap_line_next], eax
        pop     ebx
        ret

.whole_rest:
        mov     [wrap_line_len], ecx
        mov     [wrap_line_next], ecx
        pop     ebx
        ret

.empty:
        mov     dword [wrap_line_len], 0
        mov     dword [wrap_line_next], 0
        mov     dword [wrap_line_used], 0
        pop     ebx
        ret



;;============================================================================;;
; measure_message ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Computes the rendered pixel height of a message with wrapping.             ;;
;? Clobbers ecx, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = pixel height (including trailing MESSAGE_GAP)                   ;;
;;============================================================================;;
measure_message:
        push    ebx esi edi

        mov     edi, SENDER_LINE_H
        add     edi, MESSAGE_GAP
        add     edi, SENDER_BODY_GAP

; a reply has its context line above the body
        cmp     byte [ebx + Message.reply_to], 0
        je      @f
        add     edi, BODY_LINE_H

  @@:

        mov     dword [mm_last_line_len], 0

; a file's card, then its caption
        cmp     dword [ebx + Message.media_ptr], 0
        je      .text
        add     edi, FILE_CARD_SLOT_H
        cmp     dword [ebx + Message.body_len], 1
        jbe     .card_only
        jmp     .text

; no caption: a marker goes on its own line
.card_only:
        call    message_marker
        test    edx, edx
        jz      .done
        add     edi, BODY_LINE_H
        jmp     .done

.text:
        mov     esi, [ebx + Message.body_ptr]
        mov     ecx, [ebx + Message.body_len]
        test    ecx, ecx
        jz      .check_edited
        dec     ecx                                     ; drop trailing NUL
        test    ecx, ecx
        jz      .check_edited
        mov     edx, [chat_wrap_chars]
        test    edx, edx
        jz      .check_edited

.line_loop:
        call    wrap_next_line

        cmp     dword [wrap_line_used], 0
        je      .no_line
        push    edx esi
        mov     edx, esi
        mov     esi, [wrap_line_len]
        call    utf8_length
        pop     esi edx
        mov     [mm_last_line_len], eax                 ; in characters
        add     edi, BODY_LINE_H

.no_line:
        mov     eax, [wrap_line_next]
        test    eax, eax
        jz      .check_edited
        add     esi, eax
        sub     ecx, eax
        jz      .check_edited
        jmp     .line_loop

.check_edited:
        call    message_marker
        test    edx, edx
        jz      .done

; does the marker fit on the last line?
        mov     eax, [mm_last_line_len]
        imul    eax, FONT_CHAR_W
        add     eax, CHAT_TEXT_X

        mov     ecx, esi
        imul    ecx, FONT_SMALL_CHAR_W

        mov     edx, [chat_text_right]

        add     eax, ecx
        cmp     eax, edx
        jbe     .done

; marker overflows to its own line
        add     edi, BODY_LINE_H

.done:
        mov     eax, edi
        pop     edi esi ebx
        ret


;;============================================================================;;
; message_marker ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Picks the marker after a message's body, if any.                           ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: edx = " (edit not saved)", " (edited)" or 0                           ;;
;<      esi = its length                                                      ;;
;<      ecx = its colour                                                      ;;
;;============================================================================;;
message_marker:
        mov     edx, str_message_not_saved
        mov     esi, str_message_not_saved.size
        mov     ecx, FONT_ATTR_SMALL or COLOR_RAW_ERROR
        test    dword [ebx + Message.flags], MESSAGE_FLAG_EDIT_FAILED
        jnz     .done
        mov     edx, str_message_edited
        mov     esi, str_message_edited.size
        mov     ecx, [color_txt_edited]
        test    dword [ebx + Message.flags], MESSAGE_FLAG_EDITED
        jnz     .done
        xor     edx, edx

.done:
        ret


;;============================================================================;;
; draw_styled_run ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws one run of text with its style.                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = x pixel                                                         ;;
;>      edi = y pixel                                                         ;;
;>      esi = text ptr                                                        ;;
;>      ecx = length                                                          ;;
;>      edx = style                                                           ;;
;< OUT: eax = width in characters                                             ;;
;<      edi unchanged                                                         ;;
;? Clobbers eax, ebx, ecx, edx, esi                                           ;;
;;============================================================================;;
struct draw_run_locals
        x               dd ?
        y               dd ?
        textptr         dd ?
        length          dd ?
        style           dd ?
        chars           dd ?
        color           dd ?
ends

draw_styled_run:
        test    ecx, ecx
        jnz      @f
        xor     eax, eax                                ; nothing drawn
        ret

  @@:
        sub     esp, sizeof.draw_run_locals
        virtual at esp
          drl draw_run_locals
        end virtual

        mov     [drl.x], eax
        mov     [drl.y], edi
        mov     [drl.textptr], esi
        mov     [drl.length], ecx
        mov     [drl.style], edx

; the font takes a length in characters
        mov     edx, esi
        mov     esi, ecx
        call    utf8_length
        mov     [drl.chars], eax

; pick color (URL > code > plain)
        mov     ecx, [color_txt]
        test    [drl.style], STYLE_CODE
        jz      @f
        mov     ecx, [color_txt_secondary]

@@:
        test    [drl.style], STYLE_URL
        jz      @f
        mov     ecx, COLOR_TXT_ACCENT

@@:
; a mention: the user's name colour on a plate tinted with it, a pixel
; wider on each side
        test    [drl.style], STYLE_MENTION
        jz      .dimmed
        mov     eax, [color_bg]
        mov     ebx, [dwt_run_color]
        and     ebx, 0x00FFFFFF
        mov     ecx, THEME_MIX_MENTION
        call    mix_color
        mov     edx, eax
        mov     ecx, [dwt_run_color]
        mov     [drl.color], ecx
        mov     ebx, [drl.x]
        sub     ebx, MENTION_PAD_X
        shl     ebx, 16
        mov     eax, [drl.chars]
        imul    eax, FONT_CHAR_W
        add     eax, MENTION_PAD_X * 2
        add     ebx, eax
        mov     ecx, [drl.y]
        shl     ecx, 16
        add     ecx, MENTION_BG_H
        mcall   SF_DRAW_RECT, ebx, ecx, edx
        mov     ecx, [drl.color]

.dimmed:
; a message still being sent is drawn dimmed
        cmp     dword [draw_dimmed], 0
        je      @f
        mov     ecx, [color_txt_secondary]

@@:
        mov     [drl.color], ecx
; position
        mov     ebx, [drl.x]
        shl     ebx, 16
        add     ebx, [drl.y]

; text
        mov     edx, [drl.textptr]
        mov     esi, [drl.chars]

        mcall   SF_DRAW_TEXT, ebx, ecx, edx, esi

; bold
        test    [drl.style], STYLE_BOLD
        jz      .not_bold

        mov     ebx, [drl.x]
        add     ebx, BOLD_X_OFFSET
        shl     ebx, 16
        add     ebx, [drl.y]
        mov     ecx, [drl.color]                        ; the same as the text
        mov     edx, [drl.textptr]
        mov     esi, [drl.chars]
        mcall   SF_DRAW_TEXT, ebx, ecx, edx, esi

.not_bold:
; draw strikethrough line
        test    [drl.style], STYLE_STRIKE
        jz      .no_strike

        mov     ebx, [drl.chars]
        imul    ebx, FONT_CHAR_W
        add     ebx, [drl.x]
        dec     ebx
        shl     ebx, 16
        add     ebx, [drl.x]

        mov     ecx, [drl.y]
        add     ecx, STRIKE_Y_OFFSET
        shl     ecx, 16
        add     ecx, [drl.y]
        add     ecx, STRIKE_Y_OFFSET

        mov     edx, [color_txt]
        and     edx, 0x00FFFFFF                         ; drop the font bits
        mcall   SF_DRAW_LINE, ebx, ecx, edx

.no_strike:
; draw underline for URLs
        test    [drl.style], STYLE_URL
        jz      .done

        mov     ebx, [drl.chars]
        imul    ebx, FONT_CHAR_W
        add     ebx, [drl.x]
        dec     ebx
        shl     ebx, 16
        add     ebx, [drl.x]

        mov     ecx, [drl.y]
        add     ecx, UNDERLINE_Y_OFFSET                         ; just below the glyphs
        shl     ecx, 16
        add     ecx, [drl.y]
        add     ecx, UNDERLINE_Y_OFFSET

        mov     edx, COLOR_RAW_ACCENT
        mcall   SF_DRAW_LINE, ebx, ecx, edx

.done:
        mov     eax, [drl.chars]
        add     esp, sizeof.draw_run_locals
        ret


;;============================================================================;;
; draw_wrapped_text ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws word-wrapped text.                                                   ;;
;? Clobbers eax, ecx, edx.                                                    ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text ptr                                                        ;;
;>      ecx = byte count (trailing NUL excluded)                              ;;
;>      eax = X pixel                                                         ;;
;>      edi = Y pixel (top of first line)                                     ;;
;>      edx = clip Y pixel, lines that would end below it are not drawn       ;;
;< OUT: edi = Y pixel below last drawn line                                   ;;
;;============================================================================;;
draw_wrapped_text:
        push    ebx esi edi ebp

        test    ecx, ecx
        jz      .done

        mov     [dwt_clip_bottom], edx
        mov     [dwt_ptr], esi
        mov     [dwt_len], ecx
        mov     [dwt_x], eax
        mov     [dwt_body_base], esi
        mov     dword [dwt_line_start_off], 0

        mov     edx, [chat_wrap_chars]
        test    edx, edx
        jz      .done

.line_loop:
; stop if the line doesn't fit
        mov     eax, edi
        add     eax, BODY_LINE_H
        cmp     eax, [dwt_clip_bottom]
        ja      .done

; wrap current line
        mov     esi, [dwt_ptr]
        mov     ecx, [dwt_len]
        mov     edx, [chat_wrap_chars]
        call    wrap_next_line

        cmp     dword [wrap_line_used], 0
        je      .next_line                              ; skipped space, no line used

; an empty line (from a line feed) just takes the height
        mov     eax, [wrap_line_len]
        test    eax, eax
        jnz     @f
        mov     dword [dwt_last_line_len], 0
        jmp     .line_drawn

  @@:

; no runs? draw the whole line as plain
        cmp     dword [style_run_count], 0
        jne     .iterate_runs

        mov     esi, [dwt_ptr]
        mov     ecx, [wrap_line_len]
        mov     eax, [dwt_x]
        mov     edx, STYLE_PLAIN
        call    draw_styled_run
        mov     [dwt_last_line_len], eax                ; in characters
        jmp     .line_drawn

.iterate_runs:
; calculate the end offset of the current line
        mov     eax, [dwt_line_start_off]
        add     eax, [wrap_line_len]
        mov     [dwt_line_end_off], eax
        mov     dword [dwt_x_chars], 0

        xor     ebp, ebp                                ; run index

.run_loop:
        cmp     ebp, [style_run_count]
        jae     .runs_done

; load run fields
        mov     eax, ebp
        imul    eax, sizeof.style_run
        add     eax, style_runs
        mov     ecx, [eax + style_run.offset]
        mov     edx, [eax + style_run.length]
        add     edx, ecx                                ; run_end
        mov     ebx, [eax + style_run.color]
        mov     [dwt_run_color], ebx
        mov     eax, [eax + style_run.style]
        mov     [dwt_run_start], ecx
        mov     [dwt_run_end], edx
        mov     [dwt_run_style], eax

; inter_start = max(run_start, line_start)
        mov     ecx, [dwt_line_start_off]
        mov     edx, [dwt_run_start]
        cmp     edx, ecx
        jae     @f
        mov     edx, ecx

  @@:
; inter_end = min(run_end, line_end)
        mov     ecx, [dwt_line_end_off]
        mov     eax, [dwt_run_end]
        cmp     eax, ecx
        jbe     @f
        mov     eax, ecx

  @@:
; skip if empty
        cmp     edx, eax
        jae     .next_run

; length = inter_end - inter_start
        mov     ecx, eax
        sub     ecx, edx

; text ptr = dwt_body_base + inter_start
        mov     esi, [dwt_body_base]
        add     esi, edx

; x pixel = dwt_x + x_chars * FONT_CHAR_W
        mov     eax, [dwt_x_chars]
        imul    eax, FONT_CHAR_W
        add     eax, [dwt_x]

        mov     edx, [dwt_run_style]
        call    draw_styled_run

; links are remembered for clicking
        test    [dwt_run_style], STYLE_URL
        jz      @f
        cmp     dword [dwt_record_links], 0
        je      @f
        call    dwt_record_link

  @@:
; update x_chars
        add     [dwt_x_chars], eax

.next_run:
        inc     ebp
        jmp     .run_loop

.runs_done:
; record last line's visible length (for edited-marker placement)
        mov     eax, [dwt_x_chars]
        mov     [dwt_last_line_len], eax

.line_drawn:
        add     edi, BODY_LINE_H

.next_line:
        mov     eax, [wrap_line_next]
        test    eax, eax
        jz      .done
        add     [dwt_ptr], eax
        sub     [dwt_len], eax
        add     [dwt_line_start_off], eax
        jz      .done
        jmp     .line_loop

.done:
        pop     ebp edi esi ebx
        ret

;;============================================================================;;
; draw_dte ;//////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws text with the current bold setting: [dte_bold] draws it as           ;;
;? draw_text_bold_spaced, BOLD_CHAR_W per character.                          ;;
;? Clobbers eax, ebx, ecx, edx, esi.                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : ecx = packed <x,y>                                                    ;;
;>      ebp = color                                                           ;;
;>      edx = text                                                            ;;
;>      esi = length in bytes                                                 ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
draw_dte:
        cmp      dword [dte_bold], 0
        je       .plain
        mov      ebx, ecx
        mov      ecx, ebp
        call     draw_text_bold_spaced
        ret
.plain:
        call     utf8_length
        mov      esi, eax                               ; the font takes characters
        mcall    SF_DRAW_TEXT, ecx, ebp, edx, esi
        ret


;;============================================================================;;
; dwt_record_link ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Remembers a link piece draw_wrapped_text just drew, in link_hits.          ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = piece width in characters                                       ;;
;>      edi = line y                                                          ;;
;>      dwt_* = the message, the run and the x of the piece                   ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
dwt_record_link:
        push    eax ecx edx
        mov     ecx, [link_hit_count]
        cmp     ecx, LINK_HIT_MAX
        jae     .done
        imul    ecx, sizeof.LinkHit
        add     ecx, link_hits

        mov     edx, [dwt_body_base]
        mov     [ecx + LinkHit.body_ptr], edx
        mov     edx, [dwt_run_start]
        mov     [ecx + LinkHit.offset], edx
        mov     edx, [dwt_run_end]
        sub     edx, [dwt_run_start]
        mov     [ecx + LinkHit.length], edx

        mov     edx, [dwt_x_chars]
        imul    edx, FONT_CHAR_W
        add     edx, [dwt_x]
        mov     [ecx + LinkHit.left], edx
        imul    eax, FONT_CHAR_W
        add     eax, edx
        mov     [ecx + LinkHit.right], eax
        mov     [ecx + LinkHit.top], edi
        inc     dword [link_hit_count]

.done:
        pop     edx ecx eax
        ret
