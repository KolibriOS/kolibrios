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
; append_json_escaped ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Escapes a raw byte string for use in a JSON string literal.                ;;
;? Note: This is not a full RFC 8259 escaper, but it's enough for basic use.  ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source pointer                                                  ;;
;>      ecx = source length                                                   ;;
;>      edi = destination pointer                                             ;;
;< OUT: edi = advanced past the last byte written                             ;;
;;============================================================================;;
append_json_escaped:
        test     ecx, ecx
        jz       .done

.loop:
        lodsb
        cmp      al, '"'
        je       .escape
        cmp      al, '\'
        je       .escape
        cmp      al, 0x1F
        ja       .plain
        cmp      al, 0x0A
        je       .control_n
        cmp      al, 0x0D
        je       .control_r
        cmp      al, 0x09
        je       .control_t
        jmp      .next                     ; drop other control bytes

.plain:
        stosb
        jmp      .next

.control_n:
        mov      al, 'n'
        jmp      .escape
.control_r:
        mov      al, 'r'
        jmp      .escape
.control_t:
        mov      al, 't'

.escape:
        push     eax
        mov      al, '\'
        stosb
        pop      eax
        stosb

.next:
        dec      ecx
        jnz      .loop

.done:
        ret


;;============================================================================;;
; copy_asciiz ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies a NUL-terminated string to a destination buffer.                    ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source ASCIIZ pointer                                           ;;
;>      edi = destination pointer                                             ;;
;< OUT: edi = advanced past the copied bytes                                  ;;
;;============================================================================;;
copy_asciiz:
        push     eax
.loop:
        lodsb
        stosb
        test     al, al
        jnz      .loop
        dec      edi
        pop      eax
        ret


;;============================================================================;;
; strlen_asciiz ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Measures a NUL-terminated string.                                          ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = ASCIIZ pointer                                                  ;;
;< OUT: eax = length, not including the terminator                           ;;
;;============================================================================;;
strlen_asciiz:
        push     esi
        mov      esi, eax
        xor      eax, eax
.loop:
        cmp      byte [esi], 0
        je       .done
        inc      esi
        inc      eax
        jmp      .loop
.done:
        pop      esi
        ret
