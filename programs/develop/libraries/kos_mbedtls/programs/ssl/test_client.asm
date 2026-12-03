;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                                 ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.         ;;
;; Distributed under terms of the GNU General Public License       ;;
;;                                                                 ;;
;;          GNU GENERAL PUBLIC LICENSE                             ;;
;;             Version 2, June 1991                                ;;
;;                                                                 ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

__DEBUG__ = 1
__DEBUG_LEVEL__ = 1

BUFFER_LENGTH   = 4095
CA_MAX_SIZE     = 512 * 1024
STACK_SIZE      = 0x10000

format binary as ""
use32
        org     0x0

        db      'MENUET01'          ; header
        dd      0x01                ; header version
        dd      START               ; entry point
        dd      IM_END              ; image size
        dd      I_END+STACK_SIZE    ; required memory
        dd      I_END+STACK_SIZE    ; esp
        dd      0                   ; I_Param
        dd      0                   ; I_Path

include '../../../../../macros.inc'
include '../../../../../debug-fdo.inc'
include '../../../../../proc32.inc'
include '../../../../../dll.inc'
include '../../../../../struct.inc'
include 'mbedtls.inc'

START:
        mcall   68, 11                  ; init heap for dynamic memory

; 1. Load mbedtls.obj library
        DEBUGF  1, " . Loading mbedtls.obj library... "

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jz      .dll_ok

        DEBUGF  1, "FAIL (%d)\n", eax
        jmp     exit.no_tls

  .dll_ok:
        DEBUGF  1, "ok\n"

; 2. Invoke mbedtls_init
        DEBUGF  1, " . Initializing mbedTLS... "

        cinvoke mbedtls_init
        test    eax, eax
        jz      .init_ok

        DEBUGF  1, "FAIL (%d)\n", eax
        jmp     exit.no_tls

  .init_ok:
        DEBUGF  1, "ok\n"

; 3. Invoke psa_crypto_init
        DEBUGF  1, " . Initializing PSA Crypto... "

        cinvoke psa_crypto_init
        test    eax, eax
        jz      .psa_ok

        DEBUGF  1, "FAIL (%d)\n", eax
        jmp     exit.no_tls

  .psa_ok:
        DEBUGF  1, "ok\n"

; 4. Initialize Contexts
        DEBUGF  1, " . Allocating network and SSL contexts... "

        cinvoke mbedtls_net_init, server_fd
        cinvoke mbedtls_ssl_init, ssl
        cinvoke mbedtls_ssl_config_init, conf
        cinvoke mbedtls_x509_crt_init, cacert

        DEBUGF  1, "ok\n"

; 5. Read CA Certificate
        DEBUGF  1, " . Loading CACERT.PEM from disk... "

        mcall   70, file_info_ca

        cmp     eax, 0
        je      .read_ok        
        cmp     eax, 6                  ; EOF
        je      .read_ok

        DEBUGF  1, "FAIL (Syscall 70 error: %d)\n", eax
        jmp     exit

  .read_ok:
        DEBUGF  1, "ok (%d bytes)\n", ebx

        mov     byte[ca_buf + ebx], 0   ; null terminate buffer
        inc     ebx                     
        
        DEBUGF  1, "    Parsing X.509 CA chain... "

        cinvoke mbedtls_x509_crt_parse, cacert, ca_buf, ebx
        cmp     eax, 0
        jge     .parse_ok

        DEBUGF  1, "FAIL (Error: %d)\n", eax
        jmp     exit

  .parse_ok:
        DEBUGF  1, "ok\n"

; 6. Connect to Server
        DEBUGF  1, " . Connecting to tcp/%s/%s... ", SERVER_NAME, SERVER_PORT

        cinvoke mbedtls_net_connect, server_fd, SERVER_NAME, SERVER_PORT, MBEDTLS_NET_PROTO_TCP
        test    eax, eax
        jz      .conn_ok

        DEBUGF  1, "FAIL (Error: %d)\n", eax
        jmp     exit

  .conn_ok:
        DEBUGF  1, "ok\n"

; 7. Setup TLS Configuration
        DEBUGF  1, " Configuring SSL/TLS structure... "

        cinvoke mbedtls_ssl_config_defaults, conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT
        test    eax, eax
        jnz     fail.config

        cinvoke mbedtls_ssl_conf_session_tickets, conf, MBEDTLS_SSL_SESSION_TICKETS_DISABLED
        cinvoke mbedtls_ssl_conf_tls13_key_exchange_modes, conf, MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL
        cinvoke mbedtls_ssl_conf_authmode, conf, MBEDTLS_SSL_VERIFY_REQUIRED
        cinvoke mbedtls_ssl_conf_ca_chain, conf, cacert, 0

        cinvoke mbedtls_ssl_setup, ssl, conf
        test    eax, eax
        jnz     fail.setup

        cinvoke mbedtls_ssl_set_hostname, ssl, SERVER_NAME
        test    eax, eax
        jnz     fail.hostname

        cinvoke mbedtls_ssl_set_bio, ssl, server_fd, [mbedtls_net_send], [mbedtls_net_recv], 0
        DEBUGF  1,  "ok\n"

; 8. Perform Handshake
        DEBUGF  1, " Performing SSL/TLS handshake... "
  .handshake_loop:
        cinvoke mbedtls_ssl_handshake, ssl
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .handshake_loop
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .handshake_loop
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .handshake_loop
        test    eax, eax
        jnz     fail.handshake

        DEBUGF  1,  "ok\n"

; 9. Verify Server Certificate
        DEBUGF  1, " Verifying peer X.509 certificate... "

        cinvoke mbedtls_ssl_get_verify_result, ssl
        test    eax, eax
        jz      .verify_ok
        
        DEBUGF  1, "FAIL\n"

        cinvoke mbedtls_x509_crt_verify_info, vrfy_buf, 512, exc_sz, eax
        DEBUGF  1, "%s\n", vrfy_buf
        jmp     verify_done             ; let's continue for testing purposes

  .verify_ok:
        DEBUGF  1,  "ok\n"

verify_done:

; 10. Send HTTP GET Request
        DEBUGF  1, " Transmitting GET request... "
  .write_loop:
        cinvoke mbedtls_ssl_write, ssl, GET_REQUEST, GET_REQUEST_LEN
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .write_loop
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .write_loop
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .write_loop
        cmp     eax, 0
        jl      fail.write

        DEBUGF  1, "ok (%d bytes written)\n\n", eax

; 11. Read HTTP Response
        DEBUGF  1, " Awaiting server response:\n"
        DEBUGF  1, "----------------------------------------\n"
  .read_loop:
        cinvoke mbedtls_ssl_read, ssl, rcv_buf, BUFFER_LENGTH
        cmp     eax, MBEDTLS_ERR_SSL_WANT_READ
        je      .read_loop
        cmp     eax, MBEDTLS_ERR_SSL_WANT_WRITE
        je      .read_loop
        cmp     eax, MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
        je      .read_loop
        cmp     eax, MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY
        je      closed
        cmp     eax, 0
        jl      fail.read
        je      eof

        mov     byte[rcv_buf+eax], 0
        DEBUGF  1, "%s", rcv_buf

        jmp     .read_loop

eof:
        DEBUGF  1, "\n[EOF]\n"
closed:
        DEBUGF  1, "\n----------------------------------------\n"
        DEBUGF  1, " Closing connection... "

        cinvoke mbedtls_ssl_close_notify, ssl

        DEBUGF  1, "ok\n"
        jmp     exit

; -----------------------------------------------------------
; Error Handlers
; -----------------------------------------------------------
fail:
  .read:
        DEBUGF  1, "\n[!] mbedtls_ssl_read failed (%d)\n", eax
        jmp     exit
  .write:
        DEBUGF  1, "\n[!] mbedtls_ssl_write failed (%d)\n", eax
        jmp     exit
  .handshake:
        DEBUGF  1, "FAIL\n[!] mbedtls_ssl_handshake returned %d\n", eax
        jmp     exit
  .hostname:
        DEBUGF  1, "FAIL\n[!] mbedtls_ssl_set_hostname returned %d\n", eax
        jmp     exit
  .setup:
        DEBUGF  1, "FAIL\n[!] mbedtls_ssl_setup returned %d\n", eax
        jmp     exit
  .config:
        DEBUGF  1, "FAIL\n[!] mbedtls_ssl_config_defaults returned %d\n", eax

exit:
        cinvoke mbedtls_net_free, server_fd
        cinvoke mbedtls_x509_crt_free, cacert
        cinvoke mbedtls_ssl_free, ssl
        cinvoke mbedtls_ssl_config_free, conf
        cinvoke mbedtls_psa_crypto_free

  .no_tls:
        DEBUGF  1, "\n[TLS Client] Exiting.\n"
        mcall   -1

; -----------------------------------------------------------
; Initialized Data & Imports
; -----------------------------------------------------------
align   4

file_info_ca:
        dd 0                    ; subfunction 0: read file
        dd 0, 0                 ; offset
        dd CA_MAX_SIZE          ; bytes to read max
        dd ca_buf               ; destination buffer
        db 0                    ; flags/reserved
        dd ca_path              ; pointer to ASCIIZ path

ca_path     db "/sys/network/ca-bundle.pem", 0
exc_sz      db "  ! ", 0
SERVER_PORT db "443", 0
SERVER_NAME db "kolibrios.org", 0

GET_REQUEST db "GET / HTTP/1.1", 13, 10
            db "Host: kolibrios.org", 13, 10
            db "Connection: close", 13, 10, 13, 10
GET_REQUEST_LEN = $ - GET_REQUEST

@IMPORT:
library lib_mbedtls, '/kolibrios/LIB/MBEDTLS.OBJ'

import  lib_mbedtls, \
        mbedtls_init,                              'mbedtls_init',                                      \
        psa_crypto_init,                           'psa_crypto_init',                                   \
        mbedtls_psa_crypto_free,                   'mbedtls_psa_crypto_free',                           \
        mbedtls_x509_crt_free,                     'mbedtls_x509_crt_free',                             \
        mbedtls_x509_crt_init,                     'mbedtls_x509_crt_init',                             \
        mbedtls_x509_crt_parse,                    'mbedtls_x509_crt_parse',                            \
        mbedtls_x509_crt_verify_info,              'mbedtls_x509_crt_verify_info',                      \
        mbedtls_net_connect,                       'mbedtls_net_connect',                               \
        mbedtls_net_free,                          'mbedtls_net_free',                                  \
        mbedtls_net_init,                          'mbedtls_net_init',                                  \
        mbedtls_net_recv,                          'mbedtls_net_recv',                                  \
        mbedtls_net_send,                          'mbedtls_net_send',                                  \
        mbedtls_ssl_close_notify,                  'mbedtls_ssl_close_notify',                          \
        mbedtls_ssl_conf_authmode,                 'mbedtls_ssl_conf_authmode',                         \
        mbedtls_ssl_conf_ca_chain,                 'mbedtls_ssl_conf_ca_chain',                         \
        mbedtls_ssl_config_defaults,               'mbedtls_ssl_config_defaults',                       \
        mbedtls_ssl_config_free,                   'mbedtls_ssl_config_free',                           \
        mbedtls_ssl_config_init,                   'mbedtls_ssl_config_init',                           \
        mbedtls_ssl_conf_session_tickets,          'mbedtls_ssl_conf_session_tickets',                  \
        mbedtls_ssl_conf_tls13_key_exchange_modes, 'mbedtls_ssl_conf_tls13_key_exchange_modes',         \
        mbedtls_ssl_free,                          'mbedtls_ssl_free',                                  \
        mbedtls_ssl_get_verify_result,             'mbedtls_ssl_get_verify_result',                     \
        mbedtls_ssl_handshake,                     'mbedtls_ssl_handshake',                             \
        mbedtls_ssl_init,                          'mbedtls_ssl_init',                                  \
        mbedtls_ssl_read,                          'mbedtls_ssl_read',                                  \
        mbedtls_ssl_set_bio,                       'mbedtls_ssl_set_bio',                               \
        mbedtls_ssl_set_hostname,                  'mbedtls_ssl_set_hostname',                          \
        mbedtls_ssl_setup,                         'mbedtls_ssl_setup',                                 \
        mbedtls_ssl_write,                         'mbedtls_ssl_write'

include_debug_strings

IM_END:

; -----------------------------------------------------------
; Uninitialized Data (BSS)
; -----------------------------------------------------------
server_fd       mbedtls_net_context
rcv_buf         rb BUFFER_LENGTH + 1
ssl             mbedtls_ssl_context
conf            mbedtls_ssl_config
cacert          mbedtls_x509_crt
vrfy_buf        rb 512
ca_buf          rb CA_MAX_SIZE + 1

I_END: