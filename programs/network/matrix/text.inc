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
; draw_wrapped_text ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Draws word-wrapped text.                                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text ptr                                                        ;;
;>      ecx = byte count (trailing NUL excluded)                              ;;
;>      edx = text color                                                      ;;
;>      eax = X pixel                                                         ;;
;>      edi = Y pixel (top of first line)                                     ;;
;< OUT: edi = Y pixel below last drawn line                                   ;;
;;============================================================================;;
draw_wrapped_text:
        push    ebx

        test    ecx, ecx
        jz      .done

        mov     [dwt_ptr], esi
        mov     [dwt_len], ecx
        mov     [dwt_color], edx
        mov     [dwt_x], eax

        mov     edx, [chat_wrap_chars]
        test    edx, edx
        jz      .done

.line_loop:
        mov     esi, [dwt_ptr]
        mov     ecx, [dwt_len]
        mov     edx, [chat_wrap_chars]
        call    wrap_next_line

        mov     eax, [wrap_line_len]
        test    eax, eax
        jz      .skip_draw

        mov     esi, eax                                        ; esi = line length
        mov     edx, [dwt_ptr]                                  ; edx = text ptr
        mov     ecx, [dwt_x]
        shl     ecx, 16
        add     ecx, edi                                        ; ecx = <x, y>
        mcall   SF_DRAW_TEXT, ecx, [dwt_color], edx, esi

        mov     eax, [wrap_line_len]
        mov     [dwt_last_line_len], eax

.skip_draw:
        add     edi, BODY_LINE_H

        mov     eax, [wrap_line_next]
        test    eax, eax
        jz      .done
        add     [dwt_ptr], eax
        sub     [dwt_len], eax
        jz      .done
        jmp     .line_loop

.done:
        pop     ebx
        ret

