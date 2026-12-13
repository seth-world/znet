#ifndef ZSSLABSTRACT_H
#define ZSSLABSTRACT_H

#include <config/zconfig_network.h>

#include <openssl/ssl.h>
#include <openssl/err.h>

#include "ztoolset/uristring.h"

#include "zbasenet/zsocket.h"
#include "zbasenet/zsslfunctions.h"




#define _CERTFILE_DEFAULT_NAME_ "cert.pem"
#define __PASSWORD__      "zbasesystem"

extern bool SSLLibraries_initialized;

//#include <zbasenet/zsslsocket.h>

namespace zbs {


/**
 * @brief The ZSSLAbstract class contains all data and routines for SSL support.
 *  Socket is managed within ZSocket class family.
 * It has to be added to a ZSocket (and derived) class.
 */
class ZSSLAbstract
{
public:
    ZSSLAbstract();
    ~ZSSLAbstract(void) {cleanup_openssl();}

    void SSL_init(void);
    void cleanup_openssl(void);

    ZStatus createClientContext(void);

    ZStatus createTLSClientContext(void);

    ZStatus createServerContext(void);

    void printCertificate (X509 *pCertificate,FILE* pOutput=stdout) {ZSSL_printCertificate(pCertificate,pOutput); return;}
    ZStatus getPeerCertificate (X509 *&X509_Certificate) ;
    ZStatus printSSLServerInformation(FILE*wOutput=stdout);
    ZStatus verifyPeerCertificate(const char* pCertificatePath,const SSLFileFormat_type pFormat=SFF_PEM);

    utf8VaryingString getSSLServerInformation();

    ZStatus verifyCertPublicKey  (X509* pCertificate, const char *pCertFile, const char *pCertDir=nullptr);

//    ZStatus initHandShake(const int pSocketId);
    ZStatus initClientHandShake(ZSocket *pSocket);
    ZStatus initServerHandShake(const int pSocketId);

    ZStatus _SSLread (void *pBuf,const ssize_t pSizeToRead,ssize_t &pSizeRead);
    ZStatus _SSLwrite (const void *pBuf, const ssize_t pSizeToWrite, ssize_t &pSizeWritten);

    /** @brief ZSocket::zread simple read of the socket in pBuffer  */
    ZStatus zread (ZDataBuffer &pBuffer,size_t pSizeToRead);
    /** @brief ZSocket::zread simple read of the socket in pBuffer  */
    ZStatus zread (utf8VaryingString &pBuffer,size_t pSizeToRead);

    /** @brief ZSocket::zbaseread reads the socket in pBuffer according ZBase protocol  */
    ZStatus zbaseread (ZDataBuffer& pBuffer);
    ZStatus zbaseread (utf8VaryingString& pBuffer);
    /** @brief ZSocket::zbasewrite writes pBuffer to the socket according ZBase protocol  */
    ZStatus zbasewrite (const ZDataBuffer&& pBuffer)
    {
      return zbasewrite((const ZDataBuffer&)pBuffer);
    }
    ZStatus zbasewrite (const ZDataBuffer& pBuffer);
    ZStatus zbasewrite (const utf8VaryingString&& pBuffer)
    {
      return zbasewrite((const utf8VaryingString&)pBuffer);
    }
    ZStatus zbasewrite (const utf8VaryingString& pBuffer);
    /** @brief ZSocket::zbasewrite Simple write of pBuffer to the socket. Returned written size is set to pSizeWritten. */
    ZStatus zwrite (const ZDataBuffer& pBuffer, ssize_t & pSizeWritten);
    ZStatus zwrite (const utf8VaryingString& pBuffer, ssize_t & pSizeWritten);

    ZStatus setDefaultCertificatePath (const char *pCertname,const char*pCertPath);

    void ZSSL_set_password(const char* pPassword);
    static int ZSSL_password_callback(char *buf,int size,int rwflag,void *pPassword);


public:
    const SSL_METHOD *Method=nullptr;
    SSL_CTX *Context=nullptr;   // SSL context vs SSL method
    uriString CertPath;
    uriString KeyPath;
    SSL * SSLObject = nullptr; // Contains SSL transaction data

    ZSocket*    Socket=nullptr;       /* Socket SSL refers to : initialized in initClientHandshake */
//    ZSocketPMS* SSL$$SocketPMS=nullptr;  /* pointer on pms block for associated socket : initialized in initClientHandshake */

}; // class ZSSLBase


} // namespace zbs

#ifdef __COMMENT__
// hereafter : not necessary.  Everything is managed either under ZSSLServerSocket (zlisten, zaccept) or ZSSLServerSelect objects
class ZSSLServerBase: public ZSSLAbstract
{
public:
    ZSSLServerBase();
    ~ZSSLServerBase(void) {}
    ZStatus createServerContext(void);
    ZSSLSocketSelect* zSSLaccept (void)
    {
        ZSSLSocketSelect*wSSLClientSocket =
        wSSLClientSocket->Context = this->Context;// from the SSL server context copied

        wSSLClientSocket->SSLObject = SSL_new(wSSLClientSocket->Context); // from the SSL server context copied
        if (SSL_set_fd(wSSLClientSocket->SSLObject, wSSLClientSocket->Fd )<=0)
                {
                ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                       ZS_SSLACCEPT,
                                       Severity_Error,
                                       "Cannot initiate SSL handshaking with client (SSL_set_fd)");
                wSSLClientSocket->zshutdown();
                ZException.Thread_exit_abort();
                 }

        if (SSL_accept(wSSLClientSocket->SSLObject) <= 0) {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_SSLACCEPT,
                                   Severity_Error,
                                   "Cannot initiate SSL handshaking with client (SSL_accept)");
            wSSLClientSocket->zshutdown();
            ZException.Thread_exit_abort();
                }

    }

    ZStatus SSLhandlenewconnection(void);
};
#endif //__COMMENT__
/*
 * no more necessary : ZAuthenticate is templated to get the socket type.
 *
class ZSSLSocketSelect;
typedef ZStatus (*ZSSLAuth_Functor) (ZSSLSocketSelect* pSocket);
typedef ZStatus (*ZSSLClient_Functor)(ZSSLSocketSelect*);

ZStatus ZAuthenticate_baseSSL (ZSSLSocketSelect* pSocket);
#ifdef __USE_LDAP__
ZStatus ZAuthenticate_LDAPSSL (ZSSLSocketSelect* pSocket);
#endif // __USE_LDAP__
*/

#endif // ZSSLABSTRACT_H
