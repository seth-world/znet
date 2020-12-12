#ifndef ZSSLCLIENTSOCKET_H
#define ZSSLCLIENTSOCKET_H

#include <zbasenet/zclientsocket.h>
//#include <zbasenet/zsslsocket.h>
#include <zbasenet/zsslabstract.h>



/**
 * @brief The ZSSLClientSocket class This object is used by a remote client to initiate
 *  and manage a  SSL connection with a SSL server, ZBase or other.
 *          Uses ZBase protocol only if required using appropriate methods
 *  usage :
 *      SSLclientSetup()
 *      SSLclientConnect()
 */
class ZSSLClientSocket : public ZSSLAbstract, protected ZClientSocket
{
public:
/*    ~ZSSLClientSocket(void) {if (X509_Certificate!=nullptr)
                                        X509_free(X509_Certificate);
                            X509_Certificate=nullptr;}
*/
    ZSSLClientSocket();
    using ZClientSocket::zclose;
    using ZClientSocket::zshutdown;
    using ZSSLAbstract::zbaseread;
    using ZSSLAbstract::zbasewrite;

    /**
     * @brief SSLclientSetup
     * @param pAddress        ip address or host name
     * @param pPort           port to connect to
     * @param pFamily         family or AF_UNSPEC for any see socket.h  <Address families.>
     * @param pNonBlocking    if true : non blocking, if false : blocking
     * @param pReadTimeout    timeout in milliseconds for reading
     * @param pWriteTimeout   idem for writing
     * @return a ZStatus
     */
    ZStatus SSLclientSetup(utfdescString &pAddress,
                           int pPort,
                           int pFamily=AF_UNSPEC,
                           bool pNonBlocking=false,
                           const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                           const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);



    ZStatus SSLclientSetup(const char* pAddress,
                           int pPort,
                           int pFamily=AF_UNSPEC,
                           bool pNonBlocking=false,
                           const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                           const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__)
    {

        utfdescString wAddress;
        wAddress=(const utf8_t*)pAddress;
        return SSLclientSetup(
                        wAddress,
                        pPort,
                        pFamily,
                        pNonBlocking,
                        pReadTimeout,
                        pWriteTimeout);


    }



/**
 * @brief ZClientSocket::clientConnect network connect over the client socket.
 * Send credentials for base Authentication.
 * Protocol :
 *
 * at each written block, server returns a ZNetException object content :
 * - empty, with Status set to ZS_SUCCESS if successfull
 * - with server ZExceptionBase content, in case of error.
 * @param pUsername
 * @param pPassword
 * @param pCertificate pathname to a file containing a local copy of certificate.
 * This certificate will be used to validate the one obtained from server.
 * If equals nullptr (default value), then no server certificate validation is made.
 * @param pFormat a SSLFileFormat_type describing the format of the given pCertificate (if any).
 * Defaulted to SFF_PEM (PEM format).
 * @return
 */
    ZStatus SSLclientConnect(const ZDataBuffer &pUsername,
                             const ZDataBuffer &pPassword,
                             const char *pPeerCertificate=nullptr,
                             const SSLFileFormat_type pFormat=SFF_PEM);
    ZStatus clientConnect(const ZDataBuffer &pUsername,
                          const ZDataBuffer &pPassword,
                          const char*pPeerCertificate=nullptr,
                          const SSLFileFormat_type pFormat=SFF_PEM)
                    {return SSLclientConnect(pUsername,pPassword,pPeerCertificate,pFormat);}
#ifdef __USE_LDAP__
    ZStatus SSLclientConnectLDAP( ZDataBuffer &pUsername, ZDataBuffer &pPassword);
    ZStatus clientConnectLDAP(ZDataBuffer &pUsername, ZDataBuffer &pPassword) {return SSLclientConnectLDAP(pUsername,pPassword);}
#endif // __USE_LDAP__

    ZStatus zread (ZDataBuffer& pBuffer,const size_t pSizeToRead)
    {
      return ZSSLAbstract::zread(pBuffer,pSizeToRead);
    }
    ZStatus zwrite(const ZDataBuffer& pBuffer,ssize_t& pSizeWritten)
    {
      return ZSSLAbstract::zwrite(pBuffer,pSizeWritten);
    }
    ZStatus zread (utf8String& pBuffer,const size_t pSizeToRead)
    {
      return ZSSLAbstract::zread(pBuffer,pSizeToRead);
    }
    ZStatus zwrite(const utf8String& pBuffer,ssize_t& pSizeWritten)
    {
      return ZSSLAbstract::zwrite(pBuffer,pSizeWritten);
    }
    ZStatus zwrite (const utf8String&& pBuffer,ssize_t& pSizeWritten)
    {
      return ZSSLAbstract::zwrite((const utf8String&)pBuffer,pSizeWritten);
    }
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


/**
 * @brief The ZSSLClientSocket class This object is used by a remote ZBASE client to initiate and manage
 *  a SSL connection with a ZBASE SSL server
 *          Uses ZBase protocol.
 *  usage :
 *      SSLclientSetup()
 *      SSLclientConnect()
 */
class ZBaseSSLClientSocket : public ZSSLAbstract, protected ZBaseClientSocket
{
public:
  /*    ~ZSSLClientSocket(void) {if (X509_Certificate!=nullptr)
                                        X509_free(X509_Certificate);
                            X509_Certificate=nullptr;}
*/
  ZBaseSSLClientSocket();
  using ZBaseClientSocket::zclose;
  using ZBaseClientSocket::zshutdown;
  using ZSSLAbstract::zbaseread;
  using ZSSLAbstract::zbasewrite;

  /**
     * @brief SSLclientSetup
     * @param pAddress        ip address or host name
     * @param pPort           port to connect to
     * @param pFamily         family or AF_UNSPEC for any see socket.h  <Address families.>
     * @param pNonBlocking    if true : non blocking, if false : blocking
     * @param pReadTimeout    timeout in milliseconds for reading
     * @param pWriteTimeout   idem for writing
     * @return a ZStatus
     */
  ZStatus SSLclientSetup(utfdescString &pAddress,
      int pPort,
      int pFamily=AF_UNSPEC,
      bool pNonBlocking=false,
      const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
      const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);



  ZStatus SSLclientSetup(const char* pAddress,
      int pPort,
      int pFamily=AF_UNSPEC,
      bool pNonBlocking=false,
      const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
      const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__)
  {

    utfdescString wAddress;
    wAddress=(const utf8_t*)pAddress;
    return SSLclientSetup(
        wAddress,
        pPort,
        pFamily,
        pNonBlocking,
        pReadTimeout,
        pWriteTimeout);


  }



  /**
 * @brief ZClientSocket::clientConnect network connect over the client socket.
 * Send credentials for base Authentication.
 * Protocol :
 *
 * at each written block, server returns a ZNetException object content :
 * - empty, with Status set to ZS_SUCCESS if successfull
 * - with server ZExceptionBase content, in case of error.
 * @param pUsername
 * @param pPassword
 * @param pCertificate pathname to a file containing a local copy of certificate.
 * This certificate will be used to validate the one obtained from server.
 * If equals nullptr (default value), then no server certificate validation is made.
 * @param pFormat a SSLFileFormat_type describing the format of the given pCertificate (if any).
 * Defaulted to SFF_PEM (PEM format).
 * @return
 */
  ZStatus SSLclientConnect(const ZDataBuffer &pUsername,
      const ZDataBuffer &pPassword,
      const char *pPeerCertificate=nullptr,
      const SSLFileFormat_type pFormat=SFF_PEM);
  ZStatus clientConnect(const ZDataBuffer &pUsername,
      const ZDataBuffer &pPassword,
      const char*pPeerCertificate=nullptr,
      const SSLFileFormat_type pFormat=SFF_PEM)
  {return SSLclientConnect(pUsername,pPassword,pPeerCertificate,pFormat);}
#ifdef __USE_LDAP__
  ZStatus SSLclientConnectLDAP( ZDataBuffer &pUsername, ZDataBuffer &pPassword);
  ZStatus clientConnectLDAP(ZDataBuffer &pUsername, ZDataBuffer &pPassword) {return SSLclientConnectLDAP(pUsername,pPassword);}
#endif // __USE_LDAP__

  ZStatus zread (ZDataBuffer& pBuffer)
  {
    return zbaseread(pBuffer);
  }
  ZStatus zwrite(const ZDataBuffer& pBuffer)
  {
    return zbasewrite(pBuffer);
  }
  ZStatus zbasewrite (const ZDataBuffer&& pBuffer)
  {
    return zbasewrite((const ZDataBuffer&)pBuffer);
  }
  ZStatus zwrite(const utf8String& pBuffer)
  {
    return zbasewrite(pBuffer);
  }
  ZStatus zbasewrite (const utf8String&& pBuffer)
  {
    return zbasewrite(pBuffer);
  }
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
