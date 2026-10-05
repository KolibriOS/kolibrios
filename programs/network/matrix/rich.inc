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
        mov     edx, [md_run_start]
        call    md_trim_url_end
        mov     ebx, eax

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
; md_emit_html_str ;//////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies a NUL-terminated ASCIIZ string to the HTML output buffer verbatim.  ;;
;? Used for tag markers, which are known-safe.                                ;;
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
; md_emit_plain_byte ;////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Writes one byte to the plain output buffer verbatim.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : al = byte to write                                                    ;;
;>      ebp = plain output pointer                                            ;;
;< OUT: ebp advanced                                                          ;;
;;============================================================================;;
md_emit_plain_byte:
        mov     [ebp], al
        inc     ebp
        ret


;;============================================================================;;
; md_trim_url_end ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Trims trailing sentence punctuation from a URL span, honouring bracket     ;;
;? balance.                                                                   ;;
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
;? Appends a clickable URL to both output buffers. Trailing punctuation       ;;
;? that commonly follows a link (")", ".", ",", "]", "!", "?") is left        ;;
;? outside the link.                                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : ebx = current scan position (URL end boundary)                        ;;
;< OUT: ebx = position after trimming                                         ;;
;<      edi = advanced past the emitted anchor                                ;;
;<      ebp = advanced past the plain URL bytes                               ;;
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

; URL bytes to the plain buffer (trimmed)
        mov     ecx, [md_url_start]
        mov     edx, [md_url_end]
        mov     esi, [md_body_base]

.plain_loop:
        cmp     ecx, edx
        jae     .plain_done
        movzx   eax, byte [esi + ecx]
        call    md_emit_plain_byte
        inc     ecx
        jmp     .plain_loop

.plain_done:
; resume scan at trimmed URL end, so trailing bytes (like ")" or ".") get emitted
        mov     ebx, [md_url_end]

        pop     esi edx ecx eax
        ret


;;============================================================================;;
; markdown_render_out ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Renders a markdown message body into two parallel buffers: one plain,      ;;
;? and one HTML.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = body ptr                                                        ;;
;>      ecx = body length (trailing NUL excluded)                             ;;
;< OUT: md_plain_len, md_html_len set; buffers NUL-terminated                 ;;
;;============================================================================;;
markdown_render_out:
        push    ebx ebp edi esi

        mov     [md_body_base], esi
        mov     edi, md_html_buf
        mov     ebp, md_plain_buf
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

        inc     ebx
        cmp     ebx, ecx
        jae     .flush_url
        movzx   eax, byte [esi + ebx]
        call    md_emit_html_byte
        call    md_emit_plain_byte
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
        call    md_emit_plain_byte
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
        mov     byte [ebp], 0
        sub     edi, md_html_buf
        mov     [md_html_len], edi
        sub     ebp, md_plain_buf
        mov     [md_plain_len], ebp

        pop     esi edi ebp ebx
        ret
