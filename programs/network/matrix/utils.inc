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
;? Clobbers eax, ecx, esi.                                                    ;;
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
; json_escaped_length ;///////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Counts the bytes append_json_escaped writes for a byte string.             ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source pointer                                                  ;;
;>      ecx = source length                                                   ;;
;< OUT: eax = escaped length, in bytes                                        ;;
;? Clobbers ecx, esi.                                                         ;;
;;============================================================================;;
json_escaped_length:
        push     edx
        xor      edx, edx
        test     ecx, ecx
        jz       .done

.loop:
        lodsb
        cmp      al, '"'
        je       .two
        cmp      al, '\'
        je       .two
        cmp      al, 0x1F
        ja       .one
        cmp      al, 0x0A
        je       .two
        cmp      al, 0x0D
        je       .two
        cmp      al, 0x09
        je       .two
        jmp      .next                     ; other control bytes are dropped

.two:
        inc      edx

.one:
        inc      edx

.next:
        dec      ecx
        jnz      .loop

.done:
        mov      eax, edx
        pop      edx
        ret


;;============================================================================;;
; copy_asciiz ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Copies a NUL-terminated string to a destination buffer.                    ;;
;? Clobbers esi.                                                              ;;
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
; utf8_fit ;//////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Shortens UTF-8 text to at most a number of bytes, between two characters.  ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text                                                            ;;
;>      ecx = length in bytes                                                 ;;
;>      eax = most bytes                                                      ;;
;< OUT: ecx = length that fits                                                ;;
;;============================================================================;;
utf8_fit:
        cmp      ecx, eax
        jbe      .done
        push     eax
        mov      ecx, eax

.back:
        test     ecx, ecx
        jz       .fit
        mov      al, [esi + ecx]
        and      al, 0xC0
        cmp      al, 0x80
        jne      .fit                                   ; a character starts here
        dec      ecx
        jmp      .back

.fit:
        pop      eax

.done:
        ret


;;============================================================================;;
; utf8_repair ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Replaces each byte that is not part of a whole UTF-8 character with '?',   ;;
;? so the app and the kernel count the same characters.                       ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text                                                            ;;
;>      ecx = length in bytes                                                 ;;
;< OUT: eax = how many bytes were replaced                                    ;;
;;============================================================================;;
utf8_repair:
        push     ebx ecx edx esi edi
        xor      eax, eax
        lea      edx, [esi + ecx]                       ; end of the text

.next:
        cmp      esi, edx
        jae      .done
        mov      bl, [esi]
        cmp      bl, 0x80
        jb       .skip

; a lead byte: how many continuation bytes must follow
        mov      ecx, 1
        cmp      bl, 0xC2
        jb       .bad
        cmp      bl, 0xE0
        jb       .check
        inc      ecx
        cmp      bl, 0xF0
        jb       .check
        inc      ecx
        cmp      bl, 0xF4
        ja       .bad

.check:
        lea      edi, [esi + ecx]
        cmp      edi, edx
        jae      .bad                                   ; cut off by the end
        mov      edi, esi

  @@:
        inc      edi
        mov      bl, [edi]
        and      bl, 0xC0
        cmp      bl, 0x80
        jne      .bad
        dec      ecx
        jnz      @b
        lea      esi, [edi + 1]
        jmp      .next

.bad:
        mov      byte [esi], '?'
        inc      eax

.skip:
        inc      esi
        jmp      .next

.done:
        pop      edi esi edx ecx ebx
        ret


;;============================================================================;;
; append_json_cp866 ;/////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts typed cp866 text to UTF-8 (in input_utf8) and appends it          ;;
;? JSON-escaped.                                                              ;;
;? Clobbers eax.                                                              ;;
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
;? Clobbers edx.                                                              ;;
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
;? Unreserved bytes per RFC 3986 (A-Z, a-z, 0-9, '-', '_', '.', '~') pass     ;;
;? through unchanged. Everything else becomes %XX with uppercase hex.         ;;
;? Clobbers esi.                                                              ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = source ASCIIZ                                                   ;;
;>      edi = destination buffer                                              ;;
;< OUT: edi = the trailing NUL, as copy_asciiz leaves it                      ;;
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
;? Detects the user's UTC offset from a fresh event.                          ;;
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
        call     tz_from_utc

.done:
        ret


;;============================================================================;;
; tz_from_utc ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Sets the UTC offset from the local clock and a known UTC time.             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = Unix seconds (UTC) of the current moment                        ;;
;< OUT: none                                                                  ;;
;;============================================================================;;
tz_from_utc:
        push     eax ebx ecx edx esi edi

; read local date
        mcall    SF_GET_SYS_DATE                ; 0x00DDMMYY (BCD)
        mov      edi, eax
        shr      eax, 16
        call     bcd_to_bin
        mov      ecx, eax                       ; day
        mov      eax, edi
        shr      eax, 8
        call     bcd_to_bin
        mov      ebx, eax                       ; month
        mov      eax, edi
        call     bcd_to_bin
        add      eax, 2000                      ; 70..99 are 1970..1999
        cmp      eax, 2070
        jb       @f
        sub      eax, 100

  @@:
        call     civil_to_days
        imul     edi, eax, 86400                ; local midnight

; read local time
        mcall    SF_GET_SYS_TIME                ; 0x00SSMMHH (BCD)
        mov      esi, eax
        call     bcd_to_bin
        imul     ebx, eax, 3600                 ; hours
        mov      eax, esi
        shr      eax, 8
        call     bcd_to_bin
        imul     eax, 60
        add      ebx, eax                       ; + minutes
        mov      eax, esi
        shr      eax, 16
        call     bcd_to_bin
        add      ebx, eax                       ; + seconds

; offset = local - UTC
        lea      eax, [edi + ebx]
        sub      eax, [esp + 20]                ; the saved eax

; reject if outside +-14 h (50400 s)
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
        pop      edi esi edx ecx ebx eax
        ret

.reject:
        DEBUGF   1, "tz: rejected (offset out of range)\n"
        pop      edi esi edx ecx ebx eax
        ret


;;============================================================================;;
; bcd_to_bin ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Converts a BCD byte to binary.                                             ;;
;;----------------------------------------------------------------------------;;
;> IN : al = BCD byte                                                         ;;
;< OUT: eax = value                                                           ;;
;;============================================================================;;
bcd_to_bin:
        push     edx
        movzx    eax, al
        mov      edx, eax
        shr      edx, 4
        and      eax, 0x0F
        imul     edx, 10
        add      eax, edx
        pop      edx
        ret


;;============================================================================;;
; parse_http_date ;///////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Parses an HTTP date ("Sun, 06 Nov 1994 08:49:37 GMT").                     ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = date text                                                       ;;
;< OUT: eax = Unix seconds (UTC), 0 if malformed                              ;;
;;============================================================================;;
parse_http_date:
        push     ebx ecx edx esi edi ebp

; skip the weekday
        cmp      word [esi + 3], ', '
        jne      .fail
        add      esi, 5

        mov      ecx, 2
        call     parse_digits
        cmp      dl, ' '
        jne      .fail
        mov      ebx, eax
        shl      ebx, 8                         ; day in bh

; month name to 1..12
        lodsd
        mov      edx, eax
        shr      edx, 24
        cmp      dl, ' '
        jne      .fail
        and      eax, 0x00FFFFFF
        mov      edi, http_months
        mov      ecx, 12
        repne    scasd
        jne      .fail
        mov      bl, 12
        sub      bl, cl                         ; month in bl

        mov      ecx, 4
        call     parse_digits
        cmp      dl, ' '
        jne      .fail
        mov      edi, eax                       ; year

; time of day in seconds
        mov      ecx, 2
        call     parse_digits
        cmp      dl, ':'
        jne      .fail
        imul     ebp, eax, 3600
        mov      ecx, 2
        call     parse_digits
        cmp      dl, ':'
        jne      .fail
        imul     eax, 60
        add      ebp, eax
        mov      ecx, 2
        call     parse_digits
        cmp      dl, ' '
        jne      .fail
        add      ebp, eax

        mov      eax, edi
        movzx    ecx, bh
        movzx    ebx, bl
        call     civil_to_days
        imul     eax, 86400
        add      eax, ebp
        jmp      .done

.fail:
        xor      eax, eax

.done:
        pop      ebp edi esi edx ecx ebx
        ret


;;============================================================================;;
; parse_digits ;//////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Parses a fixed number of decimal digits.                                   ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = text                                                            ;;
;>      ecx = digit count                                                     ;;
;< OUT: eax = value                                                           ;;
;<      dl = byte after the digits, 0 if one is missing                       ;;
;<      esi = past that byte                                                  ;;
;? Clobbers ecx, edx.                                                         ;;
;;============================================================================;;
parse_digits:
        xor      eax, eax

.digit:
        movzx    edx, byte [esi]
        sub      edx, '0'
        cmp      edx, 9
        ja       .bad
        inc      esi
        imul     eax, 10
        add      eax, edx
        dec      ecx
        jnz      .digit

        mov      dl, [esi]
        inc      esi
        ret

.bad:
        xor      edx, edx
        ret


;;============================================================================;;
; format_size ;///////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Writes a byte count as "823 B", "12.4 KB", "1.2 MB" or "3 GB".             ;;
;;----------------------------------------------------------------------------;;
;> IN : eax = bytes                                                           ;;
;>      edi = destination buffer                                              ;;
;< OUT: edi = at the NUL                                                      ;;
;;============================================================================;;
format_size:
        push     eax ebx ecx edx esi
        mov      esi, str_size_b
        cmp      eax, 1024
        jb       .whole

; pick the unit
        mov      ebx, 1024
        mov      esi, str_size_kb
        cmp      eax, 1024 * 1024
        jb       .tenths
        mov      ebx, 1024 * 1024
        mov      esi, str_size_mb
        cmp      eax, 1024 * 1024 * 1024
        jb       .tenths
        mov      ebx, 1024 * 1024 * 1024
        mov      esi, str_size_gb

.tenths:
        mov      ecx, 10
        mul      ecx
        div      ebx                            ; in tenths of the unit
        xor      edx, edx
        div      ecx
        call     itoa_decimal

; one decimal below 100
        cmp      eax, 100
        jae      .unit
        mov      byte [edi], '.'
        inc      edi
        lea      eax, [edx + '0']
        stosb
        jmp      .unit

.whole:
        call     itoa_decimal

.unit:
        call     copy_asciiz
        pop      esi edx ecx ebx eax
        ret


;;============================================================================;;
; parse_mxc ;/////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks an mxc:// URL and copies its "server/id" part.                      ;;
;;----------------------------------------------------------------------------;;
;> IN : esi = URL                                                             ;;
;>      ecx = URL length                                                      ;;
;>      edi = destination buffer                                              ;;
;< OUT: eax = 0 if valid, -1 if not                                           ;;
;<      edi = past the NUL                                                    ;;
;;============================================================================;;
parse_mxc:
        push     ebx ecx edx esi

        cmp      ecx, 6
        jbe      .bad
        cmp      dword [esi], 'mxc:'
        jne      .bad
        cmp      word [esi + 4], '//'
        jne      .bad
        add      esi, 6
        sub      ecx, 6

; "." or ".." would climb out of the download path
        cmp      byte [esi], '.'
        je       .bad

; server name, up to the slash
        mov      ebx, mxc_server_chars
        xor      edx, edx

.server:
        lodsb
        cmp      al, '/'
        je       .server_done
        call     media_char_ok
        jc       .bad
        stosb
        inc      edx
        cmp      edx, MEDIA_SERVER_MAX
        ja       .bad
        dec      ecx
        jnz      .server
        jmp      .bad                           ; no media ID

.server_done:
        test     edx, edx
        jz       .bad
        stosb
        dec      ecx                            ; the slash
        jz       .bad
        cmp      ecx, MEDIA_ID_MAX
        ja       .bad

; media ID, the rest
        mov      ebx, mxc_id_chars

.id:
        lodsb
        call     media_char_ok
        jc       .bad
        stosb
        dec      ecx
        jnz      .id

        mov      byte [edi], 0
        inc      edi
        xor      eax, eax
        jmp      .done

.bad:
        or       eax, -1

.done:
        pop      esi edx ecx ebx
        ret


;;============================================================================;;
; media_char_ok ;/////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Checks a character of an mxc:// URL part.                                  ;;
;;----------------------------------------------------------------------------;;
;> IN : al = character                                                        ;;
;>      ebx = ASCIIZ extra characters allowed besides letters and digits      ;;
;< OUT: CF = 1 if not allowed                                                 ;;
;;============================================================================;;
media_char_ok:
        cmp      al, '0'
        jb       .extra
        cmp      al, '9'
        jbe      .ok
        cmp      al, 'A'
        jb       .extra
        cmp      al, 'Z'
        jbe      .ok
        cmp      al, 'a'
        jb       .extra
        cmp      al, 'z'
        jbe      .ok

.extra:
        push     ebx

.scan:
        cmp      byte [ebx], 0
        je       .no
        cmp      al, [ebx]
        je       .yes
        inc      ebx
        jmp      .scan

.yes:
        pop      ebx

.ok:
        clc
        ret

.no:
        pop      ebx
        stc
        ret


;;============================================================================;;
; parse_mxid ;////////////////////////////////////////////////////////////////;;
;;----------------------------------------------------------------------------;;
;? Parses a Matrix ID (MXID) of the form "@localpart:domain" to extract the   ;;
;? domain part.                                                               ;;
;? Clobbers ebx, edi.                                                         ;;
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
