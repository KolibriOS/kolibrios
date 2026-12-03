format elf
use32

section '.text' executable

include '../../../../../proc32.inc'
include '../../../../../macros.inc'
purge section,mov,add,sub

include '../../../../../dll.inc'

public mbedtls_load
public psa_crypto_init
public mbedtls_psa_crypto_free

public mbedtls_net_init
public mbedtls_net_connect
public mbedtls_net_free
public mbedtls_net_recv
public mbedtls_net_send

public mbedtls_ssl_init
public mbedtls_ssl_free
public mbedtls_ssl_config_init
public mbedtls_ssl_config_free
public mbedtls_ssl_config_defaults
public mbedtls_ssl_conf_authmode
public mbedtls_ssl_conf_session_tickets
public mbedtls_ssl_conf_tls13_key_exchange_modes
public mbedtls_ssl_setup
public mbedtls_ssl_set_hostname
public mbedtls_ssl_set_bio
public mbedtls_ssl_handshake
public mbedtls_ssl_write
public mbedtls_ssl_read
public mbedtls_ssl_close_notify
public mbedtls_ssl_conf_verify
public mbedtls_ssl_conf_dbg
public mbedtls_ssl_get_verify_result
public mbedtls_ssl_get_peer_cert
public mbedtls_x509_crt_init
public mbedtls_x509_crt_free
public mbedtls_x509_crt_parse
public mbedtls_x509_crt_info
public mbedtls_x509_crt_verify_info
public mbedtls_x509_time_gmtime
public mbedtls_ssl_conf_ca_chain
public mbedtls_psa_get_random
public mbedtls_strerror
public mbedtls_debug_set_threshold

proc mbedtls_load
        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     error

        ; Initialize mbedtls.obj runtime imports (libc/network trampolines).
        call    [_mbedtls_init]
        test    eax, eax
        jnz     error

        xor eax, eax
        ret

error:
        mov eax, -1
        ret
endp

psa_crypto_init:                                jmp [_psa_crypto_init]
mbedtls_psa_crypto_free:                        jmp [_mbedtls_psa_crypto_free]

mbedtls_net_init:                               jmp [_mbedtls_net_init]
mbedtls_net_connect:                            jmp [_mbedtls_net_connect]
mbedtls_net_free:                               jmp [_mbedtls_net_free]
mbedtls_net_recv:                               jmp [_mbedtls_net_recv]
mbedtls_net_send:                               jmp [_mbedtls_net_send]

mbedtls_ssl_init:                               jmp [_mbedtls_ssl_init]
mbedtls_ssl_free:                               jmp [_mbedtls_ssl_free]
mbedtls_ssl_config_init:                        jmp [_mbedtls_ssl_config_init]
mbedtls_ssl_config_free:                        jmp [_mbedtls_ssl_config_free]
mbedtls_ssl_config_defaults:                    jmp [_mbedtls_ssl_config_defaults]
mbedtls_ssl_conf_authmode:                      jmp [_mbedtls_ssl_conf_authmode]
mbedtls_ssl_conf_session_tickets:               jmp [_mbedtls_ssl_conf_session_tickets]
mbedtls_ssl_conf_tls13_key_exchange_modes:      jmp [_mbedtls_ssl_conf_tls13_key_exchange_modes]
mbedtls_ssl_setup:                              jmp [_mbedtls_ssl_setup]
mbedtls_ssl_set_hostname:                       jmp [_mbedtls_ssl_set_hostname]
mbedtls_ssl_set_bio:                            jmp [_mbedtls_ssl_set_bio]
mbedtls_ssl_handshake:                          jmp [_mbedtls_ssl_handshake]
mbedtls_ssl_write:                              jmp [_mbedtls_ssl_write]
mbedtls_ssl_read:                               jmp [_mbedtls_ssl_read]
mbedtls_ssl_close_notify:                       jmp [_mbedtls_ssl_close_notify]
mbedtls_ssl_conf_verify:                        jmp [_mbedtls_ssl_conf_verify]
mbedtls_ssl_conf_dbg:                           jmp [_mbedtls_ssl_conf_dbg]
mbedtls_ssl_get_verify_result:                  jmp [_mbedtls_ssl_get_verify_result]
mbedtls_ssl_get_peer_cert:                      jmp [_mbedtls_ssl_get_peer_cert]

mbedtls_x509_crt_init:                          jmp [_mbedtls_x509_crt_init]
mbedtls_x509_crt_free:                          jmp [_mbedtls_x509_crt_free]
mbedtls_x509_crt_parse:                         jmp [_mbedtls_x509_crt_parse]
mbedtls_x509_crt_info:                          jmp [_mbedtls_x509_crt_info]
mbedtls_x509_crt_verify_info:                   jmp [_mbedtls_x509_crt_verify_info]
mbedtls_x509_time_gmtime:                       jmp [_mbedtls_x509_time_gmtime]
mbedtls_ssl_conf_ca_chain:                      jmp [_mbedtls_ssl_conf_ca_chain]
mbedtls_psa_get_random:                         jmp [_mbedtls_psa_get_random]
mbedtls_strerror:                               jmp [_mbedtls_strerror]
mbedtls_debug_set_threshold:                    jmp [_mbedtls_debug_set_threshold]

section '.data' writable
@IMPORT:
library mbedtls, '/kolibrios/lib/mbedtls.obj'

import mbedtls, \
        _mbedtls_init,                                  'mbedtls_init',                                 \
        _psa_crypto_init,                               'psa_crypto_init',                              \
        _mbedtls_psa_crypto_free,                       'mbedtls_psa_crypto_free',                      \
        _mbedtls_net_init,                              'mbedtls_net_init',                             \
        _mbedtls_net_connect,                           'mbedtls_net_connect',                          \
        _mbedtls_net_free,                              'mbedtls_net_free',                             \
        _mbedtls_net_recv,                              'mbedtls_net_recv',                             \
        _mbedtls_net_send,                              'mbedtls_net_send',                             \
        _mbedtls_ssl_init,                              'mbedtls_ssl_init',                             \
        _mbedtls_ssl_free,                              'mbedtls_ssl_free',                             \
        _mbedtls_ssl_config_init,                       'mbedtls_ssl_config_init',                      \
        _mbedtls_ssl_config_free,                       'mbedtls_ssl_config_free',                      \
        _mbedtls_ssl_config_defaults,                   'mbedtls_ssl_config_defaults',                  \
        _mbedtls_ssl_conf_authmode,                     'mbedtls_ssl_conf_authmode',                    \
        _mbedtls_ssl_conf_session_tickets,              'mbedtls_ssl_conf_session_tickets',             \
        _mbedtls_ssl_conf_tls13_key_exchange_modes,     'mbedtls_ssl_conf_tls13_key_exchange_modes',    \
        _mbedtls_ssl_setup,                             'mbedtls_ssl_setup',                            \
        _mbedtls_ssl_set_hostname,                      'mbedtls_ssl_set_hostname',                     \
        _mbedtls_ssl_set_bio,                           'mbedtls_ssl_set_bio',                          \
        _mbedtls_ssl_handshake,                         'mbedtls_ssl_handshake',                        \
        _mbedtls_ssl_write,                             'mbedtls_ssl_write',                            \
        _mbedtls_ssl_read,                              'mbedtls_ssl_read',                             \
        _mbedtls_ssl_close_notify,                      'mbedtls_ssl_close_notify',                     \
        _mbedtls_ssl_conf_verify,                       'mbedtls_ssl_conf_verify',                      \
        _mbedtls_ssl_conf_dbg,                          'mbedtls_ssl_conf_dbg',                         \
        _mbedtls_ssl_get_verify_result,                 'mbedtls_ssl_get_verify_result',                \
        _mbedtls_ssl_get_peer_cert,                     'mbedtls_ssl_get_peer_cert',                    \
        _mbedtls_x509_crt_init,                         'mbedtls_x509_crt_init',                        \
        _mbedtls_x509_crt_free,                         'mbedtls_x509_crt_free',                        \
        _mbedtls_x509_crt_parse,                        'mbedtls_x509_crt_parse',                       \
        _mbedtls_x509_crt_info,                         'mbedtls_x509_crt_info',                        \
        _mbedtls_x509_crt_verify_info,                  'mbedtls_x509_crt_verify_info',                 \
        _mbedtls_x509_time_gmtime,                      'mbedtls_x509_time_gmtime',                     \
        _mbedtls_ssl_conf_ca_chain,                     'mbedtls_ssl_conf_ca_chain',                    \
        _mbedtls_psa_get_random,                        'mbedtls_psa_get_random',                       \
        _mbedtls_strerror,                              'mbedtls_strerror',                             \
        _mbedtls_debug_set_threshold,                   'mbedtls_debug_set_threshold'