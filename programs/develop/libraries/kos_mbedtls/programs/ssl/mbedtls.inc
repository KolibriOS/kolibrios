;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                                 ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.         ;;
;; Distributed under terms of the GNU General Public License       ;;
;;                                                                 ;;
;;          GNU GENERAL PUBLIC LICENSE                             ;;
;;             Version 2, June 1991                                ;;
;;                                                                 ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

; -----------------------------------------------------------
; SSL/TLS Constants (from ssl.h)
; -----------------------------------------------------------
MBEDTLS_SSL_IS_CLIENT                           = 0
MBEDTLS_SSL_IS_SERVER                           = 1

MBEDTLS_SSL_TRANSPORT_STREAM                    = 0
MBEDTLS_SSL_TRANSPORT_DATAGRAM                  = 1

MBEDTLS_SSL_PRESET_DEFAULT                      = 0
MBEDTLS_SSL_PRESET_SUITEB                       = 2

; Certificate Verification Modes
MBEDTLS_SSL_VERIFY_NONE                         = 0
MBEDTLS_SSL_VERIFY_OPTIONAL                     = 1
MBEDTLS_SSL_VERIFY_REQUIRED                     = 2
MBEDTLS_SSL_VERIFY_UNSET                        = 3     ; used only for sni_authmode

; TLS 1.3 Configuration
MBEDTLS_SSL_SESSION_TICKETS_DISABLED            = 0
MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL  = 2


; -----------------------------------------------------------
; Network Protocol Constants (from net_sockets.h)
; -----------------------------------------------------------
MBEDTLS_NET_PROTO_TCP                           = 0
MBEDTLS_NET_PROTO_UDP                           = 1


; -----------------------------------------------------------
; Error Codes
; -----------------------------------------------------------
MBEDTLS_ERR_SSL_WANT_WRITE                      = -0x6880
MBEDTLS_ERR_SSL_WANT_READ                       = -0x6900
MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY               = -0x7880
MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET     = -0x7B00

; -----------------------------------------------------------
; Context Structures
; -----------------------------------------------------------

; The underlying network socket context
struct mbedtls_net_context
        fd      dd ?
ends

; SSL Context structure
struct mbedtls_ssl_context
        rb      65536
ends

; SSL Configuration structure
struct mbedtls_ssl_config
        rb      32768
ends

; X.509 Certificate structure
struct mbedtls_x509_crt
        rb      16384
ends