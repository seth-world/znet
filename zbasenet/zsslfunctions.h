#ifndef ZSSL_FUNCTIONS_H
#define ZSSL_FUNCTIONS_H

#include <openssl/ssl.h>
#include <openssl/opensslv.h>


#include <ztoolset/zerror.h>
#include <ztoolset/zexceptionmin.h>

#ifndef ZSSL_FUNCTIONS_CPP
extern bool SSLLibraries_initialized;
extern ZMutex SSLMtx;
#else
bool SSLLibraries_initialized=false;
ZMutex SSLMtx;
#endif


/**
 * @brief The SSLFileFormat_type enum describes the format with which certificates are encoded
 */
enum SSLFileFormat_type : uint8_t {
    SFF_Nothing = 0,
    SFF_PEM     = 1,        // ascii encode base64
//    SFF_RSA     = 2,
    SFF_ASN1    = 4,        // also called DER format
#if OPENSSL_VERSION_NUMBER >= 0x10100000L
    SFF_NETSCAPE= 5,        // as name describes
    SFF_HTTP    = 6        // as name describes
#endif
};

void ZSSL_init(void);

const char*
decode_SFF(const SSLFileFormat_type pFormat);

int ZSSL_EVP_PKEY_get_type(EVP_PKEY *pkey);

void ZSSL_printCertificate (X509 *pCertificate,FILE* pOutput=stdout);

class utf8VaryingString;

utf8VaryingString ZSSL_displayCertificate (X509 *pCertificate);


void* ZSSL_loadCertStore( const char* wFile, const char *wCertPath );

ZStatus ZSSL_verifyFromFile(const char* pCertFilename, const char* pCAFilename, const SSLFileFormat_type pFormat);

X509 * ZSSL_load_certificate_to_X509(const char *pCertFileName,const  SSLFileFormat_type pFormat);

ZStatus ZSSL_verifyFromMem_X509(X509 *&pCertificate, const char* pCAFilename, const SSLFileFormat_type pFormat=SFF_PEM);
ZStatus ZSSL_verifyFromFile(const char* pCertFilename, const char* pCAFilename, const SSLFileFormat_type pFormat=SFF_PEM);

bool ZSSL_checkCertFromMem(X509_STORE *ctx, X509 *pCertToVerify);

#endif // ZSSL_FUNCTIONS_H
