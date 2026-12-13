#ifndef ZSSLCLIENTSOCKET_CPP
#define ZSSLCLIENTSOCKET_CPP

#include <zbasenet/zsslclientsocket.h>
#include <zbasenet/znetexception.h>

#include "ztoolset/zaierrors.h"

ZSSLClientSocket::ZSSLClientSocket(){}

ZStatus
ZSSLClientSocket::SSLclientSetup(const utf8VaryingString &pAddress,
                                 int pPort,
                                 int pFamily,
                                 bool pNonBlocking,
                                 const long pReadTimeout,
                                 const long pWriteTimeout)
{
    ZStatus wSt;
    wSt=ZClientSocket::clientSetup(pAddress,
                                   pPort,
                                   pFamily,
                                   pNonBlocking,
                                   pReadTimeout,
                                   pWriteTimeout);
    if (wSt!=ZS_SUCCESS)
                    return wSt;



    wSt=ZSSLAbstract::createClientContext();
/*    if (wSt!=ZS_SUCCESS)
                    return wSt;*/
    return wSt;
}// SSLclientSetup



//------------_Authentication section---------------------

/**
 * @brief ZClientSocket::clientConnect network connect over the client socket using ZBase protocol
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
ZStatus
ZSSLClientSocket::SSLclientConnect(const ZDataBuffer &pUsername,
                                  const ZDataBuffer &pPassword,
                                  const char*pPeerCertificate,
                                  const SSLFileFormat_type pFormat)
{
ZStatus wSt;
ZDataBuffer wReturn;
ssize_t wSizeWritten;
    if (connect(Fd, (struct sockaddr *)_Base::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
            {
            ZException.getErrno(-1,
                           _GET_FUNCTION_NAME_,
                           ZS_SOCKCONNECT,
                           Severity_Error,
                           "Error while connecting server");

            wSt= ZS_SOCKCONNECT;
            zshutdown();
            return wSt;
            }

//----------SSL handshaking initiation---------------------------


    wSt= initClientHandShake((ZSocket*)this);
    if (wSt!=ZS_SUCCESS)
      {
      zshutdown();
      return wSt;
      }

    if (__ZNETVERBOSE__)
            printSSLServerInformation();

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
    wSt=zwrite(pUsername,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
      {
      zshutdown();
      return wSt;
      }
    wSt=zwrite(pPassword,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
      {
      zshutdown();
      return wSt;
      }

  return ZS_SUCCESS;

}// SSLclientConnect

ZStatus
ZSSLClientSocket::SSLclientConnectNoAuthentication(const char*pPeerCertificate,const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  ssize_t wSizeWritten;
  if (connect(Fd, (struct sockaddr *)_Base::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKCONNECT,
        Severity_Error,
        "Error while connecting server");

    wSt= ZS_SOCKCONNECT;
    zshutdown();
    return wSt;
  }

  //----------SSL handshaking initiation---------------------------


  wSt= initClientHandShake((ZSocket*)this);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  if (__ZNETVERBOSE__)
    printSSLServerInformation();

  return ZS_SUCCESS;

}// SSLclientConnectNoAuthentication



#ifdef __USE_LDAP__
/**
 * @brief ZClientSocket::clientConnect network connect over the client socket. Send credentials.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZSSLClientSocket::SSLclientConnectLDAP(ZDataBuffer &pUsername, ZDataBuffer &pPassword)
{
ZStatus wSt;
    if (connect(Fd, (struct sockaddr *)_Base::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
            {
            ZException.getErrno(-1,
                           _GET_FUNCTION_NAME_,
                           ZS_SOCKCONNECT,
                           Severity_Error,
                           "Error while accepting new connection");
            wSt= ZS_SOCKCONNECT;
            goto clientConnectLDAPError;
            }
    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Requesting LDAP client authentication\n",_GET_FUNCTION_NAME_);
    wSt=zwrite(pUsername);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pPassword);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Client authentication sucessfull\n",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
clientConnectLDAPError:
    zshutdown();
    return wSt;
}

#endif // __USE_LDAP__

ZBaseSSLClientSocket::ZBaseSSLClientSocket(){}

ZStatus
ZBaseSSLClientSocket::SSLclientSetup(const utf8VaryingString &pAddress,
    int pPort,
    int pFamily,
    bool pNonBlocking,
    const long pReadTimeout,
    const long pWriteTimeout)
{
  ZStatus wSt;
  wSt=ZBaseClientSocket::clientSetup(pAddress,
      pPort,
      pFamily,
      pNonBlocking,
      pReadTimeout,
      pWriteTimeout);
  if (wSt!=ZS_SUCCESS)
    return wSt;



  wSt=ZSSLAbstract::createClientContext();
  /*    if (wSt!=ZS_SUCCESS)
                    return wSt;*/
  return wSt;
}// ZBaseSSLClientSocket::SSLclientSetup


//------------_Authentication section---------------------

/**
 * @brief ZClientSocket::clientConnect network connect over the client socket using ZBase protocol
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

ZStatus
ZBaseSSLClientSocket::SSLclientConnect(const ZDataBuffer &pUsername,
    const ZDataBuffer &pPassword,
    const char*pPeerCertificate,
    const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  ZNetException* wNetException;
  ZDataBuffer wReturn;
  if (connect(Fd, (struct sockaddr *)ZBaseClientSocket::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKCONNECT,
        Severity_Error,
        "Error while connecting server");

    wSt= ZS_SOCKCONNECT;
    zshutdown();
    return wSt;
  }

  //----------SSL handshaking initiation---------------------------


  wSt= initClientHandShake((ZSocket*)this);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  if (__ZNETVERBOSE__)
    printSSLServerInformation();

  if (__ZNETVERBOSE__)
    fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
  wSt=zbasewrite(pUsername);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }
  wSt=zbasewrite(pPassword);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  /* hereafter : specific to ZBase handshake protocol */

  if (__ZNETVERBOSE__)
    fprintf(stdout,"%s>> reading authentication result from SSL server\n",_GET_FUNCTION_NAME_);
  wSt=zbaseread(wReturn);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }
  wNetException = (ZNetException*)wReturn.Data;
  wSt=wNetException->Status;
  if (wSt!=ZS_SUCCESS)
  {
    if (__ZNETVERBOSE__)
      fprintf(stdout,"%s>> Authentication from SSL server failed\n",_GET_FUNCTION_NAME_);
    wNetException->setZException(_GET_FUNCTION_NAME_);
    //            ZException.setFromZNetException(_GET_FUNCTION_NAME_,wNetException);
    zshutdown();
    return wSt;
  }

  if (__ZNETVERBOSE__)
  {
    fprintf (stdout,"%s>> Client authentication from SSL server is sucessfull\n",_GET_FUNCTION_NAME_);
  }
  return wSt;

}// ZBaseSSLClientSocket::SSLclientConnect

ZStatus
ZBaseSSLClientSocket::SSLclientConnectNoAuthentication(const char*pPeerCertificate,const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  ssize_t wSizeWritten;
  if (connect(Fd, (struct sockaddr *)ZBaseClientSocket::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKCONNECT,
        Severity_Error,
        "Error while connecting server");

    wSt= ZS_SOCKCONNECT;
    zshutdown();
    return wSt;
  }

  //----------SSL handshaking initiation---------------------------


  wSt= initClientHandShake((ZSocket*)this);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  if (__ZNETVERBOSE__)
    printSSLServerInformation();

  return ZS_SUCCESS;

}// ZBaseSSLClientSocket::SSLclientConnectNoAuthentication


#endif //ZSSLCLIENTSOCKET_CPP
