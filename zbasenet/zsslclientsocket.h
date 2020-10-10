#ifndef ZSSLCLIENTSOCKET_H
#define ZSSLCLIENTSOCKET_H

#include <zbasenet/zclientsocket.h>
//#include <zbasenet/zsslsocket.h>
#include <zbasenet/zsslbase.h>
/**
 * @brief The ZSSLClientSocket class This object is used by a remote client to initiate and manage a SSL connection with a SSL server
 *
 *  usage :
 *      SSLclientSetup()
 *      SSLclientConnect()
 */
class ZSSLClientSocket : public ZSSLBase, protected ZClientSocket
{
public:
/*    ~ZSSLClientSocket(void) {if (X509_Certificate!=nullptr)
                                        X509_free(X509_Certificate);
                            X509_Certificate=nullptr;}
*/
    using ZClientSocket::zclose;
    using ZClientSocket::zshutdown;
    using ZSSLBase::zread;
    using ZSSLBase::zwrite;

    ZStatus SSLclientSetup(utfdescString &pAddress,
                           utfdescString& pPort,
                           int pFamily=AF_UNSPEC,
                           bool pNonBlocking=false,
                           const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                           const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);



    ZStatus SSLclientSetup(const char* pAddress,
                           const char* pPort,
                           int pFamily=AF_UNSPEC,
                           bool pNonBlocking=false,
                           const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                           const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__)
    {

        utfdescString wAddress;
        utfdescString wPort;
        wAddress=(const utf8_t*)pAddress;
        wPort=(const utf8_t*)pPort;
        return SSLclientSetup(
                        wAddress,
                        wPort,
                        pFamily,
                        pNonBlocking,
                        pReadTimeout,
                        pWriteTimeout);


    }


    ZStatus SSLclientConnect(ZDataBuffer &pUsername,
                             ZDataBuffer &pPassword,
                             const char *pPeerCertificate=nullptr,
                             const SSLFileFormat_type pFormat=SFF_PEM);
    ZStatus clientConnect(ZDataBuffer &pUsername,
                          ZDataBuffer &pPassword,
                          const char*pPeerCertificate=nullptr,
                          const SSLFileFormat_type pFormat=SFF_PEM)
                    {return SSLclientConnect(pUsername,pPassword,pPeerCertificate,pFormat);}
#ifdef __USE_LDAP__
    ZStatus SSLclientConnectLDAP( ZDataBuffer &pUsername, ZDataBuffer &pPassword);
    ZStatus clientConnectLDAP(ZDataBuffer &pUsername, ZDataBuffer &pPassword) {return SSLclientConnectLDAP(pUsername,pPassword);}
#endif // __USE_LDAP__


    ZStatus zclose()
        {
        cleanup_openssl();
        return ZSocket::zclose();
        }
    ZStatus zshutdown()
        {
        cleanup_openssl();
        return ZSocket::zshutdown();
        }
private:
    uriString CertFile;
    uriString KeyFile;
};


#endif // ZSSLCLIENTSOCKET_H
