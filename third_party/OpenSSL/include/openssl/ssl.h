/* Vendored subset of the TLS client interface used by the Online module; not a full header. */
#ifndef ATH_THIRD_PARTY_OPENSSL_SSL_H
#define ATH_THIRD_PARTY_OPENSSL_SSL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;
typedef struct ssl_method_st SSL_METHOD;

#define TLS1_2_VERSION 0x0303
#define TLS1_3_VERSION 0x0304

#define SSL_ERROR_NONE 0
#define SSL_ERROR_SSL 1
#define SSL_ERROR_WANT_READ 2
#define SSL_ERROR_WANT_WRITE 3
#define SSL_ERROR_SYSCALL 5
#define SSL_ERROR_ZERO_RETURN 6

#define SSL_VERIFY_NONE 0x00
#define SSL_VERIFY_PEER 0x01
#define SSL_VERIFY_FAIL_IF_NO_PEER_CERT 0x02

#define SSL_CTRL_SET_MIN_PROTO_VERSION 123
#define SSL_CTRL_SET_MAX_PROTO_VERSION 124
#define SSL_CTRL_SET_TLSEXT_HOSTNAME 55

#define TLSEXT_NAMETYPE_host_name 0

const SSL_METHOD* TLS_client_method(void);

SSL_CTX* SSL_CTX_new(const SSL_METHOD* Method);
void SSL_CTX_free(SSL_CTX* Ctx);
long SSL_CTX_ctrl(SSL_CTX* Ctx, int Cmd, long Larg, void* Parg);
void SSL_CTX_set_verify(SSL_CTX* Ctx, int Mode, int (*Callback)(int, void*));
int SSL_CTX_load_verify_locations(SSL_CTX* Ctx, const char* CaFile, const char* CaPath);
int SSL_CTX_set_cipher_list(SSL_CTX* Ctx, const char* Str);

SSL* SSL_new(SSL_CTX* Ctx);
void SSL_free(SSL* Ssl);
int SSL_set_fd(SSL* Ssl, int Fd);
long SSL_ctrl(SSL* Ssl, int Cmd, long Larg, void* Parg);

int SSL_connect(SSL* Ssl);
int SSL_read(SSL* Ssl, void* Buf, int Num);
int SSL_write(SSL* Ssl, const void* Buf, int Num);
int SSL_shutdown(SSL* Ssl);
int SSL_get_error(const SSL* Ssl, int Ret);
long SSL_get_verify_result(const SSL* Ssl);
const char* SSL_get_version(const SSL* Ssl);

#define SSL_CTX_set_min_proto_version(Ctx, Version) SSL_CTX_ctrl(Ctx, SSL_CTRL_SET_MIN_PROTO_VERSION, Version, NULL)
#define SSL_CTX_set_max_proto_version(Ctx, Version) SSL_CTX_ctrl(Ctx, SSL_CTRL_SET_MAX_PROTO_VERSION, Version, NULL)
#define SSL_set_tlsext_host_name(Ssl, Name) SSL_ctrl(Ssl, SSL_CTRL_SET_TLSEXT_HOSTNAME, TLSEXT_NAMETYPE_host_name, (void*)(Name))

#ifdef __cplusplus
}
#endif

#endif
