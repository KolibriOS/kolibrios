;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                                 ;;
;; Copyright (C) KolibriOS team 2004-2026. All rights reserved.    ;;
;; Distributed under terms of the GNU General Public License       ;;
;;                                                                 ;;
;;  HTTP library for KolibriOS                                     ;;
;;                                                                 ;;
;;   Written by hidnplayr@kolibrios.org                            ;;
;;   Proxy code written by CleverMouse                             ;;
;;                                                                 ;;
;;         GNU GENERAL PUBLIC LICENSE                              ;;
;;          Version 2, June 1991                                   ;;
;;                                                                 ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

; references:
; "HTTP made really easy", http://www.jmarshall.com/easy/http/
; "Hypertext Transfer Protocol -- HTTP/1.1", http://tools.ietf.org/html/rfc2616


        URLMAXLEN       = 65535
        BUFFERSIZE      = 512*1024
        TIMEOUT         = 500  ; in 1/100 s

        __DEBUG__       = 1
        __DEBUG_LEVEL__ = 2


format MS COFF

public @EXPORT as 'EXPORTS'

include '../../../struct.inc'
include '../../../proc32.inc'
include '../../../macros.inc'
purge section,mov,add,sub
include '../../../debug-fdo.inc'

include '../../../network.inc'
include 'http.inc'
include 'mbedtls.inc'

virtual at 0
        http_msg http_msg
end virtual

macro copy_till_zero {
local   .copyloop, .copydone
  .copyloop:
        lodsb
        test    al, al
        jz      .copydone
        stosb
        jmp     .copyloop
  .copydone:
}

macro HTTP_init_buffer buffer, socketnum, flags {

        mov     eax, buffer
        push    socketnum
        popd    [eax + http_msg.socket]
        lea     esi, [eax + http_msg.http_header]
        push    flags
        pop     [eax + http_msg.flags]
        or      [eax + http_msg.flags], FLAG_CONNECTED
        mov     [eax + http_msg.write_ptr], esi

        mov     ebx, [buffersize]
        sub     ebx, http_msg.http_header
        mov     [eax + http_msg.buffer_length], ebx
        mov     [eax + http_msg.chunk_ptr], 0

        mov     [eax + http_msg.status], 0
        mov     [eax + http_msg.header_length], 0
        mov     [eax + http_msg.content_ptr], 0
        mov     [eax + http_msg.content_length], 0
        mov     [eax + http_msg.content_received], 0

        push    eax ebp
        mov     ebp, eax
        mcall   26, 9
        mov     [ebp + http_msg.timestamp], eax
        pop     ebp eax
}

section '.flat' code readable align 16

;;===========================================================================;;
lib_init: ;//////////////////////////////////////////////////////////////////;;
;;---------------------------------------------------------------------------;;
;? Library entry point (called after library load)                           ;;
;;---------------------------------------------------------------------------;;
;> eax = pointer to memory allocation routine                                ;;
;> ebx = pointer to memory freeing routine                                   ;;
;> ecx = pointer to memory reallocation routine                              ;;
;> edx = pointer to library loading routine                                  ;;
;;---------------------------------------------------------------------------;;
;< eax = 1 (fail) / 0 (ok)                                                   ;;
;;===========================================================================;;
        mov     [mem.alloc], eax
        mov     [mem.free], ebx
        mov     [mem.realloc], ecx

        cmp     [dll.load], edx
        je      .ok

        mov     [dll.load], edx

        invoke  dll.load, @IMPORT
        test    eax, eax
        jnz     .error

; load proxy settings
        pusha
        invoke  ini.get_str, inifile, sec_proxy, key_proxy, proxyAddr, 256, proxyAddr
        invoke  ini.get_int, inifile, sec_proxy, key_proxyport, 80
        mov     [proxyPort], eax
        invoke  ini.get_str, inifile, sec_proxy, key_user, proxyUser, 256, proxyUser
        invoke  ini.get_str, inifile, sec_proxy, key_password, proxyPassword, 256, proxyPassword

; load https settings
        invoke  ini.get_str, inifile, sec_https, key_mbedtls, mbedtls_path, 256, def_mbedtls
        invoke  ini.get_str, inifile, sec_https, key_capath, ca_path, 256, def_capath
        popa

  .ok:
        DEBUGF  1, "HTTP library: init OK\n"
        xor     eax, eax
        ret

  .error:
        DEBUGF  2, "ERROR loading http.obj dependencies\n"
        xor     eax, eax
        inc     eax
        ret


;;================================================================================================;;
proc HTTP_buffersize_get ;////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Get HTTP buffer size                                                                           ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = buffer size in bytes                                                                     ;;
;;================================================================================================;;

        mov     eax, [buffersize]
        ret

endp

;;================================================================================================;;
proc HTTP_buffersize_set ;////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Set HTTP buffer size                                                                           ;;
;;------------------------------------------------------------------------------------------------;;
;> eax = buffer size in bytes                                                                     ;;
;;================================================================================================;;

        mov     [buffersize], eax
        ret

endp


;;================================================================================================;;
proc HTTP_disconnect identifier ;/////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Stops the open connection                                                                      ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = pointer to buffer containing http_msg struct.                                   ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        pusha
        mov     ebp, [identifier]

        test    [ebp + http_msg.flags], FLAG_CONNECTED
        jz      .already_closed

        stdcall http_close_connection, ebp
        popa
        ret

  .already_closed:
        DEBUGF  1, "Cannot close already closed connection!\n"
        popa
        ret

endp


;;================================================================================================;;
proc HTTP_free identifier ;///////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Free the http_msg structure                                                                    ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = pointer to buffer containing http_msg struct.                                   ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        DEBUGF  1, "HTTP_free: 0x%x\n", [identifier]
        pusha
        mov     ebp, [identifier]

        stdcall http_close_connection, ebp

        invoke  mem.free, [ebp + http_msg.content_ptr]
        invoke  mem.free, ebp
        popa
        ret

endp



;;================================================================================================;;
proc HTTP_head URL, identifier, flags, add_header ;///////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initiates a HTTP connection, using 'HEAD' method.                                              ;;
;? This will only return HTTP header and status, no content                                       ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags                = Flags indicating how to threat the connection.                          ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.     ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr                                                                   ;;
;;================================================================================================;;

        stdcall http_handle_request, str_head, 0, [URL], [identifier], [flags], [add_header], 0, 0
        ret
endp



;;================================================================================================;;
proc HTTP_get URL, identifier, flags, add_header ;////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initiates a HTTP connection, using 'GET' method.                                               ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags                = Flags indicating how to threat the connection.                          ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.     ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr                                                                   ;;
;;================================================================================================;;

        stdcall http_handle_request, str_get, 0, [URL], [identifier], [flags], [add_header], 0, 0
        ret
endp



;;================================================================================================;;
proc HTTP_delete URL, identifier, flags, add_header ;/////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initiates a HTTP connection, using 'DELETE' method.                                            ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags                = Flags indicating how to threat the connection.                          ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.     ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr                                                                   ;;
;;================================================================================================;;

        stdcall http_handle_request, str_delete, 0, [URL], [identifier], [flags], [add_header], 0, 0
        ret
endp



;;================================================================================================;;
proc HTTP_put URL, identifier, flags, add_header, content_type, content_length ;//////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initiates a HTTP connection, using 'PUT' method.                                               ;;
;? This method is used to send/replace data on the HTTP server                                    ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags                = Flags indicating how to threat the connection.                          ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.     ;;
;> content_type         = pointer to ASCIIZ string containing content type                        ;;
;> content_length       = length of content (in bytes)                                            ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr (aka Identifier)                                                  ;;
;;================================================================================================;;

        stdcall http_handle_request, str_put, 1, [URL], [identifier], [flags], [add_header], [content_type], [content_length]
        ret
endp



;;================================================================================================;;
proc HTTP_post URL, identifier, flags, add_header, content_type, content_length ;/////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initiates a HTTP connection, using 'POST' method.                                              ;;
;? This method is used to send data to the HTTP server                                            ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags                = Flags indicating how to threat the connection.                          ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.     ;;
;> content_type         = pointer to ASCIIZ string containing content type                        ;;
;> content_length       = length of content (in bytes)                                            ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr (aka Identifier)                                                  ;;
;;================================================================================================;;

        stdcall http_handle_request, str_post, 1, [URL], [identifier], [flags], [add_header], [content_type], [content_length]
        ret
endp



;;================================================================================================;;
proc HTTP_receive identifier ;////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Receive data from the server, parse headers and put data in receive buffer(s).                 ;;
;? To complete a transfer, this procedure must be called over and over again untill it returns 0. ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = pointer to buffer containing http_msg struct.                                   ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = -1 (not finished) / 0 finished                                                           ;;
;;================================================================================================;;

        pusha
        mov     ebp, [identifier]

; If the connection is closed, return immediately
        test    [ebp + http_msg.flags], FLAG_CONNECTED
        jz      .connection_closed

; Check if our receive buffer still has space
        cmp     [ebp + http_msg.buffer_length], 0
        jne     .receive

        test    [ebp + http_msg.flags], FLAG_RING
        jnz     .need_more_space

        test    [ebp + http_msg.flags], FLAG_STREAM
        jz      .err_header

        test    [ebp + http_msg.flags], FLAG_REUSE_BUFFER
        jz      .new_buffer

        mov     eax, [ebp + http_msg.content_ptr]
        mov     [ebp + http_msg.write_ptr], eax
        push    [buffersize]
        pop     [ebp + http_msg.buffer_length]
        jmp     .receive

  .new_buffer:
        invoke  mem.alloc, [buffersize]
        test    eax, eax
        jz      .err_no_ram
        mov     [ebp + http_msg.content_ptr], eax
        mov     [ebp + http_msg.write_ptr], eax
        push    [buffersize]
        pop     [ebp + http_msg.buffer_length]
        DEBUGF  1, "New buffer: 0x%x\n", eax

; Receive some data
  .receive:
        mov     edi, MSG_DONTWAIT
        test    [ebp + http_msg.flags], FLAG_BLOCK
        jz      @f
        xor     edi, edi
  @@:
        test    [ebp + http_msg.flags], FLAG_HTTPS          ; HTTPS?
        jnz     .https_recv

        mcall   recv, [ebp + http_msg.socket], [ebp + http_msg.write_ptr], \
                      [ebp + http_msg.buffer_length]
        jmp     .done

  .https_recv:
        stdcall tls_map_get, [ebp + http_msg.socket]
        test    eax, eax
        jz      .https_err
        
        cinvoke mbedtls_ssl_read, ebx, [ebp + http_msg.write_ptr], [ebp + http_msg.buffer_length]
        
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .https_recv
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .https_retry
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .https_retry
        cmp     eax, 0
        jl      .https_err_check_close

        jmp     .done

  .https_retry:
        mcall   26, 9
        sub     eax, [ebp + http_msg.timestamp]
        cmp     eax, TIMEOUT
        ja      .err_timeout
        popa
        xor     eax, eax
        dec     eax
        ret

  .https_err_check_close:
        cmp     eax, MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY      ; peer closed the connection?
        jne     .https_err
        xor     eax, eax
        jmp     .done

  .https_err:
        DEBUGF  1, "mbedtls_ssl_read error: 0x%x\n", eax
        mov     eax, 0xffffffff

  .done:
        cmp     eax, 0xffffffff
        je      .check_socket

        test    eax, eax
        jz      .server_closed
        DEBUGF  1, "Received %u bytes ", eax

; Update timestamp
        push    eax
        mcall   26, 9
        mov     [ebp + http_msg.timestamp], eax
        pop     eax

; Update pointers
        mov     edi, [ebp + http_msg.write_ptr]
        add     [ebp + http_msg.write_ptr], eax
        sub     [ebp + http_msg.buffer_length], eax
        DEBUGF  1, "buffer length = %d\n", [ebp + http_msg.buffer_length]

; If data is chunked, combine chunks into contiguous data.
        test    [ebp + http_msg.flags], FLAG_CHUNKED
        jnz     .chunk_loop

; Did we detect the (final) header yet?
        test    [ebp + http_msg.flags], FLAG_GOT_HEADER
        jnz     .header_parsed

;--------------------------------------------------------------
;
; Header parsing code begins here
;

; We havent found the (final) header yet, search for it..
  .scan_again:
        ; eax = total number of bytes received so far
        mov     eax, [ebp + http_msg.write_ptr]
        sub     eax, http_msg.http_header
        sub     eax, ebp
        sub     eax, [ebp + http_msg.header_length]
        ; edi is ptr to begin of header
        lea     edi, [ebp + http_msg.http_header]
        add     edi, [ebp + http_msg.header_length]
        ; put it in esi for next proc too
        mov     esi, edi
        sub     eax, 3
        jle     .need_more_data_for_header
  .scan_loop:
        ; scan for end of header (empty line)
        cmp     dword[edi], 0x0a0d0a0d                  ; end of header
        je      .end_of_header
        cmp     word[edi+2], 0x0a0a                     ; notice the use of offset + 2, to calculate header length correctly :)
        je      .end_of_header
        inc     edi
        dec     eax
        jnz     .scan_loop
        jmp     .need_more_data_for_header

  .end_of_header:
        add     edi, 4 - http_msg.http_header
        sub     edi, ebp
        mov     [ebp + http_msg.header_length], edi     ; If this isnt the final header, we'll use this as an offset to find real header.
        DEBUGF  1, "Header length: %u\n", edi

; Ok, we have found the header
        cmp     dword[esi], 'HTTP'
        jne     .err_header
        cmp     dword[esi+4], '/1.0'
        je      .http_1.0
        cmp     dword[esi+4], '/1.1'
        jne     .err_header
        or      [ebp + http_msg.flags], FLAG_HTTP11
  .http_1.0:
        cmp     byte[esi+8], ' '
        jne     .err_header

        add     esi, 9
        xor     eax, eax
        xor     ebx, ebx
        mov     ecx, 3
  .statusloop:
        lodsb
        sub     al, '0'
        jb      .err_header
        cmp     al, 9
        ja      .err_header
        lea     ebx, [ebx + 4*ebx]
        shl     ebx, 1
        add     ebx, eax
        dec     ecx
        jnz     .statusloop

; Ignore "100 - Continue" lines
        cmp     ebx, 100
        je      .scan_again

        DEBUGF  1, "Status: %u\n", ebx
        mov     [ebp + http_msg.status], ebx
        or      [ebp + http_msg.flags], FLAG_GOT_HEADER

; Now, convert all header names to lowercase.
; This way, it will be much easier to find certain header fields, later on.
        lea     esi, [ebp + http_msg.http_header]
        mov     ecx, [ebp + http_msg.header_length]
  .need_newline:
        inc     esi
        dec     ecx
        jz      .convert_done
        cmp     byte[esi], 10
        jne     .need_newline
; We have found a newline
; A line beginning with space or tabs has no header fields.
        inc     esi
        dec     ecx
        jz      .convert_done
        cmp     byte[esi], ' '
        je      .need_newline
        cmp     byte[esi], 9    ; horizontal tab
        je      .need_newline
        jmp     .convert_loop
  .next_char:
        inc     esi
        dec     ecx
        jz      .convert_done
  .convert_loop:
        cmp     byte[esi], ':'
        je      .need_newline
        cmp     byte[esi], 'A'
        jb      .next_char
        cmp     byte[esi], 'Z'
        ja      .next_char
        or      byte[esi], 0x20 ; convert to lowercase
        jmp     .next_char
  .convert_done:
        mov     byte[esi-1], 0
        lea     esi, [ebp + http_msg.http_header]
        DEBUGF  1, "Header names converted to lowercase:\n%s\n", esi

; Check for content-length header field.
        stdcall HTTP_find_header_field, ebp, str_cl
        test    eax, eax
        jz      .no_content
        or      [ebp + http_msg.flags], FLAG_CONTENT_LENGTH

        xor     edx, edx
  .cl_loop:
        movzx   ebx, byte[eax]
        inc     eax
        cmp     bl, 10
        je      .cl_ok
        cmp     bl, 13
        je      .cl_ok
        cmp     bl, ' '
        je      .cl_ok
        sub     bl, '0'
        jb      .err_header
        cmp     bl, 9
        ja      .err_header
        lea     edx, [edx + edx*4]      ; edx = edx*10
        shl     edx, 1                  ;
        add     edx, ebx
        jmp     .cl_loop

  .cl_ok:
        mov     [ebp + http_msg.content_length], edx
        DEBUGF  1, "Content-length: %u\n", edx

        test    edx, edx
        jz      .got_all_data

        call    alloc_contentbuff
        test    eax, eax
        jz      .err_no_ram
        xor     eax, eax
        jmp     .header_parsed

  .no_content:
        DEBUGF  1, "Content-length not found.\n"
; We didnt find 'content-length', maybe server is using chunked transfer encoding?
  .multibuffer:
; Try to find 'transfer-encoding' header.
        stdcall HTTP_find_header_field, ebp, str_te
        test    eax, eax
        jnz     .ct_hdr_found

  .not_chunked:
        mov     edx, [buffersize]
        call    alloc_contentbuff
        test    eax, eax
        jz      .err_no_ram
        xor     eax, eax
        jmp     .header_parsed

  .ct_hdr_found:
        mov     ebx, dword[eax]
        or      ebx, 0x20202020
        cmp     ebx, 'chun'
        jne     .not_chunked
        mov     ebx, dword[eax+4]
        or      ebx, 0x00202020
        and     ebx, 0x00ffffff
        cmp     ebx, 'ked'
        jne     .not_chunked

        or      [ebp + http_msg.flags], FLAG_CHUNKED
        DEBUGF  1, "Transfer type is: chunked\n"

        mov     edx, [buffersize]
        call    alloc_contentbuff
        test    eax, eax
        jz      .err_no_ram

; Set chunk pointer where first chunk should begin.
        mov     eax, [ebp + http_msg.content_ptr]
        mov     [ebp + http_msg.chunk_ptr], eax
        xor     eax, eax

;--------------------------------------------------------------
;
; Chunk parsing code begins here
;

  .chunk_loop:
        DEBUGF  1, "chunk_loop write_ptr=0x%x chunk_ptr=0x%x\n", [ebp + http_msg.write_ptr], [ebp + http_msg.chunk_ptr]
        mov     ecx, [ebp + http_msg.write_ptr]
        sub     ecx, [ebp + http_msg.chunk_ptr]
        jbe     .need_more_data_chunked                 ; amount of available bytes after chunkline start

; Chunkline starts here, convert the ASCII hex number into ebx
        mov     esi, [ebp + http_msg.chunk_ptr]

        xor     ebx, ebx
        cmp     byte[esi], 0x0d
        jne     .chunk_hex_loop
        dec     ecx
        jz      .need_more_data_chunked
        inc     esi
        cmp     byte[esi], 0x0a
        jne     .chunk_hex_loop
        dec     ecx
        jz      .need_more_data_chunked
        inc     esi
  .chunk_hex_loop:
        lodsb
        sub     al, '0'
        jb      .chunk_hex_end
        cmp     al, 9
        jbe     .chunk_hex
        sub     al, 'A' - '0' - 10
        jb      .chunk_hex_end
        cmp     al, 15
        jbe     .chunk_hex
        sub     al, 'a' - 'A'
        cmp     al, 15
        ja      .chunk_hex_end
  .chunk_hex:
        shl     ebx, 4
        add     bl, al
        dec     ecx
        jnz     .chunk_hex_loop
        jmp     .need_more_data_chunked
  .chunk_hex_end:
; Chunkline ends with a CR LF or simply LF
        dec     esi
  .end_of_chunkline?:
        lodsb
        cmp     al, 10                                  ; chunkline must always end with LF
        je      .end_of_chunkline
        dec     ecx
        jnz     .end_of_chunkline?
        xor     eax, eax
        jmp     .need_more_data_chunked                 ; chunkline is incomplete, request more data
  .end_of_chunkline:
        DEBUGF  1, "Chunk of 0x%x bytes\n", ebx
; If chunk size is 0, all chunks have been received.
        test    ebx, ebx
        jz      .got_all_data_chunked
; Calculate chunkline length
        mov     edx, esi
        sub     edx, [ebp + http_msg.chunk_ptr]         ; edx is now length of chunkline
        DEBUGF  1, "Chunkline is %u bytes long\n", edx
; Calculate how many data bytes we have received already
        mov     ecx, [ebp + http_msg.write_ptr]
        sub     ecx, [ebp + http_msg.chunk_ptr]
        sub     ecx, edx                                ; ecx is now number of received data bytes (without chunkline)
; Update content_received counter.
        test    [ebp + http_msg.flags], FLAG_STREAM or FLAG_RING
        jz      .chunkline_counted
        add     [ebp + http_msg.content_received], ecx
  .chunkline_counted:
; Calculate new write ptr
        sub     [ebp + http_msg.write_ptr], edx
        test    [ebp + http_msg.flags], FLAG_STREAM
        jnz     .dont_resize
; Realloc buffer, make it 'chunksize' bigger.
        mov     edx, ebx
        add     edx, [buffersize]
        mov     [ebp + http_msg.buffer_length], edx     ; remaining space in new buffer
        add     edx, [ebp + http_msg.write_ptr]
        sub     edx, [ebp + http_msg.content_ptr]
        DEBUGF  1, "Resizing buffer 0x%x, it will now be %u bytes\n", [ebp + http_msg.content_ptr], edx
        invoke  mem.realloc, [ebp + http_msg.content_ptr], edx
        DEBUGF  1, "New buffer = 0x%x\n", eax
        or      eax, eax
        jz      .err_no_ram
        call    recalculate_pointers                    ; Because it's possible that buffer begins on another address now
        add     esi, eax                                ; recalculate esi too!
  .dont_resize:
; Remove chunk header (aka chunkline) from the buffer by shifting all received data after chunkt_ptr to the left
        mov     edi, [ebp + http_msg.chunk_ptr]
        DEBUGF  1, "Removing chunkline esi=0x%x edi=0x%x ecx=%u\n", esi, edi, ecx
        rep movsb
; Update chunk ptr to point to next chunk
        add     [ebp + http_msg.chunk_ptr], ebx
; Set number of received bytes to 0, we already updated content_received
        xor     eax, eax
        jmp     .chunk_loop

;--------------------------------------------------------------
;
; end of proc code begins here
;

  .header_parsed:
        ; If we're using ring buffer, check we crossed the boundary
        test    [ebp + http_msg.flags], FLAG_RING
        jz      @f
        mov     ebx, [ebp + http_msg.content_ptr]
        add     ebx, [buffersize]
        cmp     [ebp + http_msg.write_ptr], ebx
        jb      @f
        DEBUGF  1, "Restarting at beginning of ring buffer\n"
        mov     ebx, [buffersize]
        sub     [ebp + http_msg.write_ptr], ebx
  @@:
        ; Header was already parsed and connection isnt chunked.
        ; Update content_received
        add     [ebp + http_msg.content_received], eax
        ; If we received content-length parameter, check if we received all the data
        test    [ebp + http_msg.flags], FLAG_CONTENT_LENGTH
        jz      @f
        mov     eax, [ebp + http_msg.content_received]
        cmp     eax, [ebp + http_msg.content_length]
        jae     .got_all_data
  @@:
        cmp     [ebp + http_msg.buffer_length], 0
        je      .buffer_full
        ; Need more data
        popa
        xor     eax, eax
        dec     eax
        ret

  .buffer_full:
        test    [ebp + http_msg.flags], FLAG_STREAM
        jnz     .multibuff
        mov     eax, [ebp + http_msg.write_ptr]
        add     eax, [buffersize]
        sub     eax, [ebp + http_msg.content_ptr]
        invoke  mem.realloc, [ebp + http_msg.content_ptr], eax
        or      eax, eax
        jz      .err_no_ram
        call    recalculate_pointers
        push    [buffersize]
        pop     [ebp + http_msg.buffer_length]
        ; Need more data
        popa
        xor     eax, eax
        dec     eax
        ret

  .multibuff:
        ; This buffer is full
        popa
        xor     eax, eax
        ret

  .need_more_data_for_header:
        cmp     [ebp + http_msg.buffer_length], 0
        je      .err_header                     ; It's just too damn long!
        ; Need more data
        popa
        xor     eax, eax
        dec     eax
        ret

  .need_more_data_chunked:
; If we're using ring buffer, check we crossed the boundary
        test    [ebp + http_msg.flags], FLAG_RING
        jz      @f
        mov     ebx, [ebp + http_msg.content_ptr]
        add     ebx, [buffersize]
        cmp     [ebp + http_msg.write_ptr], ebx
        jb      @f
        DEBUGF  1, "Restarting at beginning of ring buffer\n"
        mov     ebx, [buffersize]
        sub     [ebp + http_msg.write_ptr], ebx
  @@:
        ; We only got a partial chunk, or need more chunks, update content_received and request more data
        test    [ebp + http_msg.flags], FLAG_STREAM or FLAG_RING
        jz      .nmdc_exact
        add     [ebp + http_msg.content_received], eax
        jmp     .nmdc_ret
  .nmdc_exact:
        mov     eax, [ebp + http_msg.chunk_ptr]
        cmp     eax, [ebp + http_msg.write_ptr]
        jbe     @f
        mov     eax, [ebp + http_msg.write_ptr]
  @@:
        sub     eax, [ebp + http_msg.content_ptr]
        mov     [ebp + http_msg.content_received], eax
  .nmdc_ret:
        popa
        xor     eax, eax
        dec     eax
        ret

  .got_all_data_chunked:
        ; Woohoo, we got all the chunked data, calculate total number of bytes received.
        mov     eax, [ebp + http_msg.chunk_ptr]
        sub     eax, [ebp + http_msg.content_ptr]
        mov     [ebp + http_msg.content_length], eax
        mov     [ebp + http_msg.content_received], eax
  .got_all_data:
        DEBUGF  1, "We got all the data! (%u bytes)\n", [ebp + http_msg.content_received]
        or      [ebp + http_msg.flags], FLAG_GOT_ALL_DATA
        test    [ebp + http_msg.flags], FLAG_KEEPALIVE
        jnz     @f
        stdcall http_close_connection, ebp
  @@:
        popa
        xor     eax, eax
        ret

;--------------------------------------------------------------
;
; error handeling code begins here
;

  .check_socket:
        cmp     ebx, EWOULDBLOCK
        jne     .err_socket
        mcall   26, 9
        sub     eax, [ebp + http_msg.timestamp]
        cmp     eax, TIMEOUT
        ja      .err_timeout
        ; Need more data
        popa
        xor     eax, eax
        dec     eax
        ret

  .server_closed:
        DEBUGF  1, "server closed connection, transfer complete?\n"
        stdcall http_close_connection, ebp
        test    [ebp + http_msg.flags], FLAG_GOT_HEADER
        jz      .err_server_closed
        test    [ebp + http_msg.flags], FLAG_CONTENT_LENGTH
        jz      .got_all_data
  .err_server_closed:
        pop     eax
        DEBUGF  2, "ERROR: server closed connection unexpectedly\n"
        or      [ebp + http_msg.flags], FLAG_TRANSFER_FAILED
        jmp     .abort

  .err_header:
        pop     eax
        DEBUGF  2, "ERROR: invalid header\n"
        or      [ebp + http_msg.flags], FLAG_INVALID_HEADER
        jmp     .abort

  .err_no_ram:
        DEBUGF  2, "ERROR: out of RAM\n"
        or      [ebp + http_msg.flags], FLAG_NO_RAM
        jmp     .abort  ; TODO: dont abort connection (requires rechecking all codepaths..)

  .err_timeout:
        DEBUGF  2, "ERROR: timeout\n"
        or      [ebp + http_msg.flags], FLAG_TIMEOUT_ERROR
        jmp     .abort

  .err_socket:
        DEBUGF  2, "ERROR: socket error %u\n", ebx
        or      [ebp + http_msg.flags], FLAG_SOCKET_ERROR
  .abort:
        stdcall http_close_connection, ebp
  .connection_closed:
  .continue:
        popa
        xor     eax, eax
        ret

  .need_more_space:
        DEBUGF  1, "Buffer is full!\n"
        and     [ebp + http_msg.flags], not FLAG_NEED_MORE_SPACE
        popa
        xor     eax, eax
        ret

endp


alloc_contentbuff:

        test    [ebp + http_msg.flags], FLAG_RING
        jz      @f

        DEBUGF  1, "Allocating ring buffer\n"
        mcall   68, 29, [buffersize]
        or      eax, eax
        jz      .no_ram
        jmp     .allocated
  @@:

        test    [ebp + http_msg.flags], FLAG_STREAM
        jz      @f
        mov     edx, [buffersize]
  @@:

; Allocate content buffer
        invoke  mem.alloc, edx
        or      eax, eax
        jz      .no_ram

  .allocated:
        DEBUGF  1, "Content buffer allocated: 0x%x\n", eax

; Copy already received content into content buffer
        mov     edi, eax
        lea     esi, [ebp + http_msg.http_header]
        add     esi, [ebp + http_msg.header_length]
        mov     ecx, [ebp + http_msg.write_ptr]
        sub     ecx, esi
        mov     ebx, ecx
        rep movsb

; Update pointers to point to new buffer
        mov     [ebp + http_msg.content_ptr], eax
        mov     [ebp + http_msg.content_received], ebx
        sub     edx, ebx
        mov     [ebp + http_msg.buffer_length], edx
        add     eax, ebx
        mov     [ebp + http_msg.write_ptr], eax

; Shrink header buffer
        test    [ebp + http_msg.flags], FLAG_KEEPALIVE
        jnz     .skip_shrink

        mov     eax, http_msg.http_header
        add     eax, [ebp + http_msg.header_length]
        invoke  mem.realloc, ebp, eax
        or      eax, eax
        ret

  .skip_shrink:
        mov     eax, 1
        ret

  .no_ram:
        DEBUGF  2, "Error allocating content buffer!\n"
        mov     [ebp + http_msg.buffer_length], 0       ;;;
        ret



recalculate_pointers:

        sub     eax, [ebp + http_msg.content_ptr]
        jz      .done
        add     [ebp + http_msg.content_ptr], eax
        add     [ebp + http_msg.write_ptr], eax
        add     [ebp + http_msg.chunk_ptr], eax

  .done:
        ret



;;================================================================================================;;
proc HTTP_send identifier, dataptr, datalength ;//////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Send data to the server                                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = pointer to buffer containing http_msg struct.                                   ;;
;> dataptr      = pointer to data to be sent.                                                     ;;
;> datalength   = length of data (in bytes) to be sent                                            ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = number of bytes sent, -1 on error                                                        ;;
;;================================================================================================;;

        push    ebx ecx edx esi edi
        mov     edx, [identifier]
        test    [edx + http_msg.flags], FLAG_CONNECTED
        jz      .fail

        test    [edx + http_msg.flags], FLAG_HTTPS
        jnz     .https_send

        mcall   send, [edx + http_msg.socket], [dataptr], [datalength], 0
        pop     edi esi edx ecx ebx
        ret

  .https_send:
        stdcall tls_map_get, [edx + http_msg.socket]        ; get the TLS contexts for this socket
        test    eax, eax
        jz      .fail

        mov     esi, [datalength]
        mov     edx, 1000                       ; 10 second timeout counter

  .tls_write_loop:
        push    edx
        cinvoke mbedtls_ssl_write, ebx, [dataptr], [datalength]
        pop     edx
        
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .yield
        
        cmp     eax, 0
        jle     .fail

        mov     edx, 1000                 ; reset timeout counter on successful write
        add     [dataptr], eax            ; advance the buffer pointer
        sub     [datalength], eax         ; decrease the remaining length
        jz      .done
        jmp     .tls_write_loop

  .yield:
        dec     edx
        jz      .fail

        push    ebx             ; ssl_ctx: mcall sets ebx
        mcall   5, 1            ; yield 10ms
        pop     ebx
        jmp     .tls_write_loop
  
  .done:
        mov     eax, esi
        pop     edi esi edx ecx ebx
        ret

  .fail:
        DEBUGF  1, "ERROR: HTTP_send failed\n"

        pop     edi esi edx ecx ebx
        xor     eax, eax
        dec     eax
        ret

endp


;;================================================================================================;;
proc HTTP_find_header_field identifier, headername ;//////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Find a header field in the received HTTP header                                                ;;
;?                                                                                                ;;
;? NOTE: this function returns a pointer which points into the original header data.              ;;
;? The header field is terminated by a CR, LF, space or maybe even tab.                           ;;
;? A free operation should not be operated on this pointer!                                       ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = ptr to http_msg struct                                                          ;;
;> headername   = ptr to ASCIIZ string containing field you want to find (must be in lowercase)   ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / ptr to content of the HTTP header field                                      ;;
;;================================================================================================;;
        push    ebx ecx edx esi edi

        DEBUGF  1, "Find header field: %s\n", [headername]

        mov     ebx, [identifier]
        test    [ebx + http_msg.flags], FLAG_GOT_HEADER
        jz      .fail

        lea     edx, [ebx + http_msg.http_header]
        mov     ecx, edx
        add     ecx, [ebx + http_msg.header_length]

  .restart:
        mov     esi, [headername]
        mov     edi, edx
  .loop:
        cmp     edi, ecx
        jae     .fail
        lodsb
        scasb
        je      .loop
        test    al, al
        jz      .done?
  .next:
        inc     edx
        jmp     .restart

  .not_done:
        inc     edi
  .done?:
        cmp     byte[edi-1], ':'
        je      .almost_done
        cmp     byte[edi-1], ' '
        je      .not_done
        cmp     byte[edi-1], 9  ; tab
        je      .not_done

        jmp     .next

  .almost_done:                 ; FIXME: buffer overflow?
        dec     edi
        DEBUGF  1, "Found header field\n"
  .spaceloop:
        inc     edi
        cmp     byte[edi], ' '
        je      .spaceloop
        cmp     byte[edi], 9    ; tab
        je      .spaceloop

        mov     eax, edi
        pop     edi esi edx ecx ebx
        ret

  .fail:
        DEBUGF  1, "Header field not found\n"
        pop     edi esi edx ecx ebx
        xor     eax, eax
        ret

endp



;;================================================================================================;;
proc HTTP_escape URI, length ;////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;?                                                                                                ;;
;;------------------------------------------------------------------------------------------------;;
;> URI = ptr to ASCIIZ URI/data                                                                   ;;
;> length = length of URI/data                                                                    ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / ptr to ASCIIZ URI/data                                                       ;;
;< ebx = length of escaped URI/data                                                               ;;
;;================================================================================================;;

        DEBUGF  1, "HTTP_escape: %s\n", [URI]

        pusha

        invoke  mem.alloc, URLMAXLEN            ; FIXME: use length provided by caller to guess final size.
        test    eax, eax
        jz      .error
        mov     edx, URLMAXLEN-1                ; Remaining space in temp buffer minus one for 0 byte
        mov     [esp + 7 * 4], eax              ; return ptr in eax
        mov     esi, [URI]
        mov     edi, eax
        xor     ebx, ebx
        xor     ecx, ecx
  .loop:
        lodsb
        test    al, al
        jz      .done

        mov     cl, al
        and     cl, 0x1f
        mov     bl, al
        shr     bl, 3
        and     bl, not 3
        bt      dword[bits_must_escape + ebx], ecx
        jc      .escape

        stosb
        dec     edx
        jnz     .loop
        jmp     .out_of_space

  .escape:
        sub     edx, 3
        jbe     .out_of_space
        mov     al, '%'
        stosb
        mov     bl, byte[esi-1]
        shr     bl, 4
        mov     al, byte[str_hex + ebx]
        stosb
        mov     bl, byte[esi-1]
        and     bl, 0x0f
        mov     al, byte[str_hex + ebx]
        stosb
        jmp     .loop


  .out_of_space:
        DEBUGF  2, "ERROR: buffer too small!\n"

  .done:
        xor     al, al
        stosb
        sub     edi, [esp + 7 * 4]
        dec     edi
        mov     [esp + 4 * 4], edi

        popa
        DEBUGF  1, "escaped URL: %s\n", eax
        ret

  .error:
        DEBUGF  2, "ERROR: out of RAM!\n"
        popa
        xor     eax, eax
        ret

endp



;;================================================================================================;;
proc HTTP_unescape URI, length ;//////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;?                                                                                                ;;
;;------------------------------------------------------------------------------------------------;;
;> URI = ptr to ASCIIZ URI                                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / ptr to ASCIIZ URI                                                            ;;
;;================================================================================================;;

        DEBUGF  1, "HTTP_unescape: %s\n", [URI]
        pusha

        invoke  mem.alloc, URLMAXLEN            ; FIXME: use length provided by caller
        test    eax, eax
        jz      .error
        mov     edx, URLMAXLEN-1                ; Remaining space in temp buffer minus one for 0 byte
        mov     [esp + 7 * 4], eax              ; return ptr in eax
        mov     esi, [URI]
        mov     edi, eax
  .loop:
        lodsb
        test    al, al
        jz      .done
        cmp     al, '%'
        je      .unescape
        stosb
        dec     edx
        jnz     .loop
        jmp     .out_of_space

  .unescape:
        xor     ebx, ebx
        xor     ecx, ecx
  .unescape_nibble:
        lodsb
        sub     al, '0'
        jb      .fail
        cmp     al, 9
        jbe     .nibble_ok
        sub     al, 'A' - '0' - 10
        jb      .fail
        cmp     al, 15
        jbe     .nibble_ok
        sub     al, 'a' - 'A'
        cmp     al, 15
        ja      .fail
  .nibble_ok:
        shl     bl, 8
        or      bl, al
        dec     ecx
        jc      .unescape_nibble
        mov     al, bl
        stosb
        dec     edx
        jnz     .loop
        jmp     .out_of_space

  .fail:
        DEBUGF  2, "ERROR: invalid URI!\n"
        jmp     .loop

  .out_of_space:
        DEBUGF  2, "ERROR: buffer too small!\n"

  .done:
        xor     al, al
        stosb
        popa
        DEBUGF  1, "unescaped URL: %s\n", eax
        ret

  .error:
        DEBUGF  2, "ERROR: out of RAM!\n"
        popa
        xor     eax, eax
        ret

endp





;;================================================================================================;;
;;////////////////////////////////////////////////////////////////////////////////////////////////;;
;;================================================================================================;;
;! Internal procedures section                                                                    ;;
;;                                                                                                ;;
;; NOTICE: These procedures do not follow stdcall conventions and thus may destroy any register.  ;;
;;================================================================================================;;
;;////////////////////////////////////////////////////////////////////////////////////////////////;;
;;================================================================================================;;




;;=======================================================================================================================;;
proc http_handle_request method_str, has_payload, URL, identifier, flags, add_header, content_type, content_length ;/////;;
;;-----------------------------------------------------------------------------------------------------------------------;;
;? Handles connection, formatting, sending, and cleanup for all HTTP methods.                                            ;;
;;-----------------------------------------------------------------------------------------------------------------------;;
;> has_payload          = flag indicating if the request has a payload                                                   ;;
;> method_str           = pointer to method string (e.g. str_get)                                                        ;;
;> URL                  = pointer to ASCIIZ URL                                                                          ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.                         ;;
;> flags                = Flags indicating how to threat the connection.                                                 ;;
;> add_header           = pointer to additional header parameters (ASCIIZ), or NULL for none.                            ;;
;> content_type         = pointer to ASCIIZ string containing content type                                               ;;
;> content_length       = length of content (in bytes)                                                                   ;;
;;-----------------------------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr                                                                                          ;;
;;=======================================================================================================================;;

locals
        hostname        dd ?
        pageaddr        dd ?
        socketnum       dd ?
        buffer          dd ?
        req_length      dd ?
        opened_new      dd ?
endl
        and     [flags], 0xff00       ; filter out invalid flags
        mov     [buffer], 0
        mov     [opened_new], 0
        
        pusha

        DEBUGF  1, "HTTP %s (%s).\n", [method_str], [URL]

        cmp     [identifier], 0
        jne     @f
        mov     [opened_new], 1

@@:
; Setup Connection
        lea     edx, [flags]
        stdcall http_setup_connection, [URL], [identifier], edx
        test    eax, eax
        jz      .error
        mov     [socketnum], eax
        mov     [hostname], ebx
        mov     [pageaddr], ecx


; Create the HTTP request string
        stdcall http_format_request_string, [method_str], [has_payload], [hostname], [pageaddr], [flags], [add_header], [content_type], [content_length]
        test    eax, eax
        jz      .abort
        mov     [buffer], eax
        mov     [req_length], ecx
        DEBUGF  1, "Request:\n%s", [buffer]


; Send the request and initialize the http_msg structure
        stdcall http_send_and_init, [socketnum], [buffer], [req_length], [identifier], [flags]
        test    eax, eax
        jz      .abort_free_buf
        mov     [buffer], eax
        jmp     .cleanup

  .abort_free_buf:
        invoke  mem.free, [buffer]
        mov     [buffer], 0
        jmp     .abort

  .abort:
        cmp     [opened_new], 0
        jz      .cleanup

; Close the connection if it was opened
        stdcall http_close_socket, [socketnum], [flags]
        jmp     .cleanup

; Free unused memory
  .cleanup:
        invoke  mem.free, [pageaddr]
        invoke  mem.free, [hostname]

        popa
        mov     eax, [buffer]
        ret

  .error:
        DEBUGF  1, "HTTP request error!\n"
        popa
        xor     eax, eax
        ret
endp



;;================================================================================================;;
proc acquire_tls_lock ;///////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Serialises access to the global tls_session_table.                                             ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        mov     eax, 1

  .spin:
        xchg    eax, [tls_lock]
        test    eax, eax
        jz      .locked
        mcall   5, 1                    ; yield 10 ms
        mov     eax, 1
        jmp     .spin

  .locked:
        ret
endp



;;================================================================================================;;
proc release_tls_lock ;///////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Releases the global tls_session_table lock.                                                    ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        mov     dword [tls_lock], 0
        ret
endp



;;================================================================================================;;
proc acquire_url_lock ;///////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Serialises access to the global url_session_table.                                             ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        mov     eax, 1

  .spin:
        xchg    eax, [url_lock]
        test    eax, eax
        jz      .locked
        mcall   5, 1                    ; yield 10 ms
        mov     eax, 1
        jmp     .spin

  .locked:
        ret
endp



;;================================================================================================;;
proc release_url_lock ;///////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Releases the global url_session_table lock.                                                    ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        mov     dword [url_lock], 0
        ret
endp



;;================================================================================================;;
proc tls_map_add socketnum, net_ctx, ssl_ctx, conf_ctx ;//////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Registers a secure socket mapping within the global TLS session table.                         ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number                                                       ;;
;> net_ctx              = pointer to mbedtls_net_context                                          ;;
;> ssl_ctx              = pointer to mbedtls_ssl_context                                          ;;
;> conf_ctx             = pointer to mbedtls_ssl_config                                           ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 1 on success, 0 if table is full                                                         ;;
;;================================================================================================;;

        stdcall acquire_tls_lock

        mov     eax, tls_session_table
        mov     ecx, MAX_TLS_CONNECTIONS

  .loop:
        cmp     dword[eax], 0       ; is this slot empty?
        je      .found
        add     eax, 16             ; advance to next entry
        dec     ecx
        jnz     .loop
        
  .fail:
        stdcall release_tls_lock
        xor     eax, eax            ; table is full
        ret
        
  .found:
        push    ebx
        mov     ebx, [socketnum]
        mov     [eax], ebx
        mov     ebx, [net_ctx]
        mov     [eax+4], ebx
        mov     ebx, [ssl_ctx]
        mov     [eax+8], ebx
        mov     ebx, [conf_ctx]
        mov     [eax+12], ebx
        pop     ebx

        stdcall release_tls_lock

        mov     eax, 1              ; success
        ret
endp



;;================================================================================================;;
proc tls_map_get socketnum ;//////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Retrieves the Mbed TLS contexts associated with a specific socket number.                      ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number to look up                                            ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = net_ctx pointer (0 if not found)                                                         ;;
;< ebx = ssl_ctx pointer                                                                          ;;
;< ecx = conf_ctx pointer                                                                         ;;
;;================================================================================================;;

        stdcall acquire_tls_lock

        mov     edx, tls_session_table
        mov     eax, MAX_TLS_CONNECTIONS

  .loop:
        mov     ecx, [socketnum]
        cmp     [edx], ecx          ; match found?
        je      .found
        add     edx, 16             ; advance to next entry
        dec     eax
        jnz     .loop
        
        stdcall release_tls_lock
        xor     eax, eax            ; socket not found
        ret
        
  .found:
        mov     eax, [edx+4]        ; net_ctx
        mov     ebx, [edx+8]        ; ssl_ctx
        mov     ecx, [edx+12]       ; conf_ctx

        stdcall release_tls_lock
        ret
endp



;;================================================================================================;;
proc tls_map_remove socketnum ;///////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Unregisters and clears a socket mapping entry from the global TLS session table.               ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number to remove                                             ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        stdcall acquire_tls_lock

        mov     eax, tls_session_table
        mov     ecx, MAX_TLS_CONNECTIONS

  .loop:
        mov     edx, [socketnum]
        cmp     [eax], edx          ; target entry found?
        je      .found
        add     eax, 16             ; advance to next entry
        dec     ecx
        jnz     .loop
        jmp     .done               ; socket not found, nothing to remove
        
  .found:
        mov     dword[eax], 0       ; clear the socket number
        mov     dword[eax+4], 0     ; clear the net_ctx pointer
        mov     dword[eax+8], 0     ; clear the ssl_ctx pointer
        mov     dword[eax+12], 0    ; clear the conf_ctx pointer
        
  .done:
        stdcall release_tls_lock
        ret
endp



;;================================================================================================;;
proc url_map_add socketnum, hostname, port ;//////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Records the hostname and port that a socket was opened for.                                    ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number                                                       ;;
;> hostname             = pointer to ASCIIZ hostname                                              ;;
;> port                 = port number in host byte order                                          ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 1 on success, 0 if the table is full                                                     ;;
;;================================================================================================;;

        stdcall acquire_url_lock

        mov     edi, url_session_table
        mov     ecx, MAX_URL_CONNECTIONS

  .loop:
        cmp     dword [edi], 0
        je      .found
        mov     eax, [socketnum]
        cmp     [edi], eax
        je      .found              ; overwrite stale entry for this socket
        add     edi, 264
        dec     ecx
        jnz     .loop

; table full
        stdcall release_url_lock
        xor     eax, eax
        ret

  .found:
        mov     edx, edi

        mov     eax, [socketnum]
        mov     [edx], eax

; copy hostname into the table
        lea     edi, [edx + 4]
        mov     esi, [hostname]
        mov     ecx, 255

  .copy_host:
        lodsb
        stosb
        test    al, al
        jz      .copy_done
        dec     ecx
        jnz     .copy_host
        mov     byte [edi], 0

  .copy_done:

        mov     eax, [port]
        mov     [edx + 260], eax

        stdcall release_url_lock
        mov     eax, 1
        ret
endp



;;================================================================================================;;
proc url_map_get socketnum ;//////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Looks up the URL information recorded for a socket.                                            ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number                                                       ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = pointer to entry, or 0 if not found                                                      ;;
;;================================================================================================;;

        stdcall acquire_url_lock

        mov     edx, url_session_table
        mov     ecx, MAX_URL_CONNECTIONS

  .loop:
        mov     eax, [socketnum]
        cmp     [edx], eax
        je      .found
        add     edx, 264
        dec     ecx
        jnz     .loop

        stdcall release_url_lock
        xor     eax, eax
        ret

  .found:
        mov     eax, edx
        stdcall release_url_lock
        ret
endp



;;================================================================================================;;
proc url_map_remove socketnum ;///////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Removes the URL information for a socket.                                                      ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = TCP socket number                                                       ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        push    eax ecx edx
        stdcall acquire_url_lock

        mov     edx, url_session_table
        mov     ecx, MAX_URL_CONNECTIONS

  .loop:
        mov     eax, [socketnum]
        cmp     [edx], eax
        je      .found
        add     edx, 264
        dec     ecx
        jnz     .loop
        jmp     .done

  .found:
; note: the hostname slot is overwritten on the next add so no need to clear it here
        mov     dword [edx], 0
        mov     dword [edx + 260], 0

  .done:
        stdcall release_url_lock
        pop     edx ecx eax
        ret
endp



;;================================================================================================;;
proc http_tls_init ;//////////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Initialize the TLS on first HTTPS request.                                                     ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 1 if TLS is available, 0 otherwise                                                       ;;
;;================================================================================================;;

        stdcall acquire_tls_lock

        cmp     [tls_init_done], 0
        jnz     .already_done

        pusha

        DEBUGF  1, "HTTP library: initializing TLS...\n"

        mov     dword [mbedtls_imports + 4], mbedtls_path

        invoke  dll.load, mbedtls_imports                   ; soft-load mbedtls imports
        test    eax, eax
        jnz     .load_error

        cinvoke mbedtls_init
        test    eax, eax
        jnz     .no_tls

        cinvoke psa_crypto_init
        test    eax, eax
        jnz     .no_tls

; load CA Certificate
        invoke  mem.alloc, CA_MAX_SIZE + 1                  ; allocate buffer for CA certificate
        test    eax, eax
        jz      .no_tls

        mov     [file_info_ca + 16], eax                    ; set destination buffer
        mov     edi, eax

        mcall   70, file_info_ca
        cmp     eax, 0
        je      .ca_read_ok
        cmp     eax, 6                                      ; EOF is also fine
        je      .ca_read_ok

; read failed
        DEBUGF  1, "Error: Failed to read CA certificate file\n"
        invoke  mem.free, edi
        jmp     .no_tls

  .ca_read_ok:
        mov     byte[edi + ebx], 0
        inc     ebx

; allocate and init the global X.509 CA context
        push    ebx edi

        invoke  mem.alloc, sizeof.mbedtls_x509_crt
        test    eax, eax
        jz      .ca_alloc_fail

        mov     [global_cacert], eax
        cinvoke mbedtls_x509_crt_init, [global_cacert]

        pop     edi ebx

        cinvoke mbedtls_x509_crt_parse, [global_cacert], edi, ebx
        cmp     eax, 0
        jl      .ca_parse_fail

        DEBUGF  1, "HTTP library: CA certificate OK\n"

        invoke  mem.free, edi                         ; free the raw text buffer
        mov     [tls_available], 1

        DEBUGF  1, "HTTP library: TLS OK\n"
        popa
        jmp     .finish

  .ca_parse_fail:
        DEBUGF  1, "Error: Failed to parse CA certificate\n"
        cinvoke mbedtls_x509_crt_free, [global_cacert]
        invoke  mem.free, [global_cacert]
        mov     [global_cacert], 0
        invoke  mem.free, edi
        jmp     .no_tls

  .ca_alloc_fail:
        DEBUGF  1, "Error: Failed to allocate memory for CA certificate\n"
        pop     edi
        pop     ebx
        invoke  mem.free, edi
        jmp     .no_tls

  .load_error:
        DEBUGF  1, "Error: failed to load mbedtls imports\n"

  .no_tls:
        DEBUGF  2, "HTTP library: TLS unavailable, running in HTTP-only mode.\n"
        mov     [tls_available], 0
        popa

  .finish:
        mov     [tls_init_done], 1

  .already_done:
        stdcall release_tls_lock

        xor     eax, eax
        cmp     [tls_available], 1
        jne     @f
        mov     eax, 1
  @@:
        ret
endp



;;================================================================================================;;
proc http_setup_connection URL, identifier, flags_ptr ;///////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Parses URL and establishes TCP connection (or reuses existing).                                ;;
;;------------------------------------------------------------------------------------------------;;
;> URL                  = pointer to ASCIIZ URL                                                   ;;
;> identifier           = Identifier of an already open connection, or NULL to create a new one.  ;;
;> flags_ptr            = pointer to flags                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = socketnum (0 on error)                                                                   ;;
;< ebx = hostname ptr (must be freed by caller)                                                   ;;
;< ecx = pageaddr ptr (must be freed by caller)                                                   ;;
;;================================================================================================;;

locals
        hostname        dd 0
        pageaddr        dd 0
        port            dd 0
        is_secure       dd 0
        socketnum       dd 0
        
        ; TLS pointers
        net_ctx         dd 0
        ssl_ctx         dd 0
        conf_ctx        dd 0
endl

; calculate the total size needed for TLS structures
        TOTAL_TLS_SIZE = sizeof.mbedtls_net_context + sizeof.mbedtls_ssl_context + sizeof.mbedtls_ssl_config

; check for HTTPS protocol
        mov     eax, [URL]
        mov     ebx, dword [eax]
        and     ebx, 0xDFDFDFDF           ; convert to uppercase
        cmp     ebx, 'HTTP'
        jne     .parse
        mov     bl, byte [eax+4]
        and     bl, 0xDF                  ; convert to uppercase      
        cmp     bl, 'S'
        jne     .parse
        cmp     byte [eax+5], ':'
        jne     .parse
        cmp     byte [eax+6], '/'
        jne     .parse
        cmp     byte [eax+7], '/'
        jne     .parse

; It's HTTPS
        call    http_tls_init
        test    eax, eax
        jz      .error                 
        
        mov     [is_secure], 1
        mov     eax, [flags_ptr]
        or      dword [eax], FLAG_HTTPS   ; set the HTTPS flag

  .parse:
        xor     eax, eax
        cmp     [is_secure], 1
        je      @f
        cmp     [proxyAddr], 0
        je      @f
        mov     eax, 1
  @@:
        mov     [use_proxy], eax

; split the URL into hostname and pageaddr
        stdcall parse_url, [URL]
        test    eax, eax
        jz      .error
        mov     [hostname], eax
        mov     [pageaddr], ebx

        test    ecx, ecx
        jnz     @f
        mov     ecx, 80
        cmp     [is_secure], 1             
        jne     @f
        mov     ecx, 443            ; default HTTPS port         
  @@:   
        mov     [port], ecx

        DEBUGF  1, "hostname: %s\n", [hostname]
        DEBUGF  1, "pageaddr: %s\n", [pageaddr]
        DEBUGF  1, "port: %u\n", [port]

; check if we can reuse an open connection
        mov     eax, [identifier]
        test    eax, eax
        jz      .open_new
        test    [eax + http_msg.flags], FLAG_CONNECTED
        jz      .error

; check if the connection is for the same protocol
        mov     ebx, [eax + http_msg.flags]
        and     ebx, FLAG_HTTPS
        mov     ecx, [is_secure]
        shl     ecx, 6
        cmp     ebx, ecx
        jne     .reuse_scheme_mismatch

; look up what URL the socket was opened for
        mov     ebx, [eax + http_msg.socket]
        stdcall url_map_get, ebx
        test    eax, eax
        jz      .reuse_no_entry

        mov     ebx, eax            ; save pointer to the URL entry

; compare hostname
        lea     edi, [eax + 4]
        mov     esi, [hostname]

  .reuse_cmp_host:
        lodsb
        cmp     al, [edi]
        jne     .reuse_hostname_mismatch
        inc     edi
        test    al, al
        jnz     .reuse_cmp_host

; compare port
        mov     ecx, [port]
        cmp     [ebx + 260], ecx
        jne     .reuse_port_mismatch

; everything checks out
        mov     eax, [identifier]
        mov     eax, [eax + http_msg.socket]
        mov     [socketnum], eax
        jmp     .done

; Connect to the other side
  .open_new:
        stdcall open_connection, [hostname], [port]
        test    eax, eax
        jz      .error
        mov     [socketnum], eax

        stdcall url_map_add, [socketnum], [hostname], [port]
        test    eax, eax
        jz      .url_map_full

; TLS handshake routing
        cmp     [is_secure], 1
        jne     .done
        
; allocate contexts
        invoke  mem.alloc, TOTAL_TLS_SIZE
        test    eax, eax
        jz      .tls_error
        
        mov     [net_ctx], eax
        add     eax, sizeof.mbedtls_net_context
        mov     [ssl_ctx], eax
        add     eax, sizeof.mbedtls_ssl_context
        mov     [conf_ctx], eax

; initialize structures
        cinvoke mbedtls_net_init, [net_ctx]
        cinvoke mbedtls_ssl_init, [ssl_ctx]
        cinvoke mbedtls_ssl_config_init, [conf_ctx]

; setup the network context with the socket number
        mov     eax, [net_ctx]
        mov     ebx, [socketnum]
        mov     [eax], ebx

; setup config
        cinvoke mbedtls_ssl_config_defaults, [conf_ctx], MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT
        test    eax, eax
        jnz     .tls_error

; configure TLS settings
        cinvoke mbedtls_ssl_conf_session_tickets, [conf_ctx], MBEDTLS_SSL_SESSION_TICKETS_DISABLED
        cinvoke mbedtls_ssl_conf_tls13_key_exchange_modes, [conf_ctx], MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL
        cinvoke mbedtls_ssl_conf_authmode, [conf_ctx], MBEDTLS_SSL_VERIFY_REQUIRED
        cinvoke mbedtls_ssl_conf_ca_chain, [conf_ctx], [global_cacert], 0

; setup SSL context
        cinvoke mbedtls_ssl_setup, [ssl_ctx], [conf_ctx]
        test    eax, eax
        jnz     .tls_error

; set hostname for SNI
        cinvoke mbedtls_ssl_set_hostname, [ssl_ctx], [hostname]
        test    eax, eax
        jnz     .tls_error

; set BIO streams
        cinvoke mbedtls_ssl_set_bio, [ssl_ctx], [net_ctx], [mbedtls_net_send], [mbedtls_net_recv], 0

        DEBUGF  1, "HTTP library: Starting TLS handshake...\n"

        mov     edi, 1000           ; set a 10 seconds timeout for the handshake

  .handshake_loop:
        cinvoke mbedtls_ssl_handshake, [ssl_ctx]
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .handshake_yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .handshake_yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        jne     .handshake_check

  .handshake_yield:
        dec     edi
        jz      .tls_error

        mcall   5, 1    ; yield 10ms to prevent tight-polling crash
        jmp     .handshake_loop

  .handshake_check:
        test    eax, eax
        jnz     .tls_error

        DEBUGF  1, "HTTP library: Handshake successful.\n"

; add the TLS connection to the mapping table
        stdcall tls_map_add, [socketnum], [net_ctx], [ssl_ctx], [conf_ctx]
        test    eax, eax
        jz      .tls_not_added

  .done:
        mov     eax, [socketnum]
        mov     ebx, [hostname]
        mov     ecx, [pageaddr]
        ret

  .tls_not_added:
        DEBUGF  1, "failed to add TLS connection for socket %d to mapping table!\n", [socketnum]

  .tls_error:
        DEBUGF  2, "HTTP library: TLS Handshake/Setup failed (Error: %d)\n", eax
        stdcall url_map_remove, [socketnum]
        mcall   close, [socketnum]
        
        cmp     [net_ctx], 0
        je      .error

; Free TLS contexts (order matters)
        cinvoke mbedtls_ssl_free, [ssl_ctx]
        cinvoke mbedtls_ssl_config_free, [conf_ctx]
        invoke  mem.free, [net_ctx]
        jmp     .error

  .url_map_full:
        DEBUGF  2, "HTTP library: URL tracking table full, cannot open new connection\n"
        mcall   close, [socketnum]
        jmp     .error

  
  .reuse_scheme_mismatch:
        DEBUGF  2, "HTTP library: refusing to reuse connection with different scheme\n"
        jmp     .error

  .reuse_hostname_mismatch:
        DEBUGF  2, "HTTP library: refusing to reuse connection with different hostname\n"
        jmp     .error

  .reuse_port_mismatch:
        DEBUGF  2, "HTTP library: refusing to reuse connection with different port\n"
        jmp     .error

  .reuse_no_entry:
        DEBUGF  2, "HTTP library: refusing to reuse socket %u with no URL entry\n", ebx
        jmp     .error

  .error:
        cmp     [hostname], 0
        je      @f
        invoke  mem.free, [hostname]
        invoke  mem.free, [pageaddr]
  @@:
        xor     eax, eax
        ret
endp



;;================================================================================================================================;;
proc http_format_request_string method_str, has_payload, hostname, pageaddr, flags, add_header, content_type, content_length ;////;;
;;--------------------------------------------------------------------------------------------------------------------------------;;
;? Allocates memory and sequentially builds the raw HTTP request string, handling all proxy rules.                                ;;
;;--------------------------------------------------------------------------------------------------------------------------------;;
;> method_str                 = pointer to method string (ASCIIZ)                                                                 ;;
;> has_payload                = flag indicating if the request has a payload                                                      ;;
;> hostname                   = pointer to hostname string (ASCIIZ)                                                               ;;
;> pageaddr                   = pointer to page address string (ASCIIZ)                                                           ;;
;> flags                      = Flags indicating how to threat the connection.                                                    ;;
;> add_header                 = pointer to additional header parameters (ASCIIZ), or NULL for none.                               ;;
;> content_type               = pointer to ASCIIZ string containing content type                                                  ;;
;> content_length             = length of content (in bytes)                                                                      ;;
;;--------------------------------------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / ptr to allocated buffer containing request string                                                            ;;
;< ecx = calculated length of the HTTP request string                                                                             ;;
;;================================================================================================================================;;

        invoke  mem.alloc, [buffersize]
        test    eax, eax
        jz      .error
        
        push    eax             ; save the buffer pointer
        push    edi esi 
        mov     edi, eax
        
; Write Method
        mov     esi, [method_str]
        copy_till_zero

; If we are using a proxy, send complete URL, otherwise send only page address.
        cmp     [use_proxy], 0
        je      .no_proxy
        mov     esi, str_http           ; prepend 'http://'
        copy_till_zero
        mov     esi, [hostname]
        copy_till_zero
  .no_proxy:
        mov     esi, [pageaddr]
        copy_till_zero

; Write Protocol and Host header
        mov     esi, str_http11
        mov     ecx, str_http11.length
        rep     movsb

        mov     esi, [hostname]
        copy_till_zero

; Write Payload headers
        cmp     [has_payload], 0
        je      .proxy_auth

        mov     esi, str_post_cl
        mov     ecx, str_post_cl.length
        rep     movsb

        mov     eax, [content_length]
        call    eax_ascii_dec

        mov     esi, str_post_ct
        mov     ecx, str_post_ct.length
        rep     movsb

        mov     esi, [content_type]
        copy_till_zero

; Write Proxy Authentication (if required)
  .proxy_auth:
        cmp     [use_proxy], 0
        je      .custom_headers
        cmp     byte[proxyUser], 0
        je      .custom_headers
        call    append_proxy_auth_header

; Write Custom User Headers
  .custom_headers:
        mov     ax, 0x0a0d
        stosw

        mov     esi, [add_header]
        test    esi, esi
        jz      .connection_close
        copy_till_zero

; Write Connection State & Terminate
  .connection_close:
        mov     esi, str_close
        mov     ecx, str_close.length
        test    [flags], FLAG_KEEPALIVE
        jz      @f
        mov     esi, str_keep
        mov     ecx, str_keep.length
  @@:
        rep     movsb

        mov     byte[edi], 0
        
        mov     ecx, edi
        
        pop     esi edi
        pop     eax             ; restore the buffer pointer
        
        sub     ecx, eax        ; end address - start address
        ret

  .error:
        xor     eax, eax
        ret
endp



;;================================================================================================;;
proc http_send_and_init socketnum, buffer, req_length, identifier, flags ;////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Transmits the buffer, frees old structures, and initializes the tracking http_msg.             ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum            = Active TCP socket number                                                ;;
;> buffer               = ptr to allocated and formatted HTTP request string                      ;;
;> req_length           = length of the HTTP request string to send                               ;;
;> identifier           = pointer to existing http_msg struct, or 0 to open new connection        ;;
;> flags                = Connection flags                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / buffer ptr (Identifier)                                                      ;;
;;================================================================================================;;

        push    ebx ecx edx esi edi
        
        mov     esi, [req_length]
        mov     edi, [buffer]
        
; Send the request
        test    [flags], FLAG_HTTPS
        jnz     .https_send

        mcall   send, [socketnum], edi, esi, 0
        test    eax, eax
        jz      .error
        jmp     .done

  .https_send:
        stdcall tls_map_get, [socketnum]        ; get the TLS contexts for this socket
        test    eax, eax
        jz      .error
        mov     edx, 1000                       ; 10 second timeout counter

  .tls_write_loop:
        push    edx
        cinvoke mbedtls_ssl_write, ebx, edi, esi
        pop     edx
        
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .yield
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .yield
        
        cmp     eax, 0
        jle     .error

        mov     edx, 1000       ; reset timeout counter on successful write
        add     edi, eax        ; advance the buffer pointer
        sub     esi, eax        ; decrease the remaining length
        jz      .done
        jmp     .tls_write_loop

  .yield:
        dec     edx
        jz      .error

        push    ebx             ; ssl_ctx: mcall sets ebx
        mcall   5, 1            ; yield 10ms
        pop     ebx
        jmp     .tls_write_loop


; Handle old identifier memory
  .done:
        cmp     [identifier], 0
        je      .new_connection
        invoke  mem.free, [buffer]
        mov     eax, [identifier]
        mov     [buffer], eax

; Free the old content buffer
        mov     edx, [eax + http_msg.content_ptr]
        test    edx, edx
        jz      .new_connection
        invoke  mem.free, edx
        mov     eax, [buffer]
        mov     dword [eax + http_msg.content_ptr], 0

  .new_connection:
        HTTP_init_buffer [buffer], [socketnum], [flags]
        
        pop     edi esi edx ecx ebx
        mov     eax, [buffer]   ; return buffer ptr
        ret
        
  .error:
        pop     edi esi edx ecx ebx
        xor     eax, eax
        ret
endp



;;================================================================================================;;
proc http_close_socket socketnum, flags ;/////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Close a socket, tearing down its TLS state if FLAG_HTTPS is set in flags.                      ;;
;;------------------------------------------------------------------------------------------------;;
;> socketnum   = socket to close                                                                  ;;
;> flags       = connection flags (FLAG_HTTPS matters; other bits ignored)                        ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        pusha

; HTTPS?
        test    [flags], FLAG_HTTPS
        jz      .close_socket

; Get the TLS contexts for this socket
        stdcall tls_map_get, [socketnum]
        test    eax, eax
        jz      .close_socket

; Free the TLS contexts
        push    eax ecx

        cinvoke mbedtls_ssl_close_notify, ebx
        cinvoke mbedtls_ssl_free, ebx

        pop     ecx
        cinvoke mbedtls_ssl_config_free, ecx

        pop     eax
        invoke  mem.free, eax

; Remove the TLS mapping for this socket
        stdcall tls_map_remove, [socketnum]

  .close_socket:
        stdcall url_map_remove, [socketnum]
        mcall   close, [socketnum]

        popa
        ret
endp



;;================================================================================================;;
proc http_close_connection identifier ;///////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Close the socket and, if it's an HTTPS connection, terminate the TLS session.                  ;;
;;------------------------------------------------------------------------------------------------;;
;> identifier   = pointer to http_msg struct                                                      ;;
;;------------------------------------------------------------------------------------------------;;
;< none                                                                                           ;;
;;================================================================================================;;

        pusha
        mov     ebp, [identifier]

; Already closed?
        test    [ebp + http_msg.flags], FLAG_CONNECTED
        jz      .done

        stdcall http_close_socket, [ebp + http_msg.socket], [ebp + http_msg.flags]
        and     [ebp + http_msg.flags], not FLAG_CONNECTED

  .done:
        popa
        ret

endp



;;================================================================================================;;
proc open_connection hostname, port ;/////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Connects to a HTTP server                                                                      ;;
;;------------------------------------------------------------------------------------------------;;
;> hostname     = ptr to ASCIIZ hostname                                                          ;;
;> port         = port (x86 byte order)                                                           ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / socketnum                                                                    ;;
;;================================================================================================;;

locals
        sockaddr        dd ?
        socketnum       dd ?
endl

        cmp     [use_proxy], 0
        je      .no_proxy

        mov     [hostname], proxyAddr

        push    [proxyPort]
        pop     [port]
  .no_proxy:

; Resolve the hostname
        DEBUGF  1, "Resolving hostname\n"
        push    esp     ; reserve stack place
        invoke  getaddrinfo, [hostname], 0, 0, esp
        pop     esi
        test    eax, eax
        jnz     .error1

; getaddrinfo returns addrinfo struct, make the pointer to sockaddr struct
        push    esi     ; for freeaddrinfo
        mov     esi, [esi + addrinfo.ai_addr]
        mov     [sockaddr], esi
        mov     eax, [esi + sockaddr_in.sin_addr]
        test    eax, eax
        jz      .error2

        DEBUGF  1, "Server ip=%u.%u.%u.%u\n", \
        [esi + sockaddr_in.sin_addr]:1, [esi + sockaddr_in.sin_addr + 1]:1, \
        [esi + sockaddr_in.sin_addr + 2]:1, [esi + sockaddr_in.sin_addr + 3]:1

        mov     [esi + sockaddr_in.sin_family], AF_INET4
        mov     eax, [port]
        xchg    al, ah
        mov     [esi + sockaddr_in.sin_port], ax

; Open a new TCP socket
        mcall   socket, AF_INET4, SOCK_STREAM, 0
        cmp     eax, -1
        je      .error3
        mov     [socketnum], eax
        DEBUGF  1, "Socket: 0x%x\n", eax

; Connect to the server
        mcall   connect, [socketnum], [sockaddr], 18
        test    eax, eax
        jnz     .error4
        DEBUGF  1, "Socket is now connected.\n"

        invoke  freeaddrinfo            ; Free allocated memory
        mov     eax, [socketnum]
        ret

  .error4:
        mcall   close, [socketnum]
  .error3:
        DEBUGF  2, "Could not connect to the remote server\n"
        invoke  freeaddrinfo            ; Free allocated memory
        xor     eax, eax
        ret

  .error2:
        DEBUGF  2, "Resolving hostname failed\n"
        invoke  freeaddrinfo            ; Free allocated memory
        xor     eax, eax
        ret

  .error1:
        DEBUGF  2, "Contacting DNS server failed with EAI code: %x\n", eax
        xor     eax, eax
        ret

endp


;;================================================================================================;;
proc parse_url URL ;//////////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Split a given URL into hostname and pageaddr                                                   ;;
;;------------------------------------------------------------------------------------------------;;
;> URL = ptr to ASCIIZ URL                                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;< eax = 0 (error) / ptr to ASCIIZ hostname                                                       ;;
;< ebx = ptr to ASCIIZ pageaddr                                                                   ;;
;< ecx = port number                                                                              ;;
;;================================================================================================;;

locals
        urlsize         dd ?
        hostname        dd ?
        pageaddr        dd ?
        port            dd ?
endl

        DEBUGF  1, "parsing URL: %s\n", [URL]

; remove any leading protocol text
        mov     edi, [URL]
        mov     ecx, URLMAXLEN
        mov     ax, '//'
  .loop1:
        cmp     byte[edi], 0            ; end of URL?
        je      .url_ok                 ; yep, so not found
        cmp     [edi], ax
        je      .skip_proto
        inc     edi
        dec     ecx
        jnz     .loop1
        jmp     .invalid

  .skip_proto:
        inc     edi                     ; skip the two '/'
        inc     edi
        mov     [URL], edi              ; update pointer so it skips protocol

; Find the trailing 0 byte
        xor     al, al
        repne   scasb
        jne     .invalid                ; ecx reached 0 before we reached end of string

  .url_ok:
        sub     edi, [URL]              ; calculate total length of URL
        mov     [urlsize], edi

; now look for page delimiter - it's a '/' character
        mov     ecx, edi                ; URL length
        mov     edi, [URL]
        mov     al, '/'
        repne   scasb
        jne     @f
        dec     edi                     ; return one char, '/' must be part of the pageaddr
        inc     ecx                     ;
  @@:
        push    ecx edi                 ; remember the pointer and length of pageaddr


; Create new buffer and put hostname in it.
        mov     ecx, edi
        sub     ecx, [URL]
        inc     ecx                     ; we will add a 0 byte at the end
        invoke  mem.alloc, ecx
        or      eax, eax
        jz      .no_mem

        mov     [hostname], eax         ; copy hostname to buffer
        mov     edi, eax
        mov     esi, [URL]
        dec     ecx
        rep     movsb
        xor     al, al
        stosb

; Check if user provided a port, and convert it if so.
        mov     esi, [hostname]
        mov     [port], 0               ; 0 = unspecified; caller picks a default
  .portloop:
        lodsb
        test    al, al
        jz      .no_port
        cmp     al, ':'
        jne     .portloop

        push    esi
        call    ascii_dec_ebx
        pop     edi
        cmp     byte[esi-1], 0
        jne     .invalid
        cmp     [use_proxy], 0          ; remove port number from hostname
        jne     @f                      ; unless when we are using proxy
        mov     byte[edi-1], 0
  @@:
        test    ebx, ebx
        je      .invalid
        cmp     ebx, 0xffff
        ja      .invalid
        mov     [port], ebx
  .no_port:


; Did user provide a pageaddr?
        mov     [pageaddr], str_slash   ; assume there is no pageaddr
        pop     esi ecx
        test    ecx, ecx
        jz      .no_page

; Create new buffer and put pageaddr into it.
        inc     ecx                     ; we will add a 0 byte at the end
        invoke  mem.alloc, ecx
        or      eax, eax
        jz      .no_mem

        mov     [pageaddr], eax         ; copy pageaddr to buffer
        mov     edi, eax
        dec     ecx
        rep     movsb
        xor     al, al
        stosb

  .no_page:
        mov     eax, [hostname]
        mov     ebx, [pageaddr]
        mov     ecx, [port]

        ret

  .no_mem:
        DEBUGF  2, "Out of memory!\n"
        xor     eax, eax
        ret

  .invalid:
        DEBUGF  2, "Invalid URL!\n"
        xor     eax, eax
        ret

endp





;;================================================================================================;;
proc append_proxy_auth_header ;///////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Appends the proxy authentication header                                                        ;;
;;------------------------------------------------------------------------------------------------;;
;> /                                                                                              ;;
;;------------------------------------------------------------------------------------------------;;
;< /                                                                                              ;;
;;================================================================================================;;
        mov     esi, str_proxy_auth
        mov     ecx, str_proxy_auth.length
        rep     movsb
; base64-encode string <user>:<password>
        mov     esi, proxyUser

apah000:
        lodsb
        test    al, al
        jz      apah001
        call    encode_base64_byte
        jmp     apah000

apah001:
        mov     al, ':'
        call    encode_base64_byte
        mov     esi, proxyPassword

apah002:
        lodsb
        test    al, al
        jz      apah003
        call    encode_base64_byte
        jmp     apah002

apah003:
        call    encode_base64_final
        ret

encode_base64_byte:
        inc     ecx
        shl     edx, 8
        mov     dl, al
        cmp     ecx, 3
        je      ebb001
        ret

ebb001:
        shl     edx, 8
        inc     ecx

ebb002:
        rol     edx, 6
        xor     eax, eax
        xchg    al, dl
        mov     al, [base64_table+eax]
        stosb
        loop    ebb002
        ret

encode_base64_final:
        mov     al, 0
        test    ecx, ecx
        jz      ebf000
        call    encode_base64_byte
        test    ecx, ecx
        jz      ebf001
        call    encode_base64_byte
        mov     byte [edi-2], '='

ebf001:
        mov     byte [edi-1], '='

ebf000:
        ret

endp


;;================================================================================================;;
proc eax_ascii_dec ;//////////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Convert eax to ASCII decimal number                                                            ;;
;;------------------------------------------------------------------------------------------------;;
;> eax = number                                                                                   ;;
;> edi = ptr where to write ASCII decimal number                                                  ;;
;;------------------------------------------------------------------------------------------------;;
;< /                                                                                              ;;
;;================================================================================================;;

        push    -'0'
        mov     ecx, 10
  .loop:
        xor     edx, edx
        div     ecx
        push    edx
        test    eax, eax
        jnz     .loop

  .loop2:
        pop     eax
        add     al, '0'
        jz      .done
        stosb
        jmp     .loop2
  .done:

        ret

endp


;;================================================================================================;;
proc ascii_dec_ebx ;//////////////////////////////////////////////////////////////////////////////;;
;;------------------------------------------------------------------------------------------------;;
;? Convert ASCII decimal number to ebx                                                            ;;
;;------------------------------------------------------------------------------------------------;;
;> esi = ptr where to read ASCII decimal number                                                   ;;
;;------------------------------------------------------------------------------------------------;;
;> ebx = number                                                                                   ;;
;;================================================================================================;;

        xor     eax, eax
        xor     ebx, ebx
  .loop:
        lodsb
        sub     al, '0'
        jb      .done
        cmp     al, 9
        ja      .done
        lea     ebx, [ebx + 4*ebx]
        shl     ebx, 1
        add     ebx, eax
        jmp     .loop
  .done:

        ret

endp


;;================================================================================================;;
;;////////////////////////////////////////////////////////////////////////////////////////////////;;
;;================================================================================================;;
;! Imported functions section                                                                     ;;
;;================================================================================================;;
;;////////////////////////////////////////////////////////////////////////////////////////////////;;
;;================================================================================================;;


align 16
@IMPORT:

library \
        libini, 'libini.obj', \
        network, 'network.obj'

import  libini, \
        ini.get_str, 'ini_get_str', \
        ini.get_int, 'ini_get_int'

import  network,\
        getaddrinfo, 'getaddrinfo',\
        freeaddrinfo,  'freeaddrinfo',\
        inet_ntoa, 'inet_ntoa'

;;===========================================================================;;
;;///////////////////////////////////////////////////////////////////////////;;
;;===========================================================================;;
;! Exported functions section                                                ;;
;;===========================================================================;;
;;///////////////////////////////////////////////////////////////////////////;;
;;===========================================================================;;


HTTP_stop = HTTP_disconnect
HTTP_process = HTTP_receive

align 4
@EXPORT:
export  \
        lib_init                , 'lib_init'            , \
        0x00010001              , 'version'             , \
        HTTP_buffersize_get     , 'buffersize_get'      , \
        HTTP_buffersize_set     , 'buffersize_set'      , \
        HTTP_get                , 'get'                 , \
        HTTP_head               , 'head'                , \
        HTTP_post               , 'post'                , \
        HTTP_find_header_field  , 'find_header_field'   , \
        HTTP_process            , 'process'             , \    ; To be removed
        HTTP_send               , 'send'                , \
        HTTP_receive            , 'receive'             , \
        HTTP_disconnect         , 'disconnect'          , \
        HTTP_free               , 'free'                , \
        HTTP_stop               , 'stop'                , \    ; To be removed
        HTTP_escape             , 'escape'              , \
        HTTP_unescape           , 'unescape'            , \
        HTTP_put                , 'put'                 , \
        HTTP_delete             , 'delete'
;        HTTP_trace              , 'trace'               , \
;        HTTP_connect            , 'connect'             , \



section '.data' data readable writable align 16

inifile         db '/sys/settings/network.ini', 0

sec_proxy:
key_proxy       db 'proxy', 0
key_proxyport   db 'port', 0
key_user        db 'user', 0
key_password    db 'password', 0

sec_https:
key_https       db 'https', 0
key_mbedtls     db 'mbedtls_path', 0
key_capath      db 'ca_path', 0
def_mbedtls     db '/kolibrios/lib/mbedtls.obj', 0
def_capath      db '/kolibrios/certs/cacert.pem', 0

str_http11      db ' HTTP/1.1', 13, 10, 'Host: '
  .length       = $ - str_http11
str_post_cl     db 13, 10, 'Content-Length: '
  .length       = $ - str_post_cl
str_post_ct     db 13, 10, 'Content-Type: '
  .length       = $ - str_post_ct
str_proxy_auth  db 13, 10, 'Proxy-Authorization: Basic '
  .length       = $ - str_proxy_auth
str_close       db 'User-Agent: KolibriOS libHTTP/1.1', 13, 10, 'Connection: close', 13, 10, 13, 10
  .length       = $ - str_close
str_keep        db 'User-Agent: KolibriOS libHTTP/1.1', 13, 10, 'Connection: keep-alive', 13, 10, 13, 10
  .length       = $ - str_keep

str_http        db 'http://', 0

base64_table    db 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz'
                db '0123456789+/'

str_cl          db 'content-length', 0
str_slash       db '/', 0
str_te          db 'transfer-encoding', 0
str_get         db 'GET ', 0
str_head        db 'HEAD ', 0
str_post        db 'POST ', 0
str_put         db 'PUT ', 0
str_delete      db 'DELETE ', 0

bits_must_escape:
;       bit 31 <========   ========> bit 0      ; bit 0 ===> bit 31
dd      0xffffffff                              ;00-1F
dd      11111100_00000000_10011111_11111111b    ; !"#$%&'()*+,/:;<=>?
dd      01111000_00000000_00000000_00000001b    ;@[\]^
dd      10111000_00000000_00000000_00000001b    ;`{|} DEL
dd      0xffffffff                              ;80-9F
dd      0xffffffff                              ;A0-BF
dd      0xffffffff                              ;C0-DF
dd      0xffffffff                              ;E0-FF

str_hex:
db '0123456789ABCDEF'

buffersize      dd BUFFERSIZE

include_debug_strings

; uninitialized data
mem.alloc       dd ?
mem.free        dd ?
mem.realloc     dd ?
dll.load        dd ?

proxyAddr       rb 256
proxyUser       rb 256
proxyPassword   rb 256
proxyPort       dd ?
use_proxy       dd ?

mbedtls_path    rb 256
ca_path         rb 256



;;===========================================================================;;
;;///////////////////////////////////////////////////////////////////////////;;
;;===========================================================================;;
;! Mbed TLS Imports & Data section                                           ;;
;;===========================================================================;;
;;///////////////////////////////////////////////////////////////////////////;;
;;===========================================================================;;

; -------------------------------------------------------------------------
; Mbed TLS Imports
; -------------------------------------------------------------------------
align 4
mbedtls_imports:
library lib_mbedtls, '/kolibrios/lib/mbedtls.obj'           ; overridden at runtimeby network.ini setting
import  lib_mbedtls,                                                                            \
        mbedtls_init,                              'mbedtls_init',                              \
        psa_crypto_init,                           'psa_crypto_init',                           \
        mbedtls_x509_crt_init,                     'mbedtls_x509_crt_init',                     \
        mbedtls_x509_crt_parse,                    'mbedtls_x509_crt_parse',                    \
        mbedtls_x509_crt_free,                     'mbedtls_x509_crt_free',                     \
        mbedtls_net_init,                          'mbedtls_net_init',                          \
        mbedtls_net_recv,                          'mbedtls_net_recv',                          \
        mbedtls_net_send,                          'mbedtls_net_send',                          \
        mbedtls_ssl_close_notify,                  'mbedtls_ssl_close_notify',                  \
        mbedtls_ssl_init,                          'mbedtls_ssl_init',                          \
        mbedtls_ssl_config_free,                   'mbedtls_ssl_config_free',                   \
        mbedtls_ssl_config_init,                   'mbedtls_ssl_config_init',                   \
        mbedtls_ssl_config_defaults,               'mbedtls_ssl_config_defaults',               \
        mbedtls_ssl_conf_authmode,                 'mbedtls_ssl_conf_authmode',                 \
        mbedtls_ssl_conf_ca_chain,                 'mbedtls_ssl_conf_ca_chain',                 \
        mbedtls_ssl_conf_session_tickets,          'mbedtls_ssl_conf_session_tickets',          \
        mbedtls_ssl_conf_tls13_key_exchange_modes, 'mbedtls_ssl_conf_tls13_key_exchange_modes', \
        mbedtls_ssl_free,                          'mbedtls_ssl_free',                          \
        mbedtls_ssl_handshake,                     'mbedtls_ssl_handshake',                     \
        mbedtls_ssl_read,                          'mbedtls_ssl_read',                          \
        mbedtls_ssl_set_bio,                       'mbedtls_ssl_set_bio',                       \
        mbedtls_ssl_set_hostname,                  'mbedtls_ssl_set_hostname',                  \
        mbedtls_ssl_setup,                         'mbedtls_ssl_setup',                         \
        mbedtls_ssl_write,                         'mbedtls_ssl_write'


; -------------------------------------------------------------------------
; Mbed TLS Data
; -------------------------------------------------------------------------

; TLS Global Data
tls_available   dd 0
global_cacert   dd 0
tls_lock        dd 0
tls_init_done   dd 0
url_lock        dd 0

CA_MAX_SIZE     = 512 * 1024

file_info_ca:
        dd 0                    ; subfunction 0: read file
        dd 0, 0                 ; offset
        dd CA_MAX_SIZE          ; bytes to read max
        dd 0                    ; destination buffer
        db 0                    ; flags
        dd ca_path

; -------------------------------------------------------------------------
; TLS Connection Tracking Table
; -------------------------------------------------------------------------
align 4
MAX_TLS_CONNECTIONS = 32

; each entry is 16 bytes: [socketnum] [net_ctx_ptr] [ssl_ctx_ptr] [conf_ctx_ptr]
tls_session_table   rd MAX_TLS_CONNECTIONS * 4


; -------------------------------------------------------------------------
; URL Connection Tracking Table
; -------------------------------------------------------------------------
; Tracks the (hostname, port) each open socket was opened for, so that a
; reused connection can be validated against the new URL.
;
; entry format: [socketnum] [hostname] [port]
align 4
MAX_URL_CONNECTIONS = 64
url_session_table   rb MAX_URL_CONNECTIONS * 264
