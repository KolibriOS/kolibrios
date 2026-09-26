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
ends


;;============================================================================;;
; wrap_next_line ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the byte length of the next wrapped line of text.                    ;;
;?                                                                            ;;
;? Prefers to break at a space so words stay intact. Falls back to a          ;;
;? mid-word break only when a single unbroken token is wider than the line.   ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text ptr                                                        ;;
;>      ecx = remaining byte count (trailing NUL excluded)                    ;;
;>      edx = max chars per line                                              ;;
;< OUT: [wrap_line_len]   = bytes belonging to this line (0 if skipping only) ;;
;<      [wrap_line_next]  = bytes to skip to reach start of next line         ;;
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
        pop     ebx
        ret

.no_lead:

; whole remainder fits on one line?
        cmp     ecx, edx
        jbe     .whole_rest

; scan backward from edx-1 looking for a space
        mov     ebx, edx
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
        mov     [wrap_line_len], edx
        mov     [wrap_line_next], edx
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
        pop     ebx
        ret



;;============================================================================;;
; measure_message ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Computes the rendered pixel height of a message with wrapping.             ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = Message*                                                        ;;
;< OUT: eax = pixel height (including trailing MESSAGE_GAP)                   ;;
;;============================================================================;;
measure_message:
        push    ebx esi edi

        mov     edi, SENDER_LINE_H
        add     edi, MESSAGE_GAP

        mov     esi, [ebx + Message.body_ptr]
        mov     ecx, [ebx + Message.body_len]
        test    ecx, ecx
        jz      .done
        dec     ecx                                     ; drop trailing NUL
        test    ecx, ecx
        jz      .done
        mov     edx, [chat_wrap_chars]
        test    edx, edx
        jz      .done

.line_loop:
        call    wrap_next_line

        cmp     dword [wrap_line_len], 0
        je      .no_line
        add     edi, BODY_LINE_H

.no_line:
        mov     eax, [wrap_line_next]
        test    eax, eax
        jz      .done                                   ; safety: no progress
        add     esi, eax
        sub     ecx, eax
        jz      .done
        jmp     .line_loop

.done:
        mov     eax, edi
        pop     edi esi ebx
        ret


;;============================================================================;;
; md_emit_run ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;; Records the span of text between the previous style boundary and the       ;;
;? current scan position, tagging it with the style currently in effect.      ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx              = current scan position                              ;;
;>      md_run_start     = start offset of the run                            ;;
;>      md_current_style = style bitmask                                      ;;
;< OUT: none                                                                  ;;
;? Preserves ebx.                                                             ;;
;;============================================================================;;
md_emit_run:
        push    eax ecx edi

        mov     eax, [md_run_start]
        mov     ecx, ebx
        sub     ecx, eax
        test    ecx, ecx
        jz      @f

        mov     edi, [style_run_count]
        cmp     edi, MAX_STYLE_RUNS
        jae     @f

        imul    edi, sizeof.style_run
        add     edi, style_runs

        mov     [edi + style_run.offset], eax
        mov     [edi + style_run.length], ecx
        mov     eax, [md_current_style]
        mov     [edi + style_run.style], eax

        inc     dword [style_run_count]

@@:
        pop     edi ecx eax
        ret


;;============================================================================;;
; parse_markdown ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Scans a message body and populates the global style_runs array.            ;;
;? Supports:  **bold**, `code`, ~~strike~~, and \escapes.                     ;;
;;============================================================================;;
;> IN : esi = body ptr                                                        ;; 
;>      ecx = body length (excluding NUL)                                     ;;
;< OUT: style_run_count and style_runs filled                                 ;;
;? Clobbers eax, ebx, ecx, edx, edi, ebp                                      ;;
;;============================================================================;;
parse_markdown:
        push    ebp

        mov     dword [style_run_count], 0
        mov     dword [md_current_style], STYLE_PLAIN
        mov     dword [md_run_start], 0

        xor     ebx, ebx

.loop:
        cmp     ebx, ecx
        jae     .finalize

; URL mode
        test    dword [md_current_style], STYLE_URL
        jz      .not_url_mode

        movzx   eax, byte [esi + ebx]
        cmp     al, ' '
        je      .url_end
        cmp     al, 9                           ; tab
        je      .url_end
        cmp     al, 10                          ; LF
        je      .url_end
        cmp     al, 13                          ; CR
        je      .url_end
        inc     ebx
        jmp     .loop

.url_end:
        call    md_emit_run
        and     dword [md_current_style], not STYLE_URL
        mov     [md_run_start], ebx
        jmp     .loop

.not_url_mode:
        movzx   eax, byte [esi + ebx]

; backslash escape
        cmp     al, '\'
        jne     .check_bold

        call    md_emit_run
        inc     ebx
        mov     [md_run_start], ebx
        cmp     ebx, ecx
        jae     .finalize
        inc     ebx
        jmp     .loop

; ** bold
.check_bold:
        cmp     al, '*'
        jne     .check_backtick

        lea     edi, [ebx + 1]
        cmp     edi, ecx
        jae     .advance_one
        cmp     byte [esi + edi], '*'
        jne     .advance_one

        call    md_emit_run
        xor     dword [md_current_style], STYLE_BOLD
        add     ebx, 2
        mov     [md_run_start], ebx
        jmp     .loop

; ` code
.check_backtick:
        cmp     al, '`'
        jne     .check_strike

        call    md_emit_run
        xor     dword [md_current_style], STYLE_CODE
        inc     ebx
        mov     [md_run_start], ebx
        jmp     .loop

; ~~ strikethrough
.check_strike:
        cmp     al, '~'
        jne     .check_url

        lea     edi, [ebx + 1]
        cmp     edi, ecx
        jae     .advance_one
        cmp     byte [esi + edi], '~'
        jne     .advance_one

        call    md_emit_run
        xor     dword [md_current_style], STYLE_STRIKE
        add     ebx, 2
        mov     [md_run_start], ebx
        jmp     .loop

; http:// or https:// (only outside code spans)
.check_url:
        cmp     al, 'h'
        jne     .advance_one

        test    dword [md_current_style], STYLE_CODE
        jnz     .advance_one

        call    md_match_url_prefix
        test    eax, eax
        jz      .advance_one

        call    md_emit_run
        or      dword [md_current_style], STYLE_URL
        mov     [md_run_start], ebx
        add     ebx, eax                        ; skip the prefix
        jmp     .loop

.advance_one:
        inc     ebx
        jmp     .loop

.finalize:
        call    md_emit_run
        pop     ebp
        ret


;;============================================================================;;
; md_match_url_prefix ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Detects whether the bytes at the current scan position begin a URL.        ;;
;? Recognises the two schemes the display treats as links: "http://" and      ;;
;? "https://".                                                                ;;
;-----------------------------------------------------------------------------;;
;> IN : esi = body base ptr                                                   ;;
;>      ebx = current offset                                                  ;;
;>      ecx = body length                                                     ;;
;< OUT: eax = 7 for http://, 8 for https://, 0 for no match                   ;;
;? Clobbers edx                                                               ;;
;;============================================================================;;
md_match_url_prefix:
        mov     edx, ecx
        sub     edx, ebx

        cmp     edx, 7                                  ; 7 bytes for "http://"
        jb      .no

; prefix: "http"
        cmp     dword [esi + ebx], 'http'
        jne     .no

        cmp     byte [esi + ebx + 4], ':'
        jne     .check_secure

        cmp     byte [esi + ebx + 5], '/'
        jne     .no
        cmp     byte [esi + ebx + 6], '/'
        jne     .no
        mov     eax, 7
        ret

.check_secure:
        cmp     byte [esi + ebx + 4], 's'               ; https?
        jne     .no

; need one more byte for "https://"
        cmp     edx, 8
        jb      .no

        cmp     byte [esi + ebx + 5], ':'
        jne     .no
        cmp     byte [esi + ebx + 6], '/'
        jne     .no
        cmp     byte [esi + ebx + 7], '/'
        jne     .no
        mov     eax, 8
        ret

.no:
        xor     eax, eax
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
;< OUT: edi unchanged                                                         ;;
;? Clobbers eax, ebx, ecx, edx, esi                                           ;;
;;============================================================================;;
struct draw_run_locals
        x               dd ?
        y               dd ?
        textptr         dd ?
        length          dd ?
        style           dd ?
ends

draw_styled_run:
        test    ecx, ecx
        jnz      @f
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

; pick color (URL > code > plain)
        mov     ecx, COLOR_TXT_PRIMARY
        test    [drl.style], STYLE_CODE
        jz      @f
        mov     ecx, COLOR_TXT_SECONDARY

@@:
        test    [drl.style], STYLE_URL
        jz      @f
        mov     ecx, COLOR_TXT_ACCENT

@@:
; position
        mov     ebx, [drl.x]
        shl     ebx, 16
        add     ebx, [drl.y]

; text
        mov     edx, [drl.textptr]
        mov     esi, [drl.length]

        mcall   SF_DRAW_TEXT, ebx, ecx, edx, esi

; bold
        test    [drl.style], STYLE_BOLD
        jz      .not_bold

        mov     ebx, [drl.x]
        add     ebx, 1
        shl     ebx, 16
        add     ebx, [drl.y]
        mov     ecx, COLOR_TXT_PRIMARY
        mov     edx, [drl.textptr]
        mov     esi, [drl.length]
        mcall   SF_DRAW_TEXT, ebx, ecx, edx, esi

.not_bold:
; draw strikethrough line
        test    [drl.style], STYLE_STRIKE
        jz      .no_strike

        mov     ebx, [drl.length]
        imul    ebx, FONT_CHAR_W
        add     ebx, [drl.x]
        dec     ebx
        shl     ebx, 16
        add     ebx, [drl.x]

        mov     ecx, [drl.y]
        add     ecx, 3
        shl     ecx, 16
        add     ecx, [drl.y]
        add     ecx, 3

        mov     edx, COLOR_TXT_PRIMARY
        mcall   SF_DRAW_LINE, ebx, ecx, edx

.no_strike:
; draw underline for URLs
        test    [drl.style], STYLE_URL
        jz      .done

        mov     ebx, [drl.length]
        imul    ebx, FONT_CHAR_W
        add     ebx, [drl.x]
        dec     ebx
        shl     ebx, 16
        add     ebx, [drl.x]

        mov     ecx, [drl.y]
        add     ecx, 10                         ; just below the glyphs
        shl     ecx, 16
        add     ecx, [drl.y]
        add     ecx, 10

        mov     edx, COLOR_TXT_ACCENT
        mcall   SF_DRAW_LINE, ebx, ecx, edx

.done:
        add     esp, sizeof.draw_run_locals
        ret


;;============================================================================;;
; draw_wrapped_text ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws word-wrapped text.                                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text ptr                                                        ;;
;>      ecx = byte count (trailing NUL excluded)                              ;;
;>      eax = X pixel                                                         ;;
;>      edi = Y pixel (top of first line)                                     ;;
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
        cmp     edi, [dwt_clip_bottom]
        jae     .done

; wrap current line
        mov     esi, [dwt_ptr]
        mov     ecx, [dwt_len]
        mov     edx, [chat_wrap_chars]
        call    wrap_next_line

        mov     eax, [wrap_line_len]
        test    eax, eax
        jz      .skip_draw

; no runs? draw the whole line as plain
        cmp     dword [style_run_count], 0
        jne     .iterate_runs

        mov     esi, [dwt_ptr]
        mov     ecx, [wrap_line_len]
        mov     eax, [dwt_x]
        mov     edx, STYLE_PLAIN
        call    draw_styled_run

        mov     eax, [wrap_line_len]
        mov     [dwt_last_line_len], eax
        jmp     .skip_draw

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
        mov     [dwt_run_length], ecx

; text ptr = dwt_body_base + inter_start
        mov     esi, [dwt_body_base]
        add     esi, edx

; x pixel = dwt_x + x_chars * FONT_CHAR_W
        mov     eax, [dwt_x_chars]
        imul    eax, FONT_CHAR_W
        add     eax, [dwt_x]

        mov     edx, [dwt_run_style]
        call    draw_styled_run

; update x_chars
        mov     eax, [dwt_run_length]
        add     [dwt_x_chars], eax

.next_run:
        inc     ebp
        jmp     .run_loop

.runs_done:
; record last line's visible length (for edited-marker placement)
        mov     eax, [dwt_x_chars]
        mov     [dwt_last_line_len], eax

.skip_draw:
        add     edi, BODY_LINE_H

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

