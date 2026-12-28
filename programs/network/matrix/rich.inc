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
; md_emit_run ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Records the span of text between the previous style boundary and the       ;;
;? current scan position, tagging it with the style currently in effect.      ;;
;? The last slot takes the rest of the text, as plain: only runs are drawn.   ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx              = current scan position                              ;;
;>      md_run_start     = start offset of the run                            ;;
;>      md_current_style = style bitmask                                      ;;
;< OUT: none                                                                  ;;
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
        jae     .extend_last

        imul    edi, sizeof.style_run
        add     edi, style_runs

        mov     [edi + style_run.offset], eax
        mov     [edi + style_run.length], ecx
        mov     eax, [md_current_style]
        mov     [edi + style_run.style], eax
        mov     eax, [md_run_color]
        mov     [edi + style_run.color], eax

        inc     dword [style_run_count]
        cmp     dword [style_run_count], MAX_STYLE_RUNS
        jne     @f
        mov     [edi + style_run.style], STYLE_PLAIN

@@:
        pop     edi ecx eax
        ret

.extend_last:
        mov     edi, style_runs + sizeof.style_run * (MAX_STYLE_RUNS - 1)
        mov     ecx, ebx
        sub     ecx, [edi + style_run.offset]
        mov     [edi + style_run.length], ecx
        jmp     @b


;;============================================================================;;
; md_is_escape ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Tells whether the backslash at the scan position escapes the next          ;;
;? character: only ASCII punctuation, and not in code. Else it is text, as in ;;
;? C:\Users.                                                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = body base ptr                                                   ;;
;>      ebx = offset of the backslash                                         ;;
;>      ecx = body length                                                     ;;
;>      edx = current style bitmask                                           ;;
;< OUT: eax = 1 if it does, 0 if not                                          ;;
;;============================================================================;;
md_is_escape:
        test    edx, STYLE_CODE
        jnz     .no
        lea     eax, [ebx + 1]
        cmp     eax, ecx
        jae     .no

        mov     al, [esi + eax]
        cmp     al, '!'
        jb      .no
        cmp     al, '/'
        jbe     .yes
        cmp     al, ':'
        jb      .no
        cmp     al, '@'
        jbe     .yes
        cmp     al, '['
        jb      .no
        cmp     al, '`'
        jbe     .yes
        cmp     al, '{'
        jb      .no
        cmp     al, '~'
        ja      .no

.yes:
        mov     eax, 1
        ret

.no:
        xor     eax, eax
        ret


;;============================================================================;;
; parse_markdown ;////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Scans a message body and populates the global style_runs array.            ;;
;? Supports:  **bold**, `code`, ~~strike~~, and \escapes. Each mention is one ;;
;? run, its characters left as they are.                                      ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = body ptr                                                        ;;
;>      ecx = body length (excluding NUL)                                     ;;
;>      md_mentions = its MentionList, or 0                                   ;;
;< OUT: style_run_count and style_runs filled                                 ;;
;? Clobbers eax, ebx, ecx, edx, edi, ebp                                      ;;
;;============================================================================;;
parse_markdown:
        push    ebp

        mov     dword [style_run_count], 0
        mov     dword [md_current_style], STYLE_PLAIN
        mov     dword [md_run_start], 0
        mov     dword [md_mention_left], 0
        mov     eax, [md_mentions]
        test    eax, eax
        jz      @f
        mov     edx, [eax]
        mov     [md_mention_left], edx
        add     eax, 4
        mov     [md_mention_next], eax

@@:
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
        mov     edx, [md_run_start]
        call    md_trim_url_end
        mov     ebx, eax

        call    md_emit_run
        and     dword [md_current_style], not STYLE_URL
        mov     [md_run_start], ebx
        jmp     .loop

.not_url_mode:
; a mention: one run
        cmp     dword [md_mention_left], 0
        je      .no_mention
        mov     edi, [md_mention_next]
        cmp     ebx, [edi + MentionSpan.offset]
        jb      .no_mention
        ja      .next_mention                   ; passed: it began in an escape

        call    md_emit_run
        mov     [md_run_start], ebx
        add     ebx, [edi + MentionSpan.length]
        cmp     ebx, ecx
        jbe     @f
        mov     ebx, ecx

@@:
; in the colour of the user's name: the accent for the user's own
        mov     eax, COLOR_TXT_ACCENT
        cmp     dword [edi + MentionSpan.own], 0
        jne     @f
        mov     eax, [edi + MentionSpan.color]
        mov     eax, [sender_colors + eax * 4]

@@:
        mov     [md_run_color], eax
        push    dword [md_current_style]
        or      [md_current_style], STYLE_MENTION
        call    md_emit_run
        pop     dword [md_current_style]
        mov     [md_run_start], ebx

.next_mention:
        add     dword [md_mention_next], sizeof.MentionSpan
        dec     dword [md_mention_left]
        jmp     .loop

.no_mention:
        movzx   eax, byte [esi + ebx]

; backslash escape
        cmp     al, '\'
        jne     .check_bold
        mov     edx, [md_current_style]
        call    md_is_escape
        test    eax, eax
        jz      .advance_one

        call    md_emit_run
        inc     ebx
        mov     [md_run_start], ebx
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
        test    dword [md_current_style], STYLE_URL
        jz      .finalize_emit

        mov     edx, [md_run_start]
        call    md_trim_url_end
        mov     ebx, eax

        call    md_emit_run
        and     dword [md_current_style], not STYLE_URL
        mov     [md_run_start], ebx
        jmp     .loop

.finalize_emit:
        call    md_emit_run
        pop     ebp
        ret


;;============================================================================;;
; md_match_url_prefix ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Detects whether the bytes at the current scan position begin a URL.        ;;
;? Recognises the two schemes the display treats as links: "http://" and      ;;
;? "https://".                                                                ;;
;;----------------------------------------------------------------------------;;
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
; md_emit_html_str ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies a NUL-terminated ASCIIZ string to the HTML output buffer verbatim.  ;;
;? Used for tag markers, which are known-safe.                                ;;
;? Clobbers eax.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source ASCIIZ                                                   ;;
;>      edi = HTML output pointer                                             ;;
;< OUT: edi advanced                                                          ;;
;;============================================================================;;
md_emit_html_str:
        push    esi

        cmp     edi, md_html_buf + MD_HTML_BUF_SIZE - 16
        jae     .done

.copy:
        lodsb
        test    al, al
        jz      .done
        stosb
        jmp     .copy

.done:
        pop     esi
        ret


;;============================================================================;;
; md_emit_html_byte ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Writes one byte to the HTML output, replacing the four characters that     ;;
;? would otherwise be interpreted as HTML markup with their entities.         ;;
;;----------------------------------------------------------------------------;;
;> IN : al = byte to write                                                    ;;
;>      edi = HTML output pointer                                             ;;
;< OUT: edi advanced                                                          ;;
;;============================================================================;;
md_emit_html_byte:
        cmp     edi, md_html_buf + MD_HTML_BUF_SIZE - 16
        jae     .full

        cmp     al, '&'
        je      .amp
        cmp     al, '<'
        je      .lt
        cmp     al, '>'
        je      .gt
        cmp     al, '"'
        je      .quot
        stosb
        ret

.full:
        ret

.amp:
        push    eax esi
        mov     esi, str_entity_amp
        call    md_emit_html_str
        pop     esi eax
        ret

.lt:
        push    eax esi
        mov     esi, str_entity_lt
        call    md_emit_html_str
        pop     esi eax
        ret

.gt:
        push    eax esi
        mov     esi, str_entity_gt
        call    md_emit_html_str
        pop     esi eax
        ret

.quot:
        push    eax esi
        mov     esi, str_entity_quot
        call    md_emit_html_str
        pop     esi eax
        ret


;;============================================================================;;
; md_trim_url_end ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Trims trailing sentence punctuation from a URL span, honouring bracket     ;;
;? balance.                                                                   ;;
;? Clobbers ebx.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = body base                                                       ;;
;>      edx = URL start offset                                                ;;
;>      ebx = untrimmed URL end offset                                        ;;
;< OUT: eax = trimmed end offset                                              ;;
;;============================================================================;;
md_trim_url_end:
        push    ecx edi ebp

        xor     edi, edi                        ; paren balance
        xor     ebp, ebp                        ; bracket balance
        mov     ecx, edx

.count_loop:
        cmp     ecx, ebx
        jae     .count_done

        movzx   eax, byte [esi + ecx]
        cmp     al, '('
        je      .c_open_paren
        cmp     al, ')'
        je      .c_close_paren
        cmp     al, '['
        je      .c_open_bracket
        cmp     al, ']'
        je      .c_close_bracket
        jmp     .c_next

.c_open_paren:
        inc     edi
        jmp     .c_next
.c_close_paren:
        dec     edi
        jmp     .c_next
.c_open_bracket:
        inc     ebp
        jmp     .c_next
.c_close_bracket:
        dec     ebp

.c_next:
        inc     ecx
        jmp     .count_loop

.count_done:
.trim_loop:
        cmp     ebx, edx
        jbe     .trim_done

        movzx   eax, byte [esi + ebx - 1]

irp char, '.', ',', '!', ';', '?' {
        cmp     al, char
        je      .trim
}

        cmp     al, ')'
        je      .try_paren
        cmp     al, ']'
        je      .try_bracket
        jmp     .trim_done

.try_paren:
        test    edi, edi
        jns     .trim_done
        inc     edi
        jmp     .trim

.try_bracket:
        test    ebp, ebp
        jns     .trim_done
        inc     ebp

.trim:
        dec     ebx
        jmp     .trim_loop

.trim_done:
        mov     eax, ebx
        pop     ebp edi ecx
        ret


;;============================================================================;;
; md_emit_url_anchor ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Appends a clickable URL to the HTML output. Trailing punctuation           ;;
;? that commonly follows a link (")", ".", ",", "]", "!", "?") is left        ;;
;? outside the link.                                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = current scan position (URL end boundary)                        ;;
;< OUT: ebx = position after trimming                                         ;;
;<      edi = advanced past the emitted anchor                                ;;
;;============================================================================;;
md_emit_url_anchor:
        push    eax ecx edx esi

; trim trailing punctuation
        mov     esi, [md_body_base]
        mov     edx, [md_url_start]
        call    md_trim_url_end
        mov     [md_url_end], eax

        mov     esi, str_tag_a_open             ; <a href="
        call    md_emit_html_str

; URL bytes as the attribute value
        mov     ecx, [md_url_start]
        mov     edx, [md_url_end]
        mov     esi, [md_body_base]

.href_loop:
        cmp     ecx, edx
        jae     .href_done
        movzx   eax, byte [esi + ecx]
        call    md_emit_html_byte
        inc     ecx
        jmp     .href_loop

.href_done:
        mov     esi, str_tag_a_close            ; ">
        call    md_emit_html_str

; URL bytes as the visible anchor text
        mov     ecx, [md_url_start]
        mov     edx, [md_url_end]
        mov     esi, [md_body_base]

.text_loop:
        cmp     ecx, edx
        jae     .text_done
        movzx   eax, byte [esi + ecx]
        call    md_emit_html_byte
        inc     ecx
        jmp     .text_loop

.text_done:
        mov     esi, str_tag_a_end              ; </a>
        call    md_emit_html_str

; resume scan at trimmed URL end, so trailing bytes (like ")" or ".") get emitted
        mov     ebx, [md_url_end]

        pop     esi edx ecx eax
        ret


;;============================================================================;;
; markdown_render_out ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Renders a markdown message body to HTML, for formatted_body.               ;;
;? Clobbers eax, edx.                                                         ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = body ptr                                                        ;;
;>      ecx = body length (trailing NUL excluded)                             ;;
;< OUT: md_html_buf NUL-terminated, md_html_len set                           ;;
;;============================================================================;;
markdown_render_out:
        push    ebx edi esi

        mov     [md_body_base], esi
        mov     edi, md_html_buf
        mov     dword [md_out_style], 0
        xor     ebx, ebx

.loop:
        cmp     ebx, ecx
        jae     .flush_url

; URL mode
        test    dword [md_out_style], STYLE_URL
        jz      .scan

        movzx   eax, byte [esi + ebx]
        cmp     al, ' '
        je      .url_close
        cmp     al, 9
        je      .url_close
        cmp     al, 10
        je      .url_close
        cmp     al, 13
        je      .url_close

        inc     ebx
        jmp     .loop

.url_close:
        call    md_emit_url_anchor
        and     dword [md_out_style], not STYLE_URL
        jmp     .loop

.scan:
        movzx   eax, byte [esi + ebx]

; \escape
        cmp     al, '\'
        jne     .check_bold
        mov     edx, [md_out_style]
        call    md_is_escape
        test    eax, eax
        jz      .literal

        inc     ebx
        movzx   eax, byte [esi + ebx]
        call    md_emit_html_byte
        inc     ebx
        jmp     .loop

.check_bold:
        cmp     al, '*'
        jne     .check_backtick

        lea     edx, [ebx + 1]
        cmp     edx, ecx
        jae     .literal
        cmp     byte [esi + edx], '*'
        jne     .literal

        test    dword [md_out_style], STYLE_BOLD
        jnz     .bold_off
        or      dword [md_out_style], STYLE_BOLD
        push    esi
        mov     esi, str_tag_b_open
        call    md_emit_html_str
        pop     esi
        add     ebx, 2
        jmp     .loop

.bold_off:
        and     dword [md_out_style], not STYLE_BOLD
        push    esi
        mov     esi, str_tag_b_close
        call    md_emit_html_str
        pop     esi
        add     ebx, 2
        jmp     .loop

.check_backtick:
        cmp     al, '`'
        jne     .check_strike

        test    dword [md_out_style], STYLE_CODE
        jnz     .code_off
        or      dword [md_out_style], STYLE_CODE
        push    esi
        mov     esi, str_tag_code_open
        call    md_emit_html_str
        pop     esi
        inc     ebx
        jmp     .loop

.code_off:
        and     dword [md_out_style], not STYLE_CODE
        push    esi
        mov     esi, str_tag_code_close
        call    md_emit_html_str
        pop     esi
        inc     ebx
        jmp     .loop

.check_strike:
        cmp     al, '~'
        jne     .check_url

        lea     edx, [ebx + 1]
        cmp     edx, ecx
        jae     .literal
        cmp     byte [esi + edx], '~'
        jne     .literal

        test    dword [md_out_style], STYLE_STRIKE
        jnz     .strike_off
        or      dword [md_out_style], STYLE_STRIKE
        push    esi
        mov     esi, str_tag_del_open
        call    md_emit_html_str
        pop     esi
        add     ebx, 2
        jmp     .loop

.strike_off:
        and     dword [md_out_style], not STYLE_STRIKE
        push    esi
        mov     esi, str_tag_del_close
        call    md_emit_html_str
        pop     esi
        add     ebx, 2
        jmp     .loop

.check_url:
        cmp     al, 'h'
        jne     .literal

        test    dword [md_out_style], STYLE_CODE
        jnz     .literal

        call    md_match_url_prefix
        test    eax, eax
        jz      .literal

; remember where the URL begins; the anchor is written at close time
        or      dword [md_out_style], STYLE_URL
        mov     [md_url_start], ebx
        jmp     .loop

.literal:
        movzx   eax, byte [esi + ebx]
        call    md_emit_html_byte
        inc     ebx
        jmp     .loop

.flush_url:
; if a URL was still open when the message ended, close the anchor now
        test    dword [md_out_style], STYLE_URL
        jz      .done

        call    md_emit_url_anchor
        and     dword [md_out_style], not STYLE_URL

; resume scanning to emit trailing bytes
        jmp     .loop

.done:
        mov     byte [edi], 0
        sub     edi, md_html_buf
        mov     [md_html_len], edi

        pop     esi edi ebx
        ret
