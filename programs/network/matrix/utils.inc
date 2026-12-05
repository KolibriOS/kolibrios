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
; utf8_length ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Counts the characters in UTF-8 text (bytes that are not 10xxxxxx).         ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text pointer                                                    ;;
;>      esi = length in bytes                                                 ;;
;< OUT: eax = number of characters                                            ;;
;;============================================================================;;
utf8_length:
        push     ebx ecx
        xor      eax, eax
        xor      ecx, ecx

.loop:
        cmp      ecx, esi
        jae      .done
        mov      bl, [edx + ecx]
        and      bl, 0xC0
        cmp      bl, 0x80
        je       @f
        inc      eax

  @@:
        inc      ecx
        jmp      .loop

.done:
        pop      ecx ebx
        ret


;;============================================================================;;
; utf8_prefix ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds the byte length of the first N characters of UTF-8 text.             ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text pointer                                                    ;;
;>      esi = length in bytes                                                 ;;
;>      eax = number of characters                                            ;;
;< OUT: eax = byte length of those characters (at most esi)                   ;;
;;============================================================================;;
utf8_prefix:
        push     ebx ecx
        mov      ecx, eax                           ; characters left
        xor      eax, eax

.loop:
        cmp      eax, esi
        jae      .done
        mov      bl, [edx + eax]
        and      bl, 0xC0
        cmp      bl, 0x80
        je       .take                              ; part of the current character
        test     ecx, ecx
        jz       .done
        dec      ecx

.take:
        inc      eax
        jmp      .loop

.done:
        pop      ecx ebx
        ret


;;============================================================================;;
; append_json_cp866 ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts typed cp866 text to UTF-8 (in input_utf8) and appends it          ;;
;? JSON-escaped.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = cp866 text                                                      ;;
;>      ecx = length in bytes, at most SEND_INPUT_MAX                         ;;
;>      edi = destination pointer                                             ;;
;< OUT: edi = advanced past the last byte written                             ;;
;;============================================================================;;
append_json_cp866:
        push     ecx esi
        push     edi
        mov      edi, input_utf8
        call     cp866_to_utf8
        mov      ecx, edi
        sub      ecx, input_utf8
        pop      edi
        mov      esi, input_utf8
        call     append_json_escaped
        pop      esi ecx
        ret


;;============================================================================;;
; cp866_to_utf8 ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts cp866 text (keyboard and edit box input) to UTF-8.                ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = cp866 text                                                      ;;
;>      ecx = length in bytes                                                 ;;
;>      edi = destination, room for 3 bytes per input byte                    ;;
;< OUT: edi = advanced past the written bytes                                 ;;
;;============================================================================;;
cp866_to_utf8:
        push     eax ecx esi
        cld
        test     ecx, ecx
        jz       .done

.loop:
        lodsb
        cmp      al, 0x80
        jb       .one_byte

        movzx    eax, al
        movzx    eax, word [cp866_unicode + eax*2 - 0x100]
        cmp      eax, 0x800
        jb       .two_bytes

; three bytes: 1110xxxx 10xxxxxx 10xxxxxx
        push     eax
        shr      eax, 12
        or       al, 0xE0
        stosb
        mov      eax, [esp]
        shr      eax, 6
        and      al, 0x3F
        or       al, 0x80
        stosb
        pop      eax
        and      al, 0x3F
        or       al, 0x80
        jmp      .one_byte

.two_bytes:
; two bytes: 110xxxxx 10xxxxxx
        push     eax
        shr      eax, 6
        or       al, 0xC0
        stosb
        pop      eax
        and      al, 0x3F
        or       al, 0x80

.one_byte:
        stosb
        dec      ecx
        jnz      .loop

.done:
        pop      esi ecx eax
        ret


;;============================================================================;;
; utf8_to_cp866 ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts UTF-8 text to cp866. Characters cp866 doesn't have become '?'.    ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = UTF-8 text                                                      ;;
;>      ecx = length in bytes                                                 ;;
;>      edi = destination, room for ecx bytes                                 ;;
;< OUT: edi = advanced past the written bytes                                 ;;
;;============================================================================;;
utf8_to_cp866:
        push     eax ebx ecx edx esi
        cld
        test     ecx, ecx
        jz       .done

.loop:
        movzx    eax, byte [esi]
        inc      esi
        dec      ecx
        cmp      al, 0x80
        jb       .store

; lead byte: payload bits and the number of continuation bytes
        cmp      al, 0xC0
        jb       .bad                                           ; stray continuation byte
        mov      edx, 1
        and      al, 0x1F
        cmp      byte [esi - 1], 0xE0
        jb       .continuation
        mov      edx, 2
        and      al, 0x0F
        cmp      byte [esi - 1], 0xF0
        jb       .continuation
        mov      edx, 3
        and      al, 0x07
        cmp      byte [esi - 1], 0xF8
        jae      .bad

.continuation:
        test     ecx, ecx
        jz       .bad                                           ; cut off
        movzx    ebx, byte [esi]
        mov      bh, bl
        and      bh, 0xC0
        cmp      bh, 0x80
        jne      .bad                                           ; left for the next character
        inc      esi
        dec      ecx
        shl      eax, 6
        and      ebx, 0x3F
        or       eax, ebx
        dec      edx
        jnz      .continuation

; code point -> cp866 0x80..0xFF
        cmp      eax, 0xFFFF
        ja       .bad
        xor      ebx, ebx

.lookup:
        cmp      ax, [cp866_unicode + ebx * 2]
        je       .mapped
        inc      ebx
        cmp      ebx, 128
        jb       .lookup
        jmp      .bad

.mapped:
        lea      eax, [ebx + 0x80]
        jmp      .store

.bad:
        mov      al, '?'

.store:
        stosb
        test     ecx, ecx
        jnz      .loop

.done:
        pop      esi edx ecx ebx eax
        ret


;;============================================================================;;
; json_cmp_asciiz ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Compares a json_string value's characters against an ASCIIZ string.        ;;
;? A value of any other type never matches.                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = json_value*                                                     ;;
;>      eax = ASCIIZ pointer                                                  ;;
;< OUT: eax = 1 if equal, 0 if not                                            ;;
;;============================================================================;;
json_cmp_asciiz:
        push     esi edi ecx
        cmp      dword [edx + json_value.type], json_string
        jne      .not_equal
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
; text_first_line ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Finds where the first line of a text ends.                                 ;;
;;----------------------------------------------------------------------------;;
;> IN : edx = text pointer                                                    ;;
;>      esi = length in bytes                                                 ;;
;< OUT: esi = length of the first line, without its line feed                 ;;
;;============================================================================;;
text_first_line:
        push     eax ecx edi
        test     esi, esi
        jz       .done
        mov      edi, edx
        mov      ecx, esi
        mov      al, 10
        cld
        repne    scasb
        jne      .done
        sub      esi, ecx
        dec      esi

.done:
        pop      edi ecx eax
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


;;============================================================================;;
; civil_to_days ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts a civil calendar date to days since 1970-01-01. Leap years and    ;;
;? century rules handled. Uses Howard Hinnant's algorithm (public domain).    ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = full year (e.g. 2026)                                           ;;
;>      ebx = month (1..12)                                                   ;;
;>      ecx = day (1..31)                                                     ;;
;< OUT: eax = days since 1970-01-01                                           ;;
;? Clobbers eax, ebx, ecx, edx, esi, edi.                                     ;;
;;============================================================================;;
civil_to_days:
        push    ebx ecx edx esi edi
        sub     esp, 20

; locals:  [esp+0]=year  [esp+4]=month  [esp+8]=day
;          [esp+12]=yoe  [esp+16]=era

        mov     esi, ebx                ; esi = month
        mov     edi, ecx                ; edi = day

        cmp     esi, 2
        jg      @f
        add     esi, 12
        dec     eax

  @@:
        mov     [esp+0], eax
        mov     [esp+4], esi
        mov     [esp+8], edi

; era = year / 400, yoe = year % 400
        xor     edx, edx
        mov     ecx, 400
        div     ecx
        mov     [esp+16], eax           ; era
        mov     [esp+12], edx           ; yoe

; doy = (153 * (m - 3) + 2) / 5 + d - 1
        mov     eax, [esp+4]
        sub     eax, 3
        imul    eax, 153
        add     eax, 2
        xor     edx, edx
        mov     ecx, 5
        div     ecx
        add     eax, [esp+8]
        dec     eax
        mov     esi, eax                ; doy

; doe = yoe * 365 + yoe / 4 - yoe / 100 + doy
        mov     eax, [esp+12]
        mov     ebx, eax
        imul    ebx, 365

        xor     edx, edx
        mov     ecx, 4
        div     ecx
        add     ebx, eax

        mov     eax, [esp+12]
        xor     edx, edx
        mov     ecx, 100
        div     ecx
        sub     ebx, eax

        add     ebx, esi                ; doe

; days = era * 146097 + doe - 719468
        mov     eax, [esp+16]
        imul    eax, 146097
        add     eax, ebx
        sub     eax, 719468

        add     esp, 20
        pop     edi esi edx ecx ebx
        ret


;;============================================================================;;
; tz_detect ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Detects the user's UTC offset.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = Unix seconds (UTC) from the event                               ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
tz_detect:
        cmp      dword [tz_detected], 0
        jnz      .done

; skip during initial sync
        cmp      dword [initial_sync_done], 0
        jz       .done

        test     eax, eax
        jz       .done

; only retry on newer events than the last attempt
        cmp      eax, [tz_last_tried_sec]
        jbe      .done
        mov      [tz_last_tried_sec], eax

        push     ebx ecx edx esi edi

        mov      [tz_server_sec], eax

; read local date
        mcall    SF_GET_SYS_DATE

        mov      ebx, eax
        shr      ebx, 16
        and      ebx, 0xFF              ; DD (BCD)
        mov      ecx, eax
        shr      ecx, 8
        and      ecx, 0xFF              ; MM (BCD)
        and      eax, 0xFF              ; YY (BCD)

; decode DD
        mov      edx, ebx
        shr      edx, 4
        and      ebx, 0x0F
        imul     edx, 10
        add      ebx, edx               ; day (binary)

; decode MM
        mov      edx, ecx
        shr      edx, 4
        and      ecx, 0x0F
        imul     edx, 10
        add      ecx, edx               ; month (binary)

; decode YY
        mov      edx, eax
        shr      edx, 4
        and      eax, 0x0F
        imul     edx, 10
        add      eax, edx               ; YY (binary)
        cmp      eax, 70
        jb       @f
        add      eax, 1900
        jmp      .have_year

  @@:
        add      eax, 2000

.have_year:
        xchg     ebx, ecx               ; ebx = month, ecx = day
        call     civil_to_days          ; eax = days since 1970

        imul     eax, 86400
        mov      [tz_local_days_sec], eax

; read local time
        mcall    SF_GET_SYS_TIME

        mov      ebx, eax
        shr      ebx, 16                        ; SS (BCD)
        mov      ecx, eax
        shr      ecx, 8
        and      ecx, 0xFF                      ; MM (BCD)
        and      eax, 0xFF                      ; HH (BCD)

; decode HH
        mov      edx, eax
        shr      edx, 4
        and      eax, 0x0F
        imul     edx, 10
        add      eax, edx                       ; eax = hour

; decode MM
        mov      edx, ecx
        shr      edx, 4
        and      ecx, 0x0F
        imul     edx, 10
        add      ecx, edx                       ; ecx = minute

; decode SS
        mov      edx, ebx
        shr      edx, 4
        and      ebx, 0x0F
        imul     edx, 10
        add      ebx, edx                       ; ebx = second

        imul     eax, 3600
        imul     ecx, 60
        add      eax, ecx
        add      eax, ebx
        add      eax, [tz_local_days_sec]       ; local_unix

; offset = local_unix − server_unix
        sub      eax, [tz_server_sec]

; reject if outside ±14 h (50400 s)
; clocking isn't clocking!
        cmp      eax, 50400
        jg       .reject
        cmp      eax, -50400
        jl       .reject

; round to nearest 900 s (15 min), preserving sign
        test     eax, eax
        jns      .round_pos
        neg      eax
        add      eax, 450
        xor      edx, edx
        mov      ecx, 900
        div      ecx
        imul     eax, 15
        neg      eax
        jmp      .store

.round_pos:
        add      eax, 450
        xor      edx, edx
        mov      ecx, 900
        div      ecx
        imul     eax, 15

.store:
        mov      [timezone_offset_min], eax
        mov      dword [tz_detected], 1
        DEBUGF   1, "tz: offset=%d min\n", eax
        pop      edi esi edx ecx ebx
        ret

.reject:
        DEBUGF   1, "tz: rejected (offset out of range)\n"
        pop      edi esi edx ecx ebx
        ret

.done:
        ret


;;============================================================================;;
; parse_mxid ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Parses a Matrix ID (MXID) of the form "@localpart:domain" to extract the   ;;
;? domain part.                                                               ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = MXID pointer                                                    ;;
;>      ecx = MXID length                                                     ;;
;< OUT: eax = 0 on success, -1 on invalid input                               ;;
;<      [disc_domain_ptr] = pointer to the domain part                        ;;
;<      [disc_domain_len] = domain byte length (including any port)           ;;
;;============================================================================;;
parse_mxid:
        test     ecx, ecx
        jz       .fail

; must start with '@'
        cmp      byte [esi], '@'
        jne      .fail

; scan for the first ':'
        mov      edi, esi
        inc      edi                        ; skip '@'
        mov      ebx, ecx
        dec      ebx                        ; bytes remaining after '@'

.find_colon:
        test     ebx, ebx
        jz       .fail
        cmp      byte [edi], ':'
        je       .colon_found
        inc      edi
        dec      ebx
        jmp      .find_colon

.colon_found:
; localpart must be non-empty
        lea      eax, [esi + 1]
        cmp      eax, edi
        jae      .fail

; extract domain part
        inc      edi
        dec      ebx                        ; bytes after ':'
        test     ebx, ebx
        jz       .fail                      ; empty domain

        mov      [disc_domain_ptr], edi
        mov      [disc_domain_len], ebx

        xor      eax, eax
        ret

.fail:
        mov      eax, -1
        ret
