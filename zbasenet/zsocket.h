#ifndef ZSOCKET_H
#define ZSOCKET_H

#include <config/zconfig_network.h>

#include<stdio.h>
#include<string.h>    //strlen
#include <netdb.h>
#include<arpa/inet.h> //inet_addr
#include<sys/socket.h>

#include<unistd.h>    //write

#include "ztoolset/utfvaryingstring.h"
#include "ztoolset/zarray.h"
#include "zthread/zthread.h"
#include "ztoolset/ztimer.h"

#include "zbasenet/znetcommon.h"
#include "zbasenet/znetpms.h"

#include "ztoolset/zaierrors.h"




#ifdef __USE_WINDOWS__
typedef handle SOCKET SOCKET_DESCRIPTOR_TYPE;
#define  EWOULDBLOCK WSAEWOULDBLOCK
#else
typedef int SOCKET_DESCRIPTOR_TYPE;
#endif // __USE_WINDOWS__


#ifndef ZSOCKET_CPP
extern const char* IPV4LoopBack ;
extern const char* IPV6LoopBack ;

//const int ZFileServerPort = 36500;
//const int ZJournalPort =  36510;
extern const char* ZFileServerPort;
extern const char* ZJournalPort ;
extern const char* IPV4Host;

#endif
/*
ZStatus
ZAuthenticate_base(ZDataBuffer &pUsername,ZDataBuffer &pPassword);

#ifdef __USE_LDAP__
ZStatus
ZAuthenticate_LDAP(const char* pLDAPHostName,const int pLDAPPort,ZDataBuffer& pDomain,ZDataBuffer &pUsername,ZDataBuffer &pPassword);
#endif // __USE_LDAP__
*/

/* Signals management
 --------------------
 @note with debug you have to tell gdb to pass signal to running processes using instructions :

handle SIGUSER1 pass nostop noprint
handle SIGUSER2 pass nostop noprint
handle SIGPIPE pass nostop noprint

For Qt Creator, these instructions are set in menu <tools><options><gdb>
then two windows
<additional startup commands>
or
<additional attach commands> if you attach to a gdbserver

  3 cases :
    - SIGPIPE signal management (broken pipe):
    signal must be inactivated using signal(SIGPIPE,SIG_IGN) instruction in the main Process (not in a Thread).
    Broken pipe error is managed during read/write operations managed with status returned.

    - 2 user chosen signals (beware the nature of the chosen signal) :
        . for sending a signal to server saying the whole server must cancel or shutdown.
        by default server cancelling signal is SIGUSR1 (user defined signal number 1)
        . for sending a signal from server to client thread saying client thread must cancel or shutdown
        by default client cancelling signal is SIGUSR2

*/

typedef void (*ZCancellationFunctor)(int)  ;

/*
static int serverCancellationSignal=-1;

static ZCancellationFunctor ZSocketCancellation=nullptr;
*/
//static ZStatus registerBrokenPipe(__sighandler_t userCatchBrokenPipe );


//static ZThread_Id serverProcessid;

//static ZStatus cancelRequest (ZThread_Id_type pProcessid);

void resetSignals(void);

#ifdef __USE_WINDOWS__
typedef handle SOCKET SOCKET_DESCRIPTOR_TYPE;
#else
typedef int SOCKET_DESCRIPTOR_TYPE;
#endif // __USE_WINDOWS__

namespace zbs {

class ZSocket
{
public:
    ZSocket() ;
    ~ZSocket(void)
    {
      if ( Fd >=0 )
        zshutdown();
      if (SocketPMS)
        delete SocketPMS;
      return;
    }

    ZStatus _singleSetup(sockaddr_in6* pAddressBulk, const ssize_t pAddressLen);

    ZStatus zsetup(const utf8VaryingString &pNode,
                   int pPort,
                   int pFamily,
                   int pFlag,
                   bool pNonBlocking=false,
                   int pReadTimeout=-1,
                   int pWriteTimeout=-1,
                   ZaiErrors *pErrorLog=nullptr);

    int searchPort (int pBasePort , int pMaxPort);

    ZStatus zconnect();

    /** @brief zread() read from socket pSizeToRead bytes and put them into pBuf.
     * pBuf must have been allocated with pSizeToRead bytes before calling this routine.
     * Effective number of bytes read is returned into pSizeRead.
     */
   ZStatus _read (void *pBuf, const ssize_t pSizeToRead, ssize_t &pSizeRead, ZaiErrors *pErrorLog);

/** @brief zread() read from socket pSizeToRead characters and sets pBuffer with result.
 *                  if number of bytes are less than pSizeToRead, pBuffer is truncated to size read
 */
    ZStatus zread(ZDataBuffer& pBuffer,size_t pSizeToRead, ZaiErrors *pErrorLog);

    ZStatus zread(utf8VaryingString& pBuffer, size_t pSizeToRead, ZaiErrors *pErrorLog);

    ZStatus _write (const void *pBuf, const ssize_t pSizeToWrite, ssize_t &pSizeWritten, ZaiErrors *pErrorLog);
    ZStatus zwrite (const ZDataBuffer& pBuffer, ssize_t &pSizeWritten, ZaiErrors *pErrorLog);
    ZStatus zwrite (const utf8VaryingString& pBuffer, ssize_t &pSizeWritten, ZaiErrors *pErrorLog);

    ZStatus zclose(ZaiErrors *pErrorLog);
    ZStatus zshutdown(void);

    bool isActive(void) {return Fd!=-1;}

    struct sockaddr_in6 _getAddressBulk(void) {return AddressBulk;}
    ssize_t _getAddressLen(void) {return AddressLen;}
    void registerBrokenPipe(__sighandler_t CatchBrokenPipe);

/* real values while requested values are store within HostName and Port */
    utf8VaryingString getEffectiveHostName();
    utf8VaryingString getEffectiveIPAddress();
    int getEffectivePort();
    utf8VaryingString getEffectiveServiceName();

    ZStatus setNonBlocking(bool pOption);

    /** @brief setSocketPerformance sets socket performance monitoring on/off */
    void setSocketPerformance(bool pOnOff);

    void setFd(SOCKET_DESCRIPTOR_TYPE  pFd) { Fd = pFd; }

#ifdef __USE_LINUX__
    ZStatus setOption (int pOption);
    ZStatus addOption (int pOption);
#endif // __USE_LINUX__

public:
    SOCKET_DESCRIPTOR_TYPE  Fd=-1;
    in_port_t               NetPort=-1;

//    ZHostAddressType    HostAddressType=ZHAT_Nothing ;
    int                 Family=-1;
    in_addr_t           NetAddress;
    ssize_t             AddressLen=-1;

    struct sockaddr_in6 AddressBulk;
    struct sockaddr_in  *AddressIPV4=(sockaddr_in*)&AddressBulk;
    struct sockaddr_in6 *AddressIPV6=&AddressBulk;
    struct sockaddr *SockAddr = (struct sockaddr*)&AddressBulk;

    bool        PerfFlag=false; /* performance monitoring flag*/
    ZSocketPMS* SocketPMS=nullptr;  /* performance monitor data */

    int                     Port;     /* requested port */
    utf8VaryingString       HostName; /* requested host name */

//    ZSocketMetaType SocketType=ZSMT_Other; /* protocol for socket : ZBase, smtp, none */

};// ZSocket





} // namespace zbs

void cleanAddrinfo_chain (addrinfo *pAddrinfo_chain);



#endif // ZSOCKET_H
