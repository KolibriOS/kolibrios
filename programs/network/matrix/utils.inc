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
; itoa_decimal ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts an unsigned 32-bit integer to its decimal ASCII representation.   ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = value to convert                                                ;;
;>      edi = destination buffer                                              ;;
;< OUT: edi = advanced past the digits, positioned at the NUL                 ;;
;;============================================================================;;
itoa_decimal:
        push     eax ebx edx ecx
        xor      ecx, ecx                     ; digits pushed so far
        mov      ebx, 10

        test     eax, eax
        jnz      .divide_loop

; special case for 0
        push     '0'
        inc      ecx
        jmp      .write_digits

.divide_loop:
        xor      edx, edx
        div      ebx
        add      dl, '0'
        push     edx
        inc      ecx
        test     eax, eax
        jnz      .divide_loop

.write_digits:
        pop      eax
        stosb
        dec      ecx
        jnz      .write_digits

        mov      byte [edi], 0

        pop      ecx edx ebx eax
        ret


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
;< OUT: eax = length, not including the terminator                            ;;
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


;;============================================================================;;
; json_cmp_asciiz ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Compares a json_string value's characters against an ASCIIZ string.        ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = json_value* (must be type json_string), eax = ASCIIZ pointer    ;;
;>      eax = ASCIIZ pointer                                                  ;;
;< OUT: eax = 1 if equal, 0 if not                                            ;;
;;============================================================================;;
json_cmp_asciiz:
        push     esi edi ecx
        mov      esi, [edx + json_value.u_ptr]
        mov      ecx, [edx + json_value.u_length]
        mov      edi, eax

.loop:
        test     ecx, ecx
        jz       .check_end
        mov      dl, byte [edi]
        test     dl, dl
        jz       .not_equal                    ; json string len > ASCIIZ string len
        cmp      dl, byte [esi]
        jne      .not_equal
        inc      esi
        inc      edi
        dec      ecx
        jmp      .loop

.check_end:
        cmp      byte [edi], 0
        jne      .not_equal

        pop      ecx edi esi
        mov      eax, 1
        ret

.not_equal:
        pop      ecx edi esi
        xor      eax, eax
        ret


;;============================================================================;;
; url_escape ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Percent-encodes a string for use as a URL path segment.                    ;;
;?                                                                            ;;
;? Unreserved bytes per RFC 3986 — A-Z, a-z, 0-9, '-', '_', '.', '~' — pass   ;;
;? through unchanged. Everything else becomes %XX with uppercase hex.         ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source ASCIIZ                                                   ;;
;>      edi = destination buffer                                              ;;
;< OUT: edi advanced past the trailing NUL                                    ;;
;;============================================================================;;
url_escape:
        push    eax ebx

.loop:
        lodsb
        test    al, al
        jz      .done

        cmp     al, 'A'
        jb      .check_lower
        cmp     al, 'Z'
        jbe     .plain

.check_lower:
        cmp     al, 'a'
        jb      .check_digit
        cmp     al, 'z'
        jbe     .plain

.check_digit:
        cmp     al, '0'
        jb      .check_unreserved
        cmp     al, '9'
        jbe     .plain

.check_unreserved:
        cmp     al, '-'
        je      .plain
        cmp     al, '_'
        je      .plain
        cmp     al, '.'
        je      .plain
        cmp     al, '~'
        je      .plain

        mov     bl, al
        mov     al, '%'
        stosb

        mov     al, bl
        shr     al, 4
        movzx   eax, al
        mov     al, [hex_chars + eax]
        stosb

        mov     al, bl
        and     al, 0x0F
        movzx   eax, al
        mov     al, [hex_chars + eax]
        stosb

        jmp     .loop

.plain:
        stosb
        jmp     .loop

.done:
        mov     byte [edi], 0
        inc     edi
        pop     ebx eax
        ret