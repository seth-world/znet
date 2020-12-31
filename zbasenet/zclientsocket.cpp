#ifndef ZCLIENTSOCKET_CPP
#define ZCLIENTSOCKET_CPP

#include <zbasenet/znetexception.h>
#include <zbasenet/zsocket.h>
#include <zbasenet/zclientsocket.h>

ZClientSocket::ZClientSocket(){}

/**
 * @brief ZClientSocket::clientSetup
 * @param[in] pAddress a utfdescString containing the internet address either IPV6 or IPV4
 * @param[in] pPort a utfdescString containing the port number (or service name)
 * @param[in] pZHAT Address format (IPV6 or IPV4) if omitted (ZHAT_Nothing) then IPV4 is assumed.
 * @param[in] pNonBlocking  defines wether socket has to be blocking (false) or non blocking (true)
 * @param[in] pReadTimeout
 * @param[in] pWriteTimeout
 * @return a ZStatus
 */
ZStatus
ZClientSocket::clientSetup(const utf8String &pAddress,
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
ZClientSocket::clientConnect(utf8String &pUsername, utf8String &pPassword)
{
ZStatus wSt;
ZNetException* wNetException;
ZDataBuffer wReturn;
ssize_t wSizeWritten;
const ssize_t wSizeToRead=1024;
 /*   if (connect(Fd, (struct sockaddr *)_Base::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
            {
            ZException.getErrno(-1,
                           _GET_FUNCTION_NAME_,
                           ZS_SOCKCONNECT,
                           Severity_Error,
                           "Error while connecting server");
            if (__ZNETVERBOSE__)
                    ZException.printUserMessage(stderr);

            wSt= ZS_SOCKCONNECT;
            goto clientConnectError;
            }*/
    if ((wSt=zconnect())!=ZS_SUCCESS)
      {
      zshutdown();
      return wSt;
      }

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
    wSt=zwrite(pUsername,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
                 goto clientConnectError;
    wSt=zwrite(pPassword,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
                goto clientConnectError;
    if (__ZNETVERBOSE__)
            fprintf(stdout,"%s>> reading authentication result from server\n",_GET_FUNCTION_NAME_);
    wSt=zread(wReturn,wSizeToRead);
    if (wSt!=ZS_SUCCESS)
                    goto clientConnectError;

    wNetException = (ZNetException*)wReturn.Data;
    wSt=wNetException->Status;
    if (wSt!=ZS_SUCCESS)
            {
            if (__ZNETVERBOSE__)
                    fprintf(stdout,"%s>> Authentication from server failed\n",_GET_FUNCTION_NAME_);
            wNetException->setZException(_GET_FUNCTION_NAME_);
//            ZException.setFromZNetException(_GET_FUNCTION_NAME_,wNetException);
            goto clientConnectError;
            }

    if (__ZNETVERBOSE__)
            {
            fprintf (stdout,"%s>> Client authentication from server is sucessfull\n",_GET_FUNCTION_NAME_);
            }
    return wSt;
clientConnectError:
    zshutdown();
    return wSt;
}// clientConnect


//#ifdef __USE_LDAP__
/**
 * @brief ZClientSocket::clientConnect network connect over the client socket. Send credentials.
 * @param pUsername
 * @param pPassword
 * @return
 */
ZStatus
ZClientSocket::clientConnectLDAP(utf8String &pDomain,utf8String &pUsername, utf8String &pPassword)
{
ZStatus wSt;
ssize_t wSizeWritten;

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

    wSt=zwrite(pDomain,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pUsername,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pPassword,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;

    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Client authentication sucessfulln",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
clientConnectLDAPError:
    zshutdown();
    return wSt;
}

//#endif // __USE_LDAP__


#endif // ZCLIENTSOCKET_CPP
