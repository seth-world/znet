#ifndef ZCLIENTSOCKET_CPP
#define ZCLIENTSOCKET_CPP

#include <zbasenet/znetexception.h>
#include <zbasenet/zsocket.h>
#include <zbasenet/zclientsocket.h>

ZClientSocket::ZClientSocket(){}

/**
 * @brief ZClientSocket::clientSetup
 * @param[in] pAddress a utf8VaryingString containing the internet address either IPV6 or IPV4
 * @param[in] pPort a utf8VaryingString containing the port number (or service name)
 * @param[in] pZHAT Address format (IPV6 or IPV4) if omitted (ZHAT_Nothing) then IPV4 is assumed.
 * @param[in] pNonBlocking  defines wether socket has to be blocking (false) or non blocking (true)
 * @param[in] pReadTimeout
 * @param[in] pWriteTimeout
 * @return a ZStatus
 */
ZStatus
ZClientSocket::clientSetup(const utf8VaryingString & pAddress,
                           int pPort,
                           int pFamily,
                           bool       pNonBlocking,
                           const long pReadTimeout,
                           const long pWriteTimeout
                           )
{

    return zsetup(pAddress,    // host name or ip address
                  pPort,       // service or port number
                  pFamily,     // AF_INET or AF_INET6
                  0,           // no special flag
                  pNonBlocking,
                  pReadTimeout,
                  pWriteTimeout);


}//clientSetup




/**
 * @brief ZClientSocket::clientConnect network connect over the client socket according ZBase protocol
 * Send credentials for base Authentication.
 * Protocol :
 *
 * at each written block, server returns a ZNetException object content :
 * - empty, with Status set to ZS_SUCCESS if successfull
 * - with server ZExceptionBase content, in case of error.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZClientSocket::clientConnect(const utf8VaryingString &pUsername, const utf8VaryingString &pPassword, ZaiErrors *pErrorLog)
{
ZStatus wSt;
ZNetException wNetException;
ZDataBuffer wReturn;
ssize_t wSizeWritten;
const ssize_t wSizeToRead=1024;

    if ((wSt=zconnect())!=ZS_SUCCESS)
      {
      zshutdown();
      return wSt;
      }

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
    wSt=zwrite(pUsername,wSizeWritten,pErrorLog);
    if (wSt!=ZS_SUCCESS)
                 goto clientConnectError;
    wSt=zwrite(pPassword,wSizeWritten,pErrorLog);
    if (wSt!=ZS_SUCCESS)
                goto clientConnectError;
    if (__ZNETVERBOSE__) {
        pErrorLog->textLog("%s>> reading authentication result from server.",_GET_FUNCTION_NAME_);
//            fprintf(stdout,"%s>> reading authentication result from server\n",_GET_FUNCTION_NAME_);
    }
    wSt=zread(wReturn,wSizeToRead,pErrorLog);
    if (wSt!=ZS_SUCCESS)
                    goto clientConnectError;
    {
    const utf8_t* wPtrIn=wReturn.Data ;
    const utf8_t* wPtrEnd=wReturn.Data+wReturn.Size;
    wNetException._importURF(wPtrIn,wPtrEnd,pErrorLog);
    }


    wSt=wNetException.Status;
    if (wSt!=ZS_SUCCESS) {

        if (__ZNETVERBOSE__) {
            pErrorLog->warningLog("%s>> Authentication from server failed.",_GET_FUNCTION_NAME_);
            fprintf(stdout,"%s>> Authentication from server failed\n",_GET_FUNCTION_NAME_);
            wNetException.toZException(_GET_FUNCTION_NAME_);
        }
            goto clientConnectError;
    }

    if (__ZNETVERBOSE__) {
            fprintf (stdout,"%s>> Client authentication from server is sucessfull\n",_GET_FUNCTION_NAME_);
    }
    return wSt;
clientConnectError:
    zshutdown();
    return wSt;
}// clientConnect

ZStatus
ZClientSocket::clientConnectNoAuthentication()
{
  ZStatus wSt;

  if ((wSt=zconnect())!=ZS_SUCCESS)
    {
    zshutdown();
    return wSt;
    }

  return wSt;
}// clientConnectNoAuthentication



/**
 * @brief ZClientSocket::clientConnect network connect over the client socket. Send credentials.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZClientSocket::clientConnectLDAP(const utf8VaryingString &pDomain, const utf8VaryingString &pUsername, const utf8VaryingString &pPassword, ZaiErrors *pErrorLog)
{
ZStatus wSt;
ssize_t wSizeWritten;

    if (connect(Fd, (struct sockaddr *)ZSocket::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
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

    wSt=zwrite(pDomain,wSizeWritten,pErrorLog);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pUsername,wSizeWritten,pErrorLog);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pPassword,wSizeWritten,pErrorLog);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Client authentication sucessfulln",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
clientConnectLDAPError:
    zshutdown();
    return wSt;
}


ZBaseClientSocket::ZBaseClientSocket(){}


/**
 * @brief ZBaseClientSocket::clientSetup
 * @param[in] pAddress a utf8VaryingString containing the internet address either IPV6 or IPV4
 * @param[in] pPort a utf8VaryingString containing the port number (or service name)
 * @param[in] pZHAT Address format (IPV6 or IPV4) if omitted (ZHAT_Nothing) then IPV4 is assumed.
 * @param[in] pNonBlocking  defines wether socket has to be blocking (false) or non blocking (true)
 * @param[in] pReadTimeout
 * @param[in] pWriteTimeout
 * @return a ZStatus
 */
ZStatus
ZBaseClientSocket::clientSetup(const utf8VaryingString & pAddress,
                                int pPort,
                                int pFamily,
                                bool       pNonBlocking,
                                const long pReadTimeout,
                                const long pWriteTimeout
                                )
{

  return zsetup(pAddress,    // host name or ip address
      pPort,       // service or port number
      pFamily,     // AF_INET or AF_INET6
      0,           // no special flag
      pNonBlocking,
      pReadTimeout,
      pWriteTimeout);

}//ZBaseClientSocket::clientSetup



/**
 * @brief ZClientSocket::clientConnect network connect over the client socket according ZBase protocol
 * Send credentials for base Authentication.
 * Protocol :
 *
 * at each written block, server returns a ZNetException object content :
 * - empty, with Status set to ZS_SUCCESS if successfull
 * - with server ZExceptionBase content, in case of error.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZBaseClientSocket::clientConnect(const utf8VaryingString &pUsername, const utf8VaryingString &pPassword, ZaiErrors* pErrorLog)
{
  ZStatus wSt;
  ZNetException* wNetException;
  ZDataBuffer wReturn;
  ssize_t wSizeWritten;
  const ssize_t wSizeToRead=1024;

  if ((wSt=zconnect())!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  if (__ZNETVERBOSE__)
    fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
  wSt=zbasewrite(pUsername);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectError;
  wSt=zbasewrite(pPassword);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectError;
  if (__ZNETVERBOSE__)
    fprintf(stdout,"%s>> reading authentication result from server\n",_GET_FUNCTION_NAME_);
  wSt=zbaseread(wReturn,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectError;

  wNetException = (ZNetException*)wReturn.Data;
  wSt=wNetException->Status;
  if (wSt!=ZS_SUCCESS)
  {
    if (__ZNETVERBOSE__)
      fprintf(stdout,"%s>> Authentication from server failed\n",_GET_FUNCTION_NAME_);
    wNetException->toZException(_GET_FUNCTION_NAME_);
    //            ZException.setFromZNetException(_GET_FUNCTION_NAME_,wNetException);
    goto BaseclientConnectError;
  }

  if (__ZNETVERBOSE__)
  {
    fprintf (stdout,"%s>> Client authentication from server is sucessfull\n",_GET_FUNCTION_NAME_);
  }
  return wSt;
BaseclientConnectError:
  zshutdown();
  return wSt;
}// clientConnect



ZStatus
ZBaseClientSocket::clientConnectNoAuthentication()
{
  ZStatus wSt;

  if ((wSt=zconnect())!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  return wSt;
}// clientConnectNoAuthentication

/**
 * @brief ZClientSocket::clientConnect network connect over the client socket. Send credentials.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZBaseClientSocket::clientConnectLDAP(const utf8VaryingString &pDomain, const utf8VaryingString &pUsername, const utf8VaryingString &pPassword)
{
  ZStatus wSt;
//  ssize_t wSizeWritten;

  if (connect(Fd, (struct sockaddr *)ZBaseSocket::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKCONNECT,
        Severity_Error,
        "Error while accepting new connection");
    wSt= ZS_SOCKCONNECT;
    goto BaseclientConnectLDAPError;
  }
  if (__ZNETVERBOSE__)
    fprintf (stdout,"%s>> Requesting LDAP client authentication\n",_GET_FUNCTION_NAME_);

  wSt=zbasewrite(pDomain);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectLDAPError;
  wSt=zbasewrite(pUsername);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectLDAPError;
  wSt=zbasewrite(pPassword);
  if (wSt!=ZS_SUCCESS)
    goto BaseclientConnectLDAPError;

  if (__ZNETVERBOSE__)
    fprintf (stdout,"%s>> Client authentication sucessfulln",_GET_FUNCTION_NAME_);
  return ZS_SUCCESS;
BaseclientConnectLDAPError:
  zshutdown();
  return wSt;
}


//#endif // __USE_LDAP__


#endif // ZCLIENTSOCKET_CPP
