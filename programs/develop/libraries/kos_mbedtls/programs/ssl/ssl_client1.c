/*
 *  SSL client demonstration program
 *
 *  Copyright The Mbed TLS Contributors
 *  SPDX-License-Identifier: Apache-2.0 OR GPL-2.0-or-later
 */

#include "mbedtls/build_info.h"
#include "mbedtls/platform.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl.h"
#include "mbedtls/debug.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mbedtls/x509_crt.h"

#define DEFAULT_SERVER_PORT "443"
#define DEFAULT_SERVER_NAME "localhost"
#define DEFAULT_CA_PATH "/sys/network/ca-bundle.pem"
#define DEFAULT_ENDPOINT "/"
#define MAX_RESPONSE_PRINT 8192
#define ENABLE_MBEDTLS_DEBUG 0

extern int mbedtls_load(void);
extern int psa_crypto_init(void);
extern void mbedtls_psa_crypto_free(void);

static const char *ssl_error_name(int ret)
{
    switch (ret)
    {
    case MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY:
        return "MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY";
    case MBEDTLS_ERR_SSL_CONN_EOF:
        return "MBEDTLS_ERR_SSL_CONN_EOF";
    case MBEDTLS_ERR_SSL_FATAL_ALERT_MESSAGE:
        return "MBEDTLS_ERR_SSL_FATAL_ALERT_MESSAGE";
    case MBEDTLS_ERR_SSL_HANDSHAKE_FAILURE:
        return "MBEDTLS_ERR_SSL_HANDSHAKE_FAILURE";
    case MBEDTLS_ERR_SSL_BAD_PROTOCOL_VERSION:
        return "MBEDTLS_ERR_SSL_BAD_PROTOCOL_VERSION";
    case MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE:
        return "MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE";
    case MBEDTLS_ERR_SSL_UNRECOGNIZED_NAME:
        return "MBEDTLS_ERR_SSL_UNRECOGNIZED_NAME";
    case MBEDTLS_ERR_SSL_WANT_READ:
        return "MBEDTLS_ERR_SSL_WANT_READ";
    case MBEDTLS_ERR_SSL_WANT_WRITE:
        return "MBEDTLS_ERR_SSL_WANT_WRITE";
    case MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET:
        return "MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET";
    default:
        return "UNKNOWN_SSL_ERROR";
    }
}

static void print_ssl_error(const char *stage, int ret)
{
    printf("%s failed: %d (%s)\n", stage, ret, ssl_error_name(ret));

    if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
    {
        printf("Peer closed the TLS session during handshake. This usually means the target port is not TLS, the server rejected SNI/hostname, or the service closed the connection immediately.\n");
    }
}

static void trim_newline(char *s)
{
    size_t len;

    if (s == NULL)
    {
        return;
    }

    len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r'))
    {
        s[len - 1] = '\0';
        len--;
    }
}

static int load_ca_certificate_file(mbedtls_x509_crt *cacert,
                                    const char *path)
{
    FILE *cf;
    unsigned char *ca_buf;
    char absolute_path[256];
    long file_size;
    size_t read_size;
    int ret;

    if (path == NULL || path[0] == '\0' || strcmp(path, "-") == 0) {
        return 0;
    }

    if (path[0] != '/') {
        int n = snprintf(absolute_path, sizeof(absolute_path),
                         "/kolibrios/lib/%s", path);
        if (n < 0 || n >= (int) sizeof(absolute_path)) {
            printf("  ! CA cert path too long: %s\n", path);
            return -1;
        }
        path = absolute_path;
    }

    cf = fopen(path, "rb");
    if (cf == NULL) {
        printf("  ! CA cert file not found: %s\n", path);
        return -1;
    }

    if (fseek(cf, 0, SEEK_END) != 0) {
        fclose(cf);
        printf("  ! CA cert file seek failed: %s\n", path);
        return -1;
    }

    file_size = ftell(cf);
    if (file_size <= 0 || fseek(cf, 0, SEEK_SET) != 0) {
        fclose(cf);
        printf("  ! CA cert file is invalid: %s\n", path);
        return -1;
    }

    ca_buf = (unsigned char *) malloc((size_t) file_size + 1);
    if (ca_buf == NULL) {
        fclose(cf);
        printf(" malloc failed\n");
        return -1;
    }

    read_size = fread(ca_buf, 1, (size_t) file_size, cf);
    fclose(cf);

    if (read_size != (size_t) file_size) {
        free(ca_buf);
        printf("  ! CA cert file read failed: %s\n", path);
        return -1;
    }

    ca_buf[file_size] = '\0';
    ret = mbedtls_x509_crt_parse(cacert, ca_buf, (size_t) file_size + 1);
    free(ca_buf);

    if (ret < 0) {
        printf("  ! CA cert parse failed: %d\n", ret);
        return -1;
    }

    if (ret > 0) {
        printf("  . Loaded CA cert file %s (%d cert(s) skipped)\n", path, ret);
    } else {
        printf("  . Loaded CA cert file %s\n", path);
    }

    return 1;
}

static int read_input_with_default(const char *label,
                                   char *out,
                                   size_t out_size,
                                   const char *default_value)
{
    char line[512];

    if (out == NULL || out_size == 0 || default_value == NULL)
    {
        return -1;
    }

    printf("%s [%s]: ", label, default_value);
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL)
    {
        return -1;
    }

    trim_newline(line);

    if (line[0] == '\0')
    {
        if (snprintf(out, out_size, "%s", default_value) >= (int)out_size)
        {
            return -1;
        }
        return 0;
    }

    if (snprintf(out, out_size, "%s", line) >= (int)out_size)
    {
        return -1;
    }

    return 0;
}

static void my_debug_print(void *ctx, int level, const char *file, int line, const char *str)
{
    (void) ctx;
    printf("%s:%04d: |%d| %s", file, line, level, str);
}

int main(void)
{
    int ret;
    int len;
    int exit_code = 1;
    unsigned char buf[1024];
    char server_name[256];
    char server_port[16];
    char endpoint[256];
    char request[1024];

    mbedtls_net_context server_fd;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_x509_crt cacert;
    int ca_loaded = 0;
    char ca_cert_path[256];

    ret = mbedtls_load();
    if (ret != 0)
    {
        printf("mbedtls_load failed: %d\n", ret);
        return 1;
    }
    ret = psa_crypto_init();
    if (ret != 0)
    {
        printf("psa_crypto_init failed: %d\n", ret);
        return 1;
    }
    mbedtls_net_init(&server_fd);
    mbedtls_ssl_init(&ssl);
    mbedtls_ssl_config_init(&conf);
    mbedtls_x509_crt_init(&cacert);

    if (read_input_with_default("Server", server_name, sizeof(server_name), DEFAULT_SERVER_NAME) != 0)
    {
        printf("Invalid server input\n");
        goto exit;
    }

    if (read_input_with_default("Endpoint", endpoint, sizeof(endpoint), DEFAULT_ENDPOINT) != 0)
    {
        printf("Invalid endpoint input\n");
        goto exit;
    }

    if (endpoint[0] != '/')
    {
        char endpoint_with_slash[sizeof(endpoint)];
        if (snprintf(endpoint_with_slash, sizeof(endpoint_with_slash), "/%s", endpoint) >= (int)sizeof(endpoint_with_slash))
        {
            printf("Endpoint too long\n");
            goto exit;
        }
        snprintf(endpoint, sizeof(endpoint), "%s", endpoint_with_slash);
    }

    if (read_input_with_default("Port", server_port, sizeof(server_port), DEFAULT_SERVER_PORT) != 0)
    {
        printf("Invalid port input\n");
        goto exit;
    }

    if (read_input_with_default("CA cert", ca_cert_path, sizeof(ca_cert_path), DEFAULT_CA_PATH) != 0)
    {
        printf("Invalid CA cert input\n");
        goto exit;
    }

    ret = load_ca_certificate_file(&cacert, ca_cert_path);
    if (ret < 0)
    {
        printf("Failed to load CA certificate file. Aborting.\n");
        exit_code = 1;
        goto exit;
    }

    ca_loaded = (ret > 0);

    if (!ca_loaded)
    {
        printf("\n");
        printf("  !! WARNING: certificate verification is DISABLED.\n");
        printf("\n");
    }

    len = snprintf(request, sizeof(request),
                   "GET %s HTTP/1.1\r\n"
                   "Host: %s\r\n"
                   "Connection: close\r\n"
                   "\r\n",
                   endpoint, server_name);
    if (len <= 0 || len >= (int)sizeof(request))
    {
        printf("Request build failed\n");
        goto exit;
    }

    fflush(stdout);
    ret = mbedtls_net_connect(&server_fd, server_name, server_port, MBEDTLS_NET_PROTO_TCP);
    if (ret != 0)
    {
        printf("mbedtls_net_connect failed (%d)\n", ret);
        goto exit;
    }

    ret = mbedtls_ssl_config_defaults(&conf,
                                      MBEDTLS_SSL_IS_CLIENT,
                                      MBEDTLS_SSL_TRANSPORT_STREAM,
                                      MBEDTLS_SSL_PRESET_DEFAULT);
    if (ret != 0)
    {
        printf("mbedtls_ssl_config_defaults failed: %d\n", ret);
        goto exit;
    }

    mbedtls_ssl_conf_session_tickets(&conf, MBEDTLS_SSL_SESSION_TICKETS_DISABLED);
    mbedtls_ssl_conf_tls13_key_exchange_modes(&conf,
                                              MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL);

#if ENABLE_MBEDTLS_DEBUG
    mbedtls_debug_set_threshold(1);
    mbedtls_ssl_conf_dbg(&conf, my_debug_print, NULL);
#endif

    if (ca_loaded)
    {
        mbedtls_ssl_conf_ca_chain(&conf, &cacert, NULL);
        mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_REQUIRED);
    }
    else
    {
        mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);
    }

    ret = mbedtls_ssl_setup(&ssl, &conf);
    if (ret != 0)
    {
        printf("mbedtls_ssl_setup failed: %d\n", ret);
        goto exit;
    }

    ret = mbedtls_ssl_set_hostname(&ssl, server_name);
    if (ret != 0)
    {
        printf("mbedtls_ssl_set_hostname failed: %d\n", ret);
        goto exit;
    }

    mbedtls_ssl_set_bio(&ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL);

    while ((ret = mbedtls_ssl_handshake(&ssl)) != 0)
    {
        if (ret == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
        {
            continue;
        }

        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            print_ssl_error("mbedtls_ssl_handshake", ret);
            {
                unsigned long vrfy_flags = mbedtls_ssl_get_verify_result(&ssl);
                unsigned char vrfy_info[512];

                if (vrfy_flags != 0) {
                    mbedtls_x509_crt_verify_info(vrfy_info,
                                                 sizeof(vrfy_info),
                                                 "  ! ",
                                                 vrfy_flags);
                    printf("%s\n", vrfy_info);
                }
            }
            goto exit;
        }
    }

    {
        unsigned long vrfy_flags = mbedtls_ssl_get_verify_result(&ssl);
        unsigned char vrfy_info[512];

        if (vrfy_flags != 0) {
            mbedtls_x509_crt_verify_info(vrfy_info,
                                         sizeof(vrfy_info),
                                         "  ! ",
                                         vrfy_flags);
            printf("  . Peer verification flags:\n%s\n", vrfy_info);
        }
    }

    if (ca_loaded)
    {
        printf("Certificate verification enabled.\n");
    }
    else
    {
        printf("Certificate verification disabled.\n");
    }

    while ((ret = mbedtls_ssl_write(&ssl, (const unsigned char*) request, len)) <= 0)
    {
        if (ret == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
        {
            continue;
        }

        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            print_ssl_error("mbedtls_ssl_write", ret);
            goto exit;
        }
    }

    size_t response_printed = 0;
    int response_truncated = 0;
    int saw_response_data = 0;
    int read_failed = 0;

    do
    {
        memset(buf, 0, sizeof(buf));
        ret = mbedtls_ssl_read(&ssl, buf, sizeof(buf) - 1);

        if (ret == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
        {
            continue;
        }

        if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            // On a real client you'd want to keep looping until EOF
            if (ret == MBEDTLS_ERR_SSL_WANT_READ && saw_response_data)
            {
                break;
            }
            continue;
        }

        if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || ret == MBEDTLS_ERR_SSL_CONN_EOF)
        {
            break;
        }

        if (ret < 0)
        {
            print_ssl_error("mbedtls_ssl_read", ret);
            read_failed = 1;
            break;
        }

        if (ret == 0)
        {
            break;
        }

        if (response_printed < MAX_RESPONSE_PRINT)
        {
            size_t remaining = MAX_RESPONSE_PRINT - response_printed;
            size_t chunk = (size_t) ret;
            size_t body_offset = 0;
            const char *headers_end;

            headers_end = strstr((const char *) buf, "\r\n\r\n");
            if (headers_end != NULL)
            {
                chunk = (size_t) (headers_end - (const char *) buf) + 4;
                if (chunk > remaining)
                {
                    chunk = remaining;
                    response_truncated = 1;
                }

                fwrite(buf, 1, chunk, stdout);
                response_printed += chunk;

                body_offset = chunk;
                if (body_offset < (size_t) ret && response_printed < MAX_RESPONSE_PRINT)
                {
                    size_t body_len = (size_t) ret - body_offset;
                    size_t body_remaining = MAX_RESPONSE_PRINT - response_printed;

                    if (body_len > body_remaining)
                    {
                        body_len = body_remaining;
                        response_truncated = 1;
                    }

                    fwrite(buf + body_offset, 1, body_len, stdout);
                    response_printed += body_len;
                }
            }
            else
            {
                if (chunk > remaining)
                {
                    chunk = remaining;
                    response_truncated = 1;
                }

                fwrite(buf, 1, chunk, stdout);
                response_printed += chunk;
            }
        }
        else
        {
            response_truncated = 1;
        }

        if (ret > 0)
        {
            saw_response_data = 1;
        }
    } while (1);

    if (response_truncated)
    {
        printf("\n[response truncated after %zu bytes]\n", response_printed);
    }

    if (read_failed)
    {
        exit_code = 1;
    }
    else
    {
        if (saw_response_data)
        {
            mbedtls_ssl_close_notify(&ssl);
        }
        exit_code = 0;
    }

exit:
    mbedtls_net_free(&server_fd);
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_x509_crt_free(&cacert);
    mbedtls_psa_crypto_free();

    return exit_code;
}
