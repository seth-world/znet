#ifndef ZBASESOCKET_CPP
#define ZBASESOCKET_CPP

/** @file zbasesocket.h  Implements ZBase protocol for socket */

#include <zbasenet/zbasesocket.h>
#include <ztoolset/zexceptionmin.h>

#include <zbasenet/zsocket.h>

#ifdef __USE_LINUX__
#include <fcntl.h> // for setting / adding options to socket
#endif // __USE_LINUX__

using namespace zbs;


ZBaseSocket::ZBaseSocket() {}

/**
 * @brief ZBaseSocket::zsetup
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
 * @param pNonBlocking defines wether socket has to be blocking (false) or non blocking (true)
 * @return
 */


//-------------Read and write operations-----------------------------------

/**
 * @brief ZBaseSocket::zread reads the socket according ZBase protocol
 *    and returns a ZDataBuffer containing the read content.
 * NB: each socket read or write is prefixed with a ssize_t with the length of the data content.
 * @param[out] pBuffer data read
 * @return a ZStatus set to ZS_SUCCESS if OK or ZS_READERROR in case of IO error (ZException is positionned)
 */
ZStatus
ZBaseSocket::zbaseread (ZDataBuffer &pBuffer, ZaiErrors *pErrorLog)
{
ssize_t wBufferSize=0, wSizeRead=0;
size_t wSizeCum;
ZStatus wSt=ZS_READTIMEOUT;

/* zbase protocol says : first transmit size of data to be read (wBufferSize) - then transmit data */
    wSt=_read(&wBufferSize,sizeof(wBufferSize), wSizeRead,pErrorLog);

    if (wSt==ZS_SOCKISCLOSED) {
        pErrorLog->createZException(_GET_FUNCTION_NAME_,
                                    ZS_SOCKISCLOSED,
                                    Severity_Error,
                                    "Remote host closed the connection while trying to read from him");
        /*
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_SOCKISCLOSED,
                                  Severity_Error,
                                  "Remote host closed the connection while trying to read from him");

            if (__ZNETVERBOSE__)
                {
                 fprintf(stdout,
                         "%s>> eof(ZS_SOCKISCLOSED) found while reading from socket\n",_GET_FUNCTION_NAME_);
        */
    } // if (wSt==ZS_SOCKISCLOSED)

    if (wSt!=ZS_SUCCESS)
                return wSt;

    wSizeCum= wBufferSize;
    pBuffer.allocate(wBufferSize);
    wSt=_read(pBuffer.Data,pBuffer.Size,wSizeRead,pErrorLog);
    if (wSt!=ZS_SUCCESS)
      return wSt;
    if (wSizeRead==wBufferSize)
      return wSt;
    wSizeCum -= wSizeRead;
    pBuffer.truncate(wSizeRead);
    ZDataBuffer wP;
    wP.allocate(wSizeCum);
    wSt=_read(wP.Data,wP.Size, wSizeRead,pErrorLog);
    while ((wSt==ZS_SUCCESS)&&(wSizeCum > 0))
    {
      wSizeCum-=wSizeRead;
      wP.truncate(wSizeRead);
      pBuffer.appendData(wP);
      if (wSizeCum <=0)
        break;
      wP.allocate(wSizeCum);
      wSt=_read(wP.Data,wP.Size, wSizeRead,pErrorLog);
    }
    return wSt;
}// zread

ZStatus
ZBaseSocket::zbaseread (utf8VaryingString &pBuffer,ZaiErrors* pErrorLog)
{
  NetSize_type wNetSize;
  ssize_t wBufferSize=0, wSizeRead=0;
  size_t wSizeCum;
  ZStatus wSt=ZS_READTIMEOUT;

  /* zbase protocol says : first transmit size of data to be read (wBufferSize) - then transmit data */
  wSt=_read(&wNetSize,sizeof(NetSize_type), wSizeRead,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  wSizeCum=wBufferSize = ntohl(wNetSize);
  pBuffer.allocateBytes(wBufferSize);
  wSt=_read(pBuffer.Data,pBuffer.ByteSize,wSizeRead,pErrorLog);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  if (wSizeRead==wBufferSize)
    return wSt;
  wSizeCum -= wSizeRead;
  pBuffer.truncate(wSizeRead);
  utf8VaryingString wP;
  wP.allocateBytes(wSizeCum);
  wSt=_read(wP.Data,wP.ByteSize, wSizeRead,pErrorLog);
  while ((wSt==ZS_SUCCESS)&&(wSizeCum > 0))
  {
    wSizeCum-=wSizeRead;
    wP.truncate(wSizeRead);
    pBuffer.add(wP);
    if (wSizeCum <=0)
      break;
    wP.allocateBytes(wSizeCum);
    wSt=_read(wP.Data,wP.ByteSize, wSizeRead,pErrorLog);
  }
  return wSt;
}// zread



/**
 * @brief ZBaseSocket::zbasewrite writes a ZDataBuffer content to a socket according zbase protocol
 * first the size is sent  (ssize_t)
 * then ZDataBuffer full content
 * Data is always prefixed with size of following data
 * @param pBuffer
 * @return  a ZStatus set to ZS_SUCCESS if OK or ZS_WRITEERROR in case of IO error or if size written does not match size to write
 */
ZStatus
ZBaseSocket::zbasewrite (const ZDataBuffer &pBuffer,ZaiErrors* pErrorLog)
{
ssize_t wSizeWritten;
NetSize_type wNetSize;
ZStatus wSt=ZS_WRITETIMEOUT;

    wNetSize=htonl((NetSize_type) pBuffer.Size);

    wSt=_write(&wNetSize,sizeof(NetSize_type),wSizeWritten,pErrorLog);

    if (wSt!=ZS_SUCCESS)
            return wSt;
    return _write(pBuffer.Data,pBuffer.Size,wSizeWritten,pErrorLog);

}//zwrite


/**
 * @brief ZBaseSocket::zwrite writes an utf8VaryingString content to a socket according zbase protocol
 * first the size is sent  (ssize_t)
 * then ZDataBuffer full content
 * Data is always prefixed with size of following data
 * @param pBuffer
 * @return  a ZStatus set to ZS_SUCCESS if OK or ZS_WRITEERROR in case of IO error or if size written does not match size to write
 */
ZStatus
ZBaseSocket::zbasewrite (const utf8VaryingString &pBuffer, ZaiErrors *pErrorLog)
{
  ssize_t wSizeWritten;
  NetSize_type wNetSize;
  ZStatus wSt=ZS_WRITETIMEOUT;

  wNetSize=htonl((NetSize_type) pBuffer.ByteSize);

  wSt=_write(&wNetSize,sizeof(NetSize_type),wSizeWritten,pErrorLog);

  if (wSt!=ZS_SUCCESS)
    return wSt;
  return _write(pBuffer.Data,pBuffer.ByteSize,wSizeWritten,pErrorLog);

}//zwrite




#endif // ZBASESOCKET_CPP
