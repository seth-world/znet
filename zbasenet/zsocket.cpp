#ifndef ZSOCKET_CPP
#define ZSOCKET_CPP

#include "config/zconfig_network.h"

#include "zbasenet/zsocket.h"
#include "ztoolset/zexceptionmin.h"
#include "ztoolset/zaierrors.h"

#ifdef __USE_LINUX__

#include <fcntl.h> // for setting / adding options to socket

#endif // __USE_LINUX__

using namespace zbs;

const size_t cst_outbuf=1024;

void catchBrokenPipe  (int pSignal)
{
    ZException.setMessage(_GET_FUNCTION_NAME_,
                          ZS_SOCKBROKENPIPE,
                          Severity_Severe,
                          "%s >> %s",decode_Signal(pSignal),decode_SignalLib(pSignal));

//    if (ZSocketCancellation!=nullptr)               // if a cancellation routine has been registrated
//                        ZSocketCancellation();      // call it
    ZException.exit_abort();
}

namespace zbs {


ZSocket::ZSocket()
{
    memset(&AddressBulk,0,sizeof(AddressBulk));
    AddressLen = sizeof(AddressBulk);
    return;
}

/**
 * @brief ZSocket::zsetup
 * @param[in] pNode  node description : node name or ip addess to set the socket for.
 * If empty, socket is set with address == nullptr : that means local hostname will be taken
 * @param[in] pPort service name or port number
 * @param[in] pFamily  AF_INET for IPV4 - AF_INET6 for IPV6 - AF_UNSPEC for either IPV4 or IPV6
 * @param[in] pFlag    pFlag values and usage  (netdb.h)

AI_PASSIVE  The socket address will be used in a call to the bind function.

AI_CANONNAME The canonical name is returned in the first ai_canonname member.

AI_NUMERICHOST The nodename parameter passed to the getaddrinfo function must be a numeric string.

AI_ALL If this bit is set, a request is made for IPv6 addresses and IPv4 addresses with AI_V4MAPPED.
This option is supported on Windows Vista and later.

AI_ADDRCONFIG The getaddrinfo will resolve only if a global address is configured. The IPv6 and IPv4 loopback address is not considered a valid global address.
This option is supported on Windows Vista and later.

AI_V4MAPPED If the getaddrinfo request for IPv6 addresses fails, a name service request is made for IPv4 addresses and these addresses are converted to IPv4-mapped IPv6 address format.
This option is supported on Windows Vista and later.

---------------Following values are Windows only flag values-------------------------------

AI_NON_AUTHORITATIVE The address information can be from a non-authoritative namespace provider.
This option is only supported on Windows Vista and later for the NS_EMAIL namespace.

AI_SECURE The address information is from a secure channel.
This option is only supported on Windows Vista and later for the NS_EMAIL namespace.

AI_RETURN_PREFERRED_NAMES The address information is for a preferred name for a user.
This option is only supported on Windows Vista and later for the NS_EMAIL namespace.

AI_FQDN If a flat name (single label) is specified, getaddrinfo will return the fully qualified domain name that the name eventually resolved to. The fully qualified domain name is returned in the ai_canonname member.
This is different than AI_CANONNAME bit flag that returns the canonical name registered in DNS which may be different than the fully qualified domain name that the flat name resolved to.
Only one of the AI_FQDN and AI_CANONNAME bits can be set. The getaddrinfo function will fail if both flags are present with EAI_BADFLAGS.
This option is supported on Windows 7, Windows Server 2008 R2, and later.

 *
 * @param pNonBlocking defines wether socket has to be blocking (false = default) or non blocking (true)
 * @return
 */


ZStatus
ZSocket::zsetup(const utf8VaryingString& pNode,
                int pPort,
                int pFamily,
                int pFlag,
                bool pNonBlocking,
                int pReadTimeout,
                int pWriteTimeout,
                ZaiErrors* pErrorLog)
{
ZStatus wSt;
int wRet=0;
struct addrinfo wAddrInfo_param;
struct addrinfo* wAddrinfo_chain, *wAddrinfo_current;

assert(pErrorLog!=nullptr);

    HostName = pNode;
    Port = pPort;

    Family = pFamily;
    NetPort = htons((in_port_t)pPort);
//    Port = htons((in_port_t)pPort.toLong());

    AddressLen = sizeof(sockaddr_in);
    if (Family==AF_INET6) {
        AddressLen = sizeof(sockaddr_in6);
    }


    memset(&wAddrInfo_param,0,sizeof(wAddrInfo_param));
    wAddrInfo_param.ai_family=pFamily;
    wAddrInfo_param.ai_socktype = SOCK_STREAM ;
    wAddrInfo_param.ai_flags = pFlag;

    char wBuf[20];
    sprintf(wBuf,"%d",pPort);

    if (pNode.isEmpty())
        wRet=getaddrinfo(nullptr,wBuf,&wAddrInfo_param,&wAddrinfo_chain);
        else
        wRet=getaddrinfo(pNode.toCChar(),wBuf,&wAddrInfo_param,&wAddrinfo_chain);
    if (wRet!=0) {
        pErrorLog->createNetAddrZException( wRet,
                                           _GET_FUNCTION_NAME_,
                                           ZS_SOCKADDRESS,
                                           Severity_Error,
                                           "Invalid given address parameters or port number/service name : address <%s> service/port <%d>",
                                           pNode.toCChar(),
                                           pPort);
        ZException.getAddrinfo(wRet,
                               _GET_FUNCTION_NAME_,
                               ZS_SOCKADDRESS,
                               Severity_Error,
                               "Invalid given address parameters or port number/service name : address <%s> service/port <%d>",
                               pNode.toCChar(),
                               pPort);
        if (__ZNETVERBOSE__) {
            ZException.printUserMessage(stderr);
            }
        return ZS_SOCKADDRESS;
        }

    PerfFlag = __ZNETBASEPERFORMANCE__;
    if (PerfFlag) {
        SocketPMS = new ZSocketPMS;
    }

// chain on address until success or no more address in chain (error)

    wAddrinfo_current= wAddrinfo_chain ;
    Fd = socket(wAddrinfo_current->ai_family,wAddrinfo_current->ai_socktype ,  wAddrinfo_current->ai_protocol);
    while (Fd<0)
        {
        if (wAddrinfo_current->ai_next==nullptr)
                    {
                    ZException.getErrno(-1,
                                        _GET_FUNCTION_NAME_,
                                        ZS_SOCKSETUP,
                                        Severity_Error,
                                        "Cannot setup socket");
                    cleanAddrinfo_chain (wAddrinfo_chain);
                    return ZS_SOCKSETUP;
                    }
        wAddrinfo_current= wAddrinfo_current->ai_next ;
        Fd = socket(wAddrinfo_current->ai_family,wAddrinfo_current->ai_socktype ,  wAddrinfo_current->ai_protocol);
        }// while (Id<0)

    AddressLen = wAddrinfo_current->ai_addrlen;
    memmove(&AddressBulk,wAddrinfo_current->ai_addr,wAddrinfo_current->ai_addrlen);
//    cleanAddrinfo_chain (wAddrinfo_chain);  // NO: this is desallocating memory not allocated by this program
//    Active = true ;
    struct timeval timeout;
    timeout.tv_usec = 0;

        if (pReadTimeout>0)
        {
        timeout = ::setTimevalFromMilliSeconds( pReadTimeout);

        if (setsockopt (Fd, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout,
                    sizeof(timeout)) < 0)
            {
            ZException.getErrno( -1,
                                 _GET_FUNCTION_NAME_,
                                 ZS_SOCKSETUP,
                                 Severity_Severe,
                                 " Cannot set receive (read) timeout option for server socket (SO_RCVTIMEO) for timeout value <%d>",
                                 pReadTimeout);
            return ZS_SOCKSETUP;
            }

        }// if (pReadTimeout>0)

        if (pWriteTimeout>0)
        {
        timeout = ::setTimevalFromMilliSeconds(pWriteTimeout);
        if (setsockopt (Fd, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout,
                    sizeof(timeout)) < 0)
            {
            ZException.getErrno( -1,
                                 _GET_FUNCTION_NAME_,
                                 ZS_SOCKSETUP,
                                 Severity_Severe,
                                  " Cannot set send(write) timeout option for server socket (SO_SNDTIMEO) for timeout value <%d>",
                                 pWriteTimeout);
            return ZS_SOCKSETUP;
            }

        }// if (pWriteTimeout>0)

    if (!pNonBlocking) // if no option : return status
                return ZS_SUCCESS;
#ifdef __USE_LINUX__
    wSt=setOption(pNonBlocking); // set given options for socket (non blocking, etc...)
    if (wSt!=ZS_SUCCESS)
                return wSt;
#endif // __USE_LINUX__
    return wSt;
}// zsetup


ZStatus ZSocket::zconnect()
{
  if (connect(Fd, (struct sockaddr *)AddressIPV6, AddressLen) < 0) // either IPV4 or IPV6, points to the same data buffer
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKCONNECT,
        Severity_Error,
        "Error while connecting server");
    if (__ZNETVERBOSE__)
      ZException.printUserMessage(stderr);

    return ZS_SOCKCONNECT;
  }
  return ZS_SUCCESS;
}


/**
 * @brief ZSocket::_setup
 * @param pAddressBulk
 * @param pAddressLen
 * @param pTimeout      max time in seconds to wait before having a timeout on the socket.
 *  defaulted to __SOCKTIMEOUT_SECONDS__
 *  if equals -1, then waits infinitely.
 * @return
 */
ZStatus
ZSocket::_singleSetup(sockaddr_in6* pAddressBulk, const ssize_t pAddressLen)
{
int wRet=0;

    Fd = socket(Family , SOCK_STREAM , 0);
    if (Fd <0)
        {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKSETUP,
                            Severity_Error,
                            "Cannot setup socket");
        return ZS_SOCKSETUP;
        }

    int wOptionValue = 1;
    wRet=setsockopt(Fd,SOL_SOCKET,SO_REUSEADDR,&wOptionValue,sizeof(wOptionValue));
    if (wRet !=0)
        {
        ZException.getErrno(-1,
                       _GET_FUNCTION_NAME_,
                       ZS_SOCKSETUP,
                       Severity_Error,
                       "Cannot set option for socket");

        return ZS_SOCKSETUP;
        }

    AddressLen = pAddressLen;
    memmove(&AddressBulk,pAddressBulk,pAddressLen);

    return ZS_SUCCESS;

}// setup

ZStatus
ZSocket::setNonBlocking(bool pOption)
{
#ifdef __USE_LINUX__
    return addOption(O_NONBLOCK);
#else

#endif//__USE_LINUX__
} //setNonBlocking

void
ZSocket::setSocketPerformance(bool pOnOff)
{
  PerfFlag=pOnOff;
  if (PerfFlag)
    {
      if (SocketPMS==nullptr)
        SocketPMS = new ZSocketPMS;
    }
}


#ifdef __USE_LINUX__

/**
 * @brief ZSocket::addOption
 * @param[in] pOption
 * @return
 */
ZStatus
ZSocket::addOption (int pOption)
{
  int wFlags, wRet;

  wFlags = fcntl (Fd, F_GETFL, 0);
  if (wFlags < 0)
    {
      ZException.getErrno(-1,
                          _GET_FUNCTION_NAME_,
                          ZS_SOCKERROR,
                          Severity_Error,
                          "Error while getting option to socket (fcntl)");

      return ZS_SOCKERROR;
    }

  wFlags |= pOption;
  wRet = fcntl (Fd, F_SETFL, wFlags);
  if (wRet == -1)
      {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKERROR,
                            Severity_Error,
                            "Error while adding option to socket (fcntl)");

        return ZS_SOCKERROR;
      }

  return ZS_SUCCESS;
}




/**
 * @brief ZSocket::setOption Replaces the current socket's options with the given option mask
 * @param[in] pOption option mask to use
 * @return  a ZStatus set to
 * - ZS_SUCCESS if everything went well
 * - ZS_SOCKERROR in case of problem. ZException is set with appropriate message.
 *
 */
ZStatus
ZSocket::setOption (int pOption)
{
  int wRet;

  if (pOption < 0)
        {
        return ZS_SUCCESS;
        }
  wRet = fcntl (Fd, F_SETFL, pOption);
  if (wRet == -1)
      {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKERROR,
                            Severity_Error,
                            "Error while adding option to socket (fcntl)");

        return ZS_SOCKERROR;
      }
  return ZS_SUCCESS;
}
#endif // __USE_LINUX__


//-------------Read and write operations-----------------------------------
/*
 *  Any read or write operation over the net is prefixed by a first packet with the size of the data to be read or being writtem (a long int)
 *
 */
/**
 * @brief ZSocket::_read
 * @param[out]  pBuf content of read data
 * @param[in]   pSizeToRead a constant indicating the number of bytes to read from socket
 * @param[out]  pSizeRead effective size of read data (hopefully equals pSizeToRead if no error, 0 if error or EOF found)
 * @return
 */
ZStatus
ZSocket::_read (void *pBuf,const ssize_t pSizeToRead,ssize_t &pSizeRead, ZaiErrors* pErrorLog)
{
ZStatus wSt;
    if (PerfFlag)
          {
          if (SocketPMS)
            SocketPMS->Timer.start();
          }
    while (true) {
        errno=0;
        pSizeRead=read(Fd,pBuf,pSizeToRead);
        if (pSizeRead==0) {
            wSt= ZS_SOCKISCLOSED;
            pErrorLog->createZException(_GET_FUNCTION_NAME_,
                                    ZS_SOCKISCLOSED,
                                    Severity_Error,
                                    "Remote host closed the connection while trying to read from him");
/*            ZException.setMessage(_GET_FUNCTION_NAME_,
                ZS_SOCKISCLOSED,
                Severity_Error,
                "Remote host closed the connection while trying to read from him");
*/
            break;
            }
        if (pSizeRead<0) {
            if ((errno==EWOULDBLOCK)||(errno==EAGAIN)) {
                wSt= ZS_READTIMEOUT;
                pErrorLog->createErrnoZException(errno,
                                        _GET_FUNCTION_NAME_,
                                        ZS_READTIMEOUT,
                                        Severity_Error,
                                        "Timeout while reading socket");
/*            ZException.getErrno(-1,
                                    _GET_FUNCTION_NAME_,
                                    ZS_READTIMEOUT,
                                    Severity_Error,
                                    "Timeout while reading socket");  */
                break;
            }
            pErrorLog->createErrnoZException(errno,
                                         _GET_FUNCTION_NAME_,
                                         ZS_READTIMEOUT,
                                         Severity_Error,
                                         "Timeout while reading socket");
/*
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_READERROR,
                                Severity_Error,
                                " Error while reading socket");
*/
            pSizeRead=0;
            wSt= ZS_READERROR;
            break;
        } //if (pSizeRead<0)

        wSt=ZS_SUCCESS;
        break;
    }// while true
//ZSocket_read_end:
    if (PerfFlag)
      {
      if (SocketPMS)
            {
                  SocketPMS->Timer.end();
                  SocketPMS->ReadTime += SocketPMS->Timer.getDeltaTime();
                  SocketPMS->Read ++;
                  SocketPMS->ReadSize += pSizeRead;
            }
      }
    return wSt;
}// _read

ZStatus
ZSocket::zread (utf8VaryingString &pBuffer, size_t pSizeToRead, ZaiErrors* pErrorLog)
{

  ssize_t  wSizeRead=0;
  ZStatus wSt=ZS_READTIMEOUT;
  pBuffer.allocateBytes(pSizeToRead);

  wSt=_read(pBuffer.Data,pSizeToRead, wSizeRead,pErrorLog);
  if (wSt!=ZS_SUCCESS)
            return wSt;
  if (wSizeRead<pSizeToRead)
    pBuffer.truncate(wSizeRead);
  return wSt;
}
ZStatus
ZSocket::zread (ZDataBuffer &pBuffer, size_t pSizeToRead, ZaiErrors *pErrorLog)
{

  ssize_t  wSizeRead=0;
  ZStatus wSt=ZS_READTIMEOUT;
  pBuffer.allocate(pSizeToRead);

  wSt=_read(pBuffer.Data,pSizeToRead, wSizeRead,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  if (wSizeRead<pSizeToRead)
    pBuffer.truncate(wSizeRead);
  return wSt;
}


/**
 * @brief ZSocket::_write
 * @param pBuf
 * @param pSize
 * @return 
 */
ZStatus
ZSocket::_write (const void *pBuf, const ssize_t pSizeToWrite, ssize_t &pSizeWritten, ZaiErrors *pErrorLog)
{
ZStatus wSt;
    if (PerfFlag) {
        if (SocketPMS)
            SocketPMS->Timer.start();
        }
    pSizeWritten=0;

    while (true)
    {
        errno=0;

        pSizeWritten=write(Fd,pBuf,pSizeToWrite);
        if (pSizeWritten<0) {

            if ((errno==EWOULDBLOCK)||(errno==EAGAIN)) {
                wSt= ZS_WRITETIMEOUT;
                pErrorLog->createErrnoZException(errno,
                                                 _GET_FUNCTION_NAME_,
                                                 ZS_WRITETIMEOUT,
                                                 Severity_Error,
                                                 "Timeout while writting socket");
/*                ZException.getErrno(-1,
                                    _GET_FUNCTION_NAME_,
                                    ZS_WRITETIMEOUT,
                                    Severity_Error,
                                    "Timeout while writting to socket");
*/
                break;
                }
            pErrorLog->createErrnoZException(errno,
                                             _GET_FUNCTION_NAME_,
                                             ZS_WRITEERROR,
                                             Severity_Error,
                                             "Error while writting socket");
/*            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_WRITEERROR,
                                Severity_Error,
                                " Error while writting socket");
*/
            pSizeWritten=0;
            wSt= ZS_WRITEERROR;
            break;
            } //pSizeWritten<0


    if (pSizeWritten<pSizeToWrite) {
        pErrorLog->createZException(_GET_FUNCTION_NAME_,
                                         ZS_WRITEPARTIAL,
                                         Severity_Error,
                                         "Partial write when writing to socket : not all bytes have been written");

     /*       ZException.setMessage(_GET_FUNCTION_NAME_,
                                ZS_WRITEPARTIAL,
                                Severity_Error,
                                "Partial write when writing to socket : not all bytes have been written");
    */
            wSt= ZS_WRITEPARTIAL;
//            goto ZSocket_write_end;
            }
        else
            wSt= ZS_SUCCESS;
    break;
    }// while true

    if (PerfFlag) {
        if (SocketPMS) {
            SocketPMS->Timer.end();
            SocketPMS->WriteTime += SocketPMS->Timer.getDeltaTime();
            SocketPMS->Write ++;
            if (pSizeWritten>0)
                    SocketPMS->WriteSize += pSizeWritten;
          }
        }
    return wSt;

}// _write
ZStatus
ZSocket::zwrite (const ZDataBuffer &pBuffer, ssize_t &pSizeWritten, ZaiErrors *pErrorLog)
{
  ZStatus wSt= _write(pBuffer.Data,pBuffer.Size,pSizeWritten,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  if(pSizeWritten<pBuffer.Size)
    return ZS_WRITEPARTIAL;
  return ZS_SUCCESS;
}//zwrite
ZStatus
ZSocket::zwrite (const utf8VaryingString &pBuffer, ssize_t &pSizeWritten, ZaiErrors *pErrorLog)
{
  ssize_t wSize=pBuffer.strlen();
  ZStatus wSt= _write(pBuffer.Data,wSize,pSizeWritten,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  if(pSizeWritten<wSize)
    return ZS_WRITEPARTIAL;
  return ZS_SUCCESS;
}//zwrite

ZStatus
ZSocket::zclose(ZaiErrors *pErrorLog)
{
    errno=0;
    if (close(Fd) < 0) {
        Fd = -1;
        pErrorLog->createErrnoZException(errno,
                                         _GET_FUNCTION_NAME_,
                                         ZS_SOCKERROR,
                                         Severity_Severe,
                                         "Error while closing socket");
 /*       ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKERROR,
                            Severity_Severe,
                            " error while closing socket");
*/
        return ZS_SOCKERROR;
        }

//    PMS.reset();
    Fd = -1;
//    Active=false;
    return ZS_SUCCESS;
}// zclose

ZStatus
ZSocket::zshutdown(void)
{
    if (shutdown(Fd,SHUT_RDWR)!=0)
                {
                Fd = -1;
/*                ZException.getErrno(-1,
                                    _GET_FUNCTION_NAME_,
                                    ZS_SOCKERROR,
                                    Severity_Severe,
                                    " error while shutting socket down");*/
                return ZS_SOCKERROR;
                }
//    PMS.reset();
    Fd = -1;
//    Active=false;
    return ZS_SUCCESS;
}// zshutdown





/** @see signal management */

/**
 * @brief registerBrokenPipe  this routine registers a handler for SIGPIPE (broken pipe) signal with an optional cancellation routine that will be called when a SIGPIPE is emitted.
 * @param userCatchBrokenPipe
 * @param pCancel
 * @return
 */
void
ZSocket::registerBrokenPipe(__sighandler_t CatchBrokenPipe)
{
__sighandler_t wB;
    errno=0;
    wB= signal(SIGPIPE, CatchBrokenPipe);
    if (wB==SIG_ERR)
            {
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SYSTEMERROR,
                                Severity_Fatal,
                                " Error when registering SIGPIPE error handler");
            ZException.exit_abort();
            }
    return ;
}//registerBrokenPipe




utf8VaryingString ZSocket::getEffectiveServiceName()
{
  if (!isActive())
    return utf8VaryingString("<no connection>");
  utf8VaryingString wHost;
  utf8VaryingString wService;
  wHost.clear();
  wService.clear();
  int wRet=getnameinfo(SockAddr,sizeof(sockaddr),
                       (char*)wHost.toCChar(), wHost.ByteSize,
                       (char*)wService.toCChar(),wService.ByteSize,
                        NI_NAMEREQD);
  if (wRet==0)
    {
    wHost += ":";
    wHost += wService;
    return wHost;
    }
  return utf8VaryingString("<errored host name>");
}
int ZSocket::getEffectivePort()
{
  if (!isActive())
    return -1;
  return (int)AddressIPV4->sin_port;
}
utf8VaryingString ZSocket::getEffectiveHostName()
{
  if (!isActive())
    return utf8VaryingString("<no connection>");
  utf8VaryingString wHost;
  utf8VaryingString wService;
  wHost.clear();
  wService.clear();
  int wRet=getnameinfo(SockAddr,sizeof(sockaddr),
      (char*)wHost.toCChar(), wHost.ByteSize,
      (char*)wService.toCChar(),wService.ByteSize,
      NI_NAMEREQD);
  if (wRet==0)
    return wHost;

  return utf8VaryingString("<errored host name>");
}
utf8VaryingString ZSocket::getEffectiveIPAddress()
{
  if (!isActive())
    return utf8VaryingString("<no connection>");
  utf8VaryingString wHost;
  utf8VaryingString wService;
  wHost.clear();
  wService.clear();
  int wRet=getnameinfo(SockAddr,sizeof(sockaddr),
      (char*)wHost.toCChar(), wHost.ByteSize,
      (char*)wService.toCChar(),wService.ByteSize,
      NI_NUMERICHOST|NI_NUMERICSERV);
  if (wRet==0)
    {
    wHost += ":";
    wHost += wService;
    return wHost;
    }
  return utf8VaryingString("<errored host name and/or port name>");
}



int
ZSocket::searchPort (int pBasePort , int pMaxPort)
{

  fprintf(stdout,"ZSocket::searchPort-I-START Search for available port starting at port <%d> up to <%d>.\n",
          pBasePort,pMaxPort);

  utf8VaryingString wHost="";
  ZStatus wSt=ZS_ERROR;

  wSt=zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
            pBasePort,       // for pPort
            AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
            AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
            -1,          // NonBlocking : no option (default value : blocking socket)
            -1,         // no read timeout  (default value)
            -1);        // no write timeout (default value)

  while ((wSt!=ZS_SUCCESS)&&(pBasePort < pMaxPort))
  {
    pBasePort++;
    wSt= zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
                pBasePort,       // for pPort
                AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                -1,          // NonBlocking : no option (default value : blocking socket)
                -1,         // no read timeout  (default value)
                -1);        // no write timeout (default value)
  }
  if (wSt!=ZS_SUCCESS)
  {
    ZException.addToLast(" while setting up server socket");
    return -1;
  }
  fprintf (stdout,"found available port <%d>\n",pBasePort);
  zshutdown();
  return pBasePort;
}

} // namepace zbs



/**
 * @brief resetSignals reset signals handlers to their default
 */
void
resetSignals(void)
{
    signal(SIGPIPE, SIG_DFL);
    //    signal(serverCancellationSignal, SIG_DFL);
    return;
}//resetSignals


//  End signals


void
cleanAddrinfo_chain (struct addrinfo* pAddrinfo_chain)
{
    // NO: this is desallocating memory not allocated by this program
    /*    struct addrinfo* wAddrinfo = pAddrinfo_chain ;
    struct addrinfo* wAI=nullptr;
    while (wAddrinfo!=nullptr)
        {
        wAI=wAddrinfo->ai_next ;
        freeaddrinfo(wAddrinfo);
        wAddrinfo = wAI ;
        }*/
    return;
}


#endif // ZSOCKET_CPP
