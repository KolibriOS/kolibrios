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
