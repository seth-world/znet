#ifndef ZCLIENTSOCKET_CPP
#define ZCLIENTSOCKET_CPP

#include <zbasenet/znetexception.h>
#include <zbasenet/zsocket.h>
#include <zbasenet/zclientsocket.h>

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
ZClientSocket::clientSetup(utfdescString &pAddress,
                           utfdescString &pPort,
                           int pFamily,
                           bool       pNonBlocking,
                           const long pReadTimeout,
                           const long pWriteTimeout
                           )
{
ZStatus wSt;

    return zsetup(pAddress,    // host name or ip address
                  pPort,       // service or port number
                  pFamily,     // AF_INET or AF_INET6
                  0,           // no special flag
                  pNonBlocking,
                  pReadTimeout,
                  pWriteTimeout);    // leave socket to blocking

#ifdef __COMMENT__
    if ((wSt=zsetup(pAddress,    // host name or ip address
                    pPort,       // service or port number
                    pFamily,     // AF_INET or AF_INET6
                    0,           // no special flag
                    pNonBlocking,
                    pReadTimeout,
                    pWriteTimeout))    // leave socket to blocking
                    !=ZS_SUCCESS)
                            return wSt;

    Family = pFamily;
//    HostAddressType = pZHAT;
    Port = htons((in_port_t)pPort.toLong());

    AddressLen = sizeof(sockaddr_in);
    if (Family==AF_INET6)
            {
            AddressLen = sizeof(sockaddr_in6);
            }


    if ((wSt=zsetup(pAddress,pPort,pFamily,0,0))!=ZS_SUCCESS)
                                                        return wSt;

    memset(&wAddrInfo_param,0,sizeof(wAddrInfo_param));
    wAddrInfo_param.ai_family=Family;
    wAddrInfo_param.ai_socktype = SOCK_STREAM ;
    wAddrInfo_param.ai_flags = AI_CANONNAME;     // get the cannonical name

    wRet=getaddrinfo(pAddress.toString(),pPort.toString(),&wAddrInfo_param,&wAddrinfo_chain);
    if (wRet!=0)
        {
        ZException.getAddrinfo(wRet,
                               _GET_FUNCTION_NAME_,
                               ZS_SOCKADDRESS,
                               Severity_Error,
                               "Invalid given address <%s>> and/or service <%s>",
                               pAddress.toString(),
                               pPort.toString());
        return ZS_SOCKADDRESS;
        }

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,
                 "%s>> Got address <%s>> service/port <%s>> Host cannonical name is <%s>\n", _GET_FUNCTION_NAME_,
                 pAddress.toString(),
                 pPort.toString(),
                 wAddrinfo_chain->ai_canonname);
        }


    wSt= _Base::_setup((sockaddr_in6*)wAddrinfo_chain->ai_addr,(const ssize_t)wAddrinfo_chain->ai_addrlen);

    cleanAddrinfo_chain (wAddrinfo_chain);

// ---------setting timeout value--------------------
/*struct timeval timeout;
    timeout.tv_usec = 0;

    if (pReadTimeout>0)
    {
    timeout.tv_sec = pReadTimeout;


    if (setsockopt (Fd, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout,
                sizeof(timeout)) < 0)
        {
        ZException.getErrno( -1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKSETUP,
                             Severity_Severe,
                             " Cannot set receive timeout option for client socket (SO_RCVTIMEO)");
        if (__ZNETVERBOSE__)
                fprintf(stderr,"%s>> Cannot set receive timeout option for client socket (SO_RCVTIMEO)\n",_GET_FUNCTION_NAME_);
        return ZS_SOCKSETUP;
        }
    }// if (pReadTimeout>0)

    if (pWriteTimeout>0)
    {
    timeout.tv_sec = pWriteTimeout;

    if (setsockopt (Fd, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout,
                sizeof(timeout)) < 0)
        {
        ZException.getErrno( -1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKSETUP,
                             Severity_Severe,
                              " Cannot set send timeout option for client socket (SO_SNDTIMEO)");
        if (__ZNETVERBOSE__)
                fprintf(stderr,"%s>> Cannot set send timeout option for client socket (SO_SNDTIMEO)\n",_GET_FUNCTION_NAME_);
        return ZS_SOCKSETUP;
        }
    }// if (pWriteTimeout>0)

    if (__ZNETVERBOSE__)
            fprintf(stdout,"%s>> Client socket options set\n",_GET_FUNCTION_NAME_);

    return wSt;*/
#endif //__COMMENT__

}//clientSetup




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
 * @return
 */
ZStatus
ZClientSocket::clientConnect(ZDataBuffer &pUsername, ZDataBuffer &pPassword)
{
ZStatus wSt;
ZNetException* wNetException;
ZDataBuffer wReturn;
    if (connect(Fd, (struct sockaddr *)_Base::AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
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
            }
    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Requesting client authentication\n",_GET_FUNCTION_NAME_);
    wSt=zwrite(pUsername);
    if (wSt!=ZS_SUCCESS)
                 goto clientConnectError;
    wSt=zwrite(pPassword);
    if (wSt!=ZS_SUCCESS)
                goto clientConnectError;
    if (__ZNETVERBOSE__)
            fprintf(stdout,"%s>> reading authentication result from server\n",_GET_FUNCTION_NAME_);
    wSt=zread(wReturn);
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
    zclose();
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
ZClientSocket::clientConnectLDAP(ZDataBuffer &pDomain,ZDataBuffer &pUsername, ZDataBuffer &pPassword)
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

    wSt=zwrite(pDomain);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pUsername);
    if (wSt!=ZS_SUCCESS)
            goto clientConnectLDAPError;
    wSt=zwrite(pPassword);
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
