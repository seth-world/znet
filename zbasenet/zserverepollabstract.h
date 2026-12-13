#ifndef ZSERVEREPOLLABSTRACT_H
#define ZSERVEREPOLLABSTRACT_H

#ifdef __ZTHREAD_AUTOMATIC__
#undef __ZTHREAD_AUTOMATIC__
#endif


#include <sys/socket.h>
#include <sys/epoll.h>
#include <netdb.h>

#include "ztoolset/zerror.h"
#include "zthread/zthread.h"
#include "ztoolset/utfvaryingstring.h"

#include "zbasenet/znetcommon.h"
#include "zbasenet/znetauthenticate.h"
#include "ztoolset/ztime.h"
#include "zbasenet/znetpms.h"


/* to be removed when template */
#include "zbasenet/zserversocket.h"
#include "zbasenet/zclientsocket.h"

#include "zclientinfo.h"

/* end to be removed */

#ifdef __USE_WINDOWS__
typedef handle SOCKET SOCKET_DESCRIPTOR_TYPE;
#else
typedef int SOCKET_DESCRIPTOR_TYPE;
#endif // __USE_WINDOWS__

//#include "zconsoleepoll.h"

/**
 * clientCancelCallback  is a static function of method that takes as argument a ZArgList with one element.
 *  ZArgList[0] will contain a pointer to the client socket.
 */
typedef ZStatus   (*clientCancelCallback) (zbs::ZArgList*);
typedef ZStatus   (*serverCancelCallback) (void);

namespace zbs {


class ZServerEpoll;
class ZConsoleEpoll;

static ZStatus runCore(ZServerEpoll *wServer);
static ZStatus runServerThread(ZArgList *pArglist);
static ZStatus runClientThread(ZArgList *pArgList);
/*
static ZStatus runConsoleCore(ZConsoleEpoll *wServer);
static ZStatus runConsoleServerThread(ZArgList *pArglist);
static ZStatus runConsoleThread(ZArgList *pArgList);
*/
ZStatus runConsoleClientThread(ZArgList *pArgList);



//class ZThread;
#ifdef __COMMENT__

/** @brief clientInfo  Each client is being associated with one client socket and one thread */
template <typename  _ClientSocketType>
class ZClientInfo
{
public:
    ZClientInfo() {}
    ZClientInfo(_ClientSocketType* pSocket,ZThread* pThread) {_Socket=pSocket ; _Thread=pThread ; }
    ZClientInfo (_ClientSocketType* pSocket) {_Socket=pSocket ; }
    ~ZClientInfo() {
    }
    ZClientInfo(const ZClientInfo& pIn) {copyFrom(pIn); }

    ZClientInfo& copyFrom(const ZClientInfo& pIn) { _Socket=pIn._Socket; _Thread = pIn._Thread; return *this;}
    ZClientInfo& operator = (const ZClientInfo& pIn) { return copyFrom(pIn); }

    void setSocket(_ClientSocketType* pSocket) {_Socket=pSocket ;}
    void setThread(ZThread_Id& pId) {_Thread=pId ;}

    bool hasThread() { return _Thread != nullptr; }
    bool hasSocket() { return _Socket != nullptr; }

    _ClientSocketType* createSocketFromFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        _Socket = new _ClientSocketType;
        _Socket->AddressLen = sizeof(_Socket->AddressBulk);
        _Socket->Fd = pFd;
        return _Socket;
    }

    bool hasThreadId(ZThread_Id& pId)
    {
        if (_Thread==nullptr )
            return false;
        return pId ==_Thread->getId() ;
    }
    bool hasSocketFd (SOCKET_DESCRIPTOR_TYPE pFd)
    {
        if (_Socket==nullptr )
            return false;
        return pFd ==_Socket->Fd ;
    }
    ZThreadState_type getState()
    {
        if (_Thread==nullptr)
            return ZTHS_Nothing;
        return _Thread->getState();
    }
    void terminateRequest()
    {
        if (_Thread!=nullptr) {
            if ((_Thread->getState() == ZTHS_Terminated )||(_Thread->getState() < ZTHS_Active))
                fprintf (stderr,"clientInfo::terminateRequest-W Sending terminate signal to a non active ZThread. State is <%s>.\n",
                        decode_ZTHS(_Thread->getState()));
            _Thread->addTerminateEvent();
            return;
        }

        fprintf (stderr,"clientInfo::terminateRequest-E Sending signal to a null ZThread.\n");
    }
    void cancelRequest()
    {
        if (_Thread!=nullptr) {
            if ((_Thread->getState() == ZTHS_Terminated )||(_Thread->getState() < ZTHS_Active))
                fprintf (stderr,"clientInfo::cancelRequest-W Sending signal to a non active ZThread. State is <%s>.\n",
                        decode_ZTHS(_Thread->getState()));

            _Thread->cancelRequest();
            return;
        }
        fprintf (stderr,"clientInfo::cancelRequest-E Sending signal to a null ZThread.\n");
    }
    void wakeup()
    {
        if (_Thread==nullptr) {
            fprintf (stderr,"clientInfo::wakeup-E Sending wakeup signal to a null ZThread.\n");
            return ;
        }
        _Thread->wakeup();
    }
    /** @brief stopAndDelete
     *      stop thread,
     *      shutdown socket,
     *      delete thread instance,
     *      delete socket instance,
     *      delete clientInfo instance,
     */
    void stopAndDelete ()
    {
        if (_Thread!=nullptr) {
            _Thread->addTerminateEvent();
            int wi = 0;
            for (; (wi < 3) && (_Thread->getState()!=ZTHS_Terminated) ; wi++) {
                zsleep (500);
            }
            if (wi==3) {
                _Thread->kill(); // manages mutex lock/unlock
                if (__ZNETVERBOSE__)
                    fprintf(stdout,
                            "%s>> Client thread <%ld> <%s> was not responding before timeout. It has been killed.\n",
                            _GET_FUNCTION_NAME_,
                            _Thread->getId().get_Native_Handle(),
                            _Thread->getIdentity());

            }
            else {
                if (__ZNETVERBOSE__) {
                        fprintf(stdout, "%s>> Client thread id <%ld> identification <%s> has been normally terminated.\n",
                                _GET_FUNCTION_NAME_,
                                _Thread->getId().get_Native_Handle(),
                                _Thread->getIdentity());
                }
            }
            delete _Thread;
        } // if (_Thread!=nullptr)

        if (_Socket!=nullptr) {
            _Socket->zshutdown();
            delete _Socket;
        }
        return;
    } // stopAndDelete

    void sleepRequest(const unsigned long pMilliseconds) { _Thread->sleepRequest(pMilliseconds); }


    ZClientDescription getDescription()
    {
        ZClientDescription wRet;
        wRet._ThreadId = _Thread->getId();
        wRet._ProcessId = _Thread->getProcessId();
        wRet._Priority = _Thread->getPriority();
        wRet._State = _Thread->getState();
        wRet._Type = _Thread->getType();
        return wRet;
    }

    _ClientSocketType*  _Socket=nullptr;
    ZThread*            _Thread=nullptr;

};

template <class _ClientSocketType>
/**
 * @brief The ZClientSocketArray class this ZArray contains pointers to any non terminated client socket that are managed by the server.
 *  It contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type
 */
class ZClientInfoArray : public ZArray<ZClientInfo<_ClientSocketType>*>
{
public:
    ZClientInfoArray() {}
    ~ZClientInfoArray()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        while (ZArray<ZClientInfo<_ClientSocketType>*>::size())
            delete ZArray<ZClientInfo<_ClientSocketType>*>::popR();
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
    }

    bool hasThread(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::hasThread-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->hasThread();
    }
    bool hasSocket(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::hasSocket-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->hasSocket();
    }

    void lockBlock()
    {
      ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
    }

    void unLock()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
    }

    ZClientInfo<_ClientSocketType>* getByThread(const ZThread_Id& pId)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasThreadId(pId))
                return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi);
        }
        return nullptr;
    }

    ZClientInfo<_ClientSocketType>* getBySocketFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasSocketFd(pFd))
                return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi);
        }
        return nullptr;
    }

    int idxByThread(ZThread_Id& pId)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasThreadId(pId)) {
                return wi ;
            }
        }
        return -1;
    }

    int idxBySocketFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasSocketFd(pFd)) {
                return wi;
            }
        }
        return -1;
    }

    long pop()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::last();
        long wRet = ZArray<ZClientInfo<_ClientSocketType>*>::pop();
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
        return wRet;
    }
    long removeAt(long pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::removeAt-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::at(pIdx);
        long wRet = ZArray<ZClientInfo<_ClientSocketType>*>::erase(pIdx);
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
        return wRet;
    }

    ZThreadState_type getState(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::getState-E-OUTBND index %d out of bound.n",pIdx);
            return ZTHS_Nothing;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->getState();
    }
    void cancelRequest(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::cancelRequest-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->cancelRequest();
    }

    void wakeup(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::wakeup-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->wakeup();
    }
    /** @brief deleteAndRemove
     *      stop thread,
     *      shutdown socket,
     *      delete thread instance,
     *      delete socket instance,
     *      delete ZClientInfo instance,
     *      remove rank
     */
    void deleteAndRemove(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::deleteAndRemove-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->stopAndDelete();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx);
        ZArray<ZClientInfo<_ClientSocketType>*>::remove(pIdx);
    }
};
#endif // __COMMENT__

#ifdef __DEPRECATED__
template <class _ClientSocketType>
/**
 * @brief The ZClientSocketArray class this ZArray contains pointers to any non terminated client socket that are managed by the server.
 *  It contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type
 */
class ZClientSocketArray : public ZArray<_ClientSocketType*>
{
public:

    long pop() { delete ZArray<_ClientSocketType*>::last();return _Base::pop();}
};

#endif
/**
 * @brief The ZServerSelectBase class template object with 2 sockets types :
 *  - _ServerSocketType : main object class that ZServerSelectBase is derived from.
 * This class owns zlisten() and zaccept() methods
 *  Could be
 *      · ZServerSocket
 *      . ZSSLServerSocket
 *  - _ClientSocketType : base socket object class to be generated when a new client connection occurs
 *  (Not to be confused with ZClientSocket or ZSSLClientSocket : these classes manage the connection TO the server as a client)
 *  This class overloads zread() method to integrate wait() and event queue processing before reading the socket.
 *  Could be
 *      · ZSocketSelect
 *      . ZSSLSocketSelect
 *
 *  This template manage base connections and DOES NOT manage SSL.
 *
 *  To be used, it shall be derived to
 *  - ZServerSelect             : creates a server for managing base clients connections
 *  - ZSSLServerSelect          : creates a server for managing SSL clients connections (derived from ZSSLBase object)
 *
 *
 */
#ifdef __TEMPLATE__
template <class _ClientSocketType,class _ServerSocketType>
class ZServerEpollAbstract : public _ServerSocketType
#else
class ZServerEpollAbstract : public ZServerSocket
#endif
{
//    friend class ZConsoleEpoll;
public:
//    ZServerEpollAbstract() : _ServerSocketType() {}
    ZServerEpollAbstract(void* pServerEpoll,bool pIsConsole=false) : ZServerSocket()
    {
        isConsole = pIsConsole;
        ServerEpoll = pServerEpoll;
    }

    ZServerEpollAbstract(const ZServerEpollAbstract&) = delete ;

    ~ZServerEpollAbstract(void)
    {
        if (ServerThread) delete ServerThread;
        if (ServerPMS) delete ServerPMS;
    }
    void* ServerEpoll=nullptr;   /* either ZServerEpoll object or ZConsoleEpoll if console */
    bool isConsole=false;
/*
    ZServerEpollAbstract(const ZServerEpollAbstract& pIn) {_copyFrom(pIn);}

    ZServerEpollAbstract& _copyFrom (const ZServerEpollAbstract& pIn)
    {
        return *this;
    }
*/
 //   typedef _ServerSocketType _Base;

/** @brief searchPort searches for an available port that may accept connection in order to be the server port */

    int searchPort (int pBasePort, int pMaxPort);

    ZStatus serverSetup(int pPort,                                          // port (ascii format) to listen on
                        int pFamily,                                        // socket family : INET or INET_6
                        ZAuthMethod_type            pAuthType,              // if pAuthType NOT equals ZAUT_Specific then pAuthenticate must be nullptr (disguarded)
                        ZApplicationClient_Functor  pUserFunction,          // mandatory
                        clientCancelCallback        pClientCancelRoutine,   // nullptr means : non cancel routine
                        ZAuthenticate_Functor       pAuthenticate=nullptr,  // custom authentication routine. Required if pAuthType equals ZAUT_Specific
//----------------for server socket & select ---------------------------------------------------------------
                        const int                   pMaxConnections =SOMAXCONN,
                        const int                   pEpollTimeout =__SERVERSELECTTIMEOUT_MILLISECONDS__, // mandatory - Cannot be -1
//----------------for created client sockets---------------------------------------------------------
                        const bool                  pNonBlocking = false,                                // true to generate non blocking client sockets
                        const int                   pReadTimeout=__SERVERREADTIMEOUT_MILLISECONDS__,      // if non blocking socket, then not necessary
                        const int                   pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__);  // if non blocking socket, then not necessary

    ZStatus serverSetup (int             pPort,
                        int              pFamily,
                        ZRunThread            pRunThreadFunction,
                        clientCancelCallback  pClientCancelRoutine,
                        //----------------for server socket & select ---------------------------------------------------------------
                        const int pMaxConnections=SOMAXCONN,
                        const int pEpollTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__,   // mandatory - Cannot be -1
                        //----------------for created client sockets---------------------------------------------------------
                        const bool pNonBlocking = false,                                // true to generate non blocking client sockets
                        const int pReadTimeout=__SERVERREADTIMEOUT_MILLISECONDS__,      // if non blocking socket, then not necessary
                        const int pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__);

    /* __WAITING__

    ZStatus run(const int pMaxConnections=-1);
    */
//    ZStatus handleNewConnection(_ClientSocketType& pClientSocket);   // managed with zserverselect and zsslserverselect





    /** cleans closed clients contexts */
    void manageEndedClients ();


    ZStatus zstartServer();

    ZStatus zlisten(long pMaxConnections) {return ZServerSocket::zlisten(pMaxConnections);}

//    static ZStatus runCore(ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>* wServer);

    // in thread routines

    static ZStatus runCore(ZServerEpollAbstract* wServer);
    static ZStatus runServerThread(ZArgList *pArglist);
    static ZStatus runClientThread(ZArgList *pArgList);

//    static ZStatus defaultRunThread(ZArgList *pArgList);

//    static ZStatus handleNewConnection(ZServerEpollAbstract *wServer, ZBaseSocket *pSocket);
    ZStatus handleNewConnection(ZBaseSocket *pSocket, ZaiErrors *pErrorLog);


    // in thread routine : cancel all active threads and quit server
    ZStatus zserverInThreadShutdown(void) ;


    ZStatus run_mainProcess(void);

    // out thread routine : send cancel to server thread if any then delete _thread
    ZStatus zserverShutdown(void) ;


    ZStatus removeFDFromEpoll(SOCKET_DESCRIPTOR_TYPE pFd);

    ZStatus clearOneClientData(ZThread_Id &pId);

    void stopAllClients(void);

    utf8VaryingString getPMSreportAll();
    utf8VaryingString getPMSreportClient(long pRank);

    utf8VaryingString _PMSreportClientCore(long pRank);

//    int getSocketFamily(void) {return _ServerSocketType::Family;}

    int getSocketFamily(void) {return ZServerSocket::Family; }

    ZAuthMethod_type getAuthType(void) {return AuthType;}

    void cancelOneClientFromServer(long pClientRank);

    void sendCancelToClient(long pClientRank);
    void verifyClientAndKill(long pClientRank);
#ifdef __DEPRECATED__
    void    registerServerCancellation(const int pServerSignal,
                                       const int pClientSignal,
                                       unsigned int pTimeout,
                                       userServerCancelRoutine pServerCancelRoutine,
                                       userClientCancelRoutine pClientCancelRoutine);
    void    cancelServer(int pSignal);
    void    cancelClient(int pSignal);
#endif // __DEPRECATED__
    void    registerServerCancellation(serverCancelCallback pServerCancelRoutine );
    void    registerClientCancellation(clientCancelCallback pClientCancelRoutine );

//-------specific to select operations--------------



    bool join()
    {
        if(ServerThread==nullptr)
            return false;
        return ServerThread->join();
    }
    bool detach()
    {
        if(ServerThread==nullptr)
            return false;
        return ServerThread->detach();
    }
    void cancelRequest()
    {
        if(ServerThread==nullptr)
            return ;
        ServerThread->cancelRequest();
        return ;
    }
//protected:
    ZAuthMethod_type            AuthType=ZAUT_Nothing ; // Authentication type : will define what authentication routine will be called
    ZAuthenticate_Functor       Authenticate=nullptr;   // nullptr in most of the cases.Specific authentication routine address. Must give ZS_SUCCESS if ok or ZS_AUTHINV if not

//    ZArray<ZThread*>                        ClientThreads;

//    ZClientSocketArray<_ClientSocketType>   ClientSockets;

//    ZClientSocketArray<ZClientSocket>   ClientSockets;
//   ZArray<int>                             SocketFds;

    ZClientInfoArray<ZBaseSocket>   _ClientInfoArray;

    long                            MaxConnections=1;   // maximum number of clients accepted by server. defaulted to 1

    ZApplicationClient_Functor      UserFunction=nullptr;// client routine for processing one client transaction

    ZRunThread                      RunThread=nullptr;

    SOCKET_DESCRIPTOR_TYPE          epollFd=-1;

    timeval                 _EpollTimeout;      //! select timeout is mandatory and must be greater than zero
    bool                    NonBlocking=false;  //! Non blocking flag : true non blocking - false blocking
    long                    ReadTimeout=-1;     //! Read timeout -1 means NO TIMEOUT on read for created client sockets
    long                    WriteTimeout=-1;    //! Write timeout -1 means NO TIMEOUT on write for created client sockets

    clientCancelCallback     ClientCancelCallback=nullptr;
    serverCancelCallback     ServerCancelCallback=nullptr;

//---------Specific to select operations----------------------

//    ZMutex FDsetMtx;
//    int         HighestFD;  // contains the highest file descriptor value. must be used as (HighestFD + 1) as argument for select call.
//    fd_set      FDset;      // bits set for select



    /** @brief setServerPerformance sets server performance monitoring on/off */
    void setServerPerformance(bool pOnOff)
    {
      PerfFlag=pOnOff;
      if ((PerfFlag) && (ServerPMS==nullptr))
            ServerPMS = new ZServerPMS;

//      _ServerSocketType::setSocketPerformance(pOnOff);

      ZServerSocket::setSocketPerformance(pOnOff);
    }

    ZThread*    ServerThread=nullptr;
    int         Port;               /* server port */

    bool        PerfFlag=false;     /* performance monitoring flag*/
    ZServerPMS* ServerPMS=nullptr;  /* performance monitor data for servers*/

    bool        RunSwitch=false;

    static ZArray<ZThread*>             EndedThreads;

    ZaiErrors _ErrorLog;

    ZThreadState_type  ServerState=ZTHS_Active;
};// ZServerSelectBase


//static ZThreadState_type            ServerState=ZTHS_Active;

#ifdef __DEPRECATED__
/*
 * For cancelling clients' threads we cannot use pthread_cancel, as it refers to SIGCANCEL and should be common to both server and clients threads/process
 * So we must differienciate in trapping two kinds of signals : one for server object, the other one for clients threads
 */

#define     __SIG_CANCELSERVER__    SIGUSR1
#define     __SIG_CANCELCLIENT__    SIGUSR2
#define     __SIG_ABORT__           SIGINT

#define     __TIMEOUT_DEFAULT__     5
#endif // __DEPRECATED__




/* =============== ZServerEpollAbstract Template methods code=============================*/

/**
 * @brief ZServerSelectBase::serverSetup setup for the local server host socket (no host name specified)
 *
 * @param pPort             Port to listen to
 * @param pFamily           AF_INET for IPV4 - AF_INET6 for IPV6 or AF_UNSPEC either IPV6 or  IPV4
 * @param pAuthType         ZAuthMethod_type defining how to authenticate user
 * @param pUserFunction     User function : must be ZStatus (*ZClient_Functor)(_ClientSocketType*) a pointer to active client socket is given
 * @param pUserCancelFunction     User cancel function : must be ZStatus (*ZClient_Functor)(_ClientSocketType*) a pointer to active client socket is given
 *                          Called when client thread object is destroyed
 * @param pserverCancelFunction server cancel function : must be ZStatus (*Function) (void*) : called when server thread is destroyed
 * @param pAuthenticate     Specific authentication routine if any. nullptr otherwise (most of the case)
 * @param pMaxConnections   Maximum allowed connections number.
 * @param pSelectTimeout    mandatory Timeout in seconds for select to wait for sockets to be ready for input operation.
 *                          when this timeout is exhausted, server thread will process its event queue.
 *                          Defaulted to __SERVERSELECTTIMEOUT_MILLISECONDS__. It cannot be set to -1.
 * @param pNonBlocking      NonBlocking flag for created client socket.
 *                                  - true : created client sockets will be non blocking.
 *                                  - false : created client sockets will be blocking (default).
 * @param pReadTimeout      Timeout for reading socket in milliseconds. Defaulted to __SERVERREADTIMEOUT_MILLISECONDS__. -1 means infinite wait.
 * @param pWriteTimeout     Timeout for writing socket in milliseconds. Defaulted to __SERVERWRITETIMEOUT_MILLISECONDS__. -1 means infinite wait.
 * @return
 */

/*
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::serverSetup
                                            (int             pPort,
                                            int              pFamily,
                                            ZAuthMethod_type                pAuthType,
                                            ZApplicationClient_Functor      pUserFunction,
                                            clientCancelCallback            pClientCancelRoutine,
                                            ZAuthenticate_Functor           pAuthenticate, // =nullptr most of the case.Replaced by ZAuthMethod_type: excepted for specific authentication (ZAuthMethod_type ZAUT_Specific)
                                            const int        pMaxConnections,
                                            const int        pEpollTimeout,
                                            const bool       pNonBlocking,
                                            const int        pReadTimeout,
                                            const int        pWriteTimeout)
*/


ZStatus
ZServerEpollAbstract::serverSetup
                        (int             pPort,
                         int              pFamily,
                         ZAuthMethod_type                pAuthType,
                         ZApplicationClient_Functor      pUserFunction,
                         clientCancelCallback            pClientCancelRoutine,
                         ZAuthenticate_Functor           pAuthenticate, // =nullptr most of the case.Replaced by ZAuthMethod_type: excepted for specific authentication (ZAuthMethod_type ZAUT_Specific)
                         const int        pMaxConnections,
                         const int        pEpollTimeout,
                         const bool       pNonBlocking,
                         const int        pReadTimeout,
                         const int        pWriteTimeout)
{
ZStatus wSt;
int wRet=0;

    RunSwitch=false;
    Port=pPort;
    Authenticate=pAuthenticate;
    NonBlocking = pNonBlocking;
    MaxConnections = pMaxConnections;
    if (MaxConnections<0)
                {
                MaxConnections = SOMAXCONN ;
                }
    UserFunction = pUserFunction;
    ClientCancelCallback = pClientCancelRoutine;
    AuthType = pAuthType;
    if (pEpollTimeout<1)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_OUTBOUNDLOW,
                              Severity_Fatal,
                              "Epoll must have a value greater than 0 (cannot be 0 or negative)");
        ZException.exit_abort();
        }
    _EpollTimeout = ::setTimevalFromMicroSeconds(pEpollTimeout);
    ReadTimeout = pReadTimeout;
    WriteTimeout = pWriteTimeout;


    PerfFlag = __ZNETSERVERPERFORMANCE__;
    if (PerfFlag) {
        ServerPMS = new ZServerPMS;
    }

/* following is done within zsetup()
    Family = pFamily;
    Port = htons((in_port_t)pPort.toLong());
*/
    utf8VaryingString wHost="";
    /*
    wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty utf8VaryingString for current host (loopback)
                                   pPort,       // for pPort
                                   pFamily,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                   AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                   -1,          // NonBlocking : no option (default value : blocking socket)
                                   -1,         // no read timeout  (default value)
                                   -1);        // no write timeout (default value)
    */


    wSt=ZServerSocket::zsetup(wHost, // setup socket for current host : must be an empty utf8VaryingString for current host (loopback)
                                    pPort,       // for pPort
                                    pFamily,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                    AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                    -1,          // NonBlocking : no option (default value : blocking socket)
                                    -1,         // no read timeout  (default value)
                                    -1);        // no write timeout (default value)
    if (wSt!=ZS_SUCCESS)
            {
            ZException.addToLast(" while setting up server socket");
            return wSt;
            }
// setting socket reuse address option


    int wOptionValue = 1;
//    wRet=setsockopt(_ServerSocketType::Fd,SOL_SOCKET,SO_REUSEADDR,&wOptionValue,sizeof(wOptionValue));
    wRet=setsockopt(ZServerSocket::Fd,SOL_SOCKET,SO_REUSEADDR,&wOptionValue,sizeof(wOptionValue));
    if (wRet !=0)
        {
        ZException.getErrno(-1,
                       _GET_FUNCTION_NAME_,
                       ZS_SOCKSETUP,
                       Severity_Error,
                       "Cannot set option for socket");
        if (__ZNETVERBOSE__)
                fprintf(stderr,"%s>> Cannot set option for socket (SO_REUSEADDR)\n",_GET_FUNCTION_NAME_);
        return ZS_SOCKSETUP;
        }
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> Socket option is set to SO_REUSEADDR\n",_GET_FUNCTION_NAME_);

//-------------Bind---------------------------------
//    wRet=bind(_ServerSocketType::Fd,(struct sockaddr *)_ServerSocketType::SockAddr , _ServerSocketType::AddressLen);
    wRet=bind(ZServerSocket::Fd,(struct sockaddr *)ZServerSocket::SockAddr , ZServerSocket::AddressLen);

    if( wRet != 0)
            {
            ZException.getErrno(-1,      // search current errno : bind positions errno
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKSETUP,
                                Severity_Error,
                                "Cannot bind socket");
            return ZS_SOCKSETUP;
            }
    if (__ZNETVERBOSE__)
            fprintf(stderr,"%s>> Socket binded\n", _GET_FUNCTION_NAME_);

//====== No read or write timeout for server socket as it will only accept connections=============

    return ZS_SUCCESS;
} // serverSetup

/*
template<class _ClientSocketType,class _ServerSocketType>
int
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::searchPort (int pBasePort , int pMaxPort)

{

    utf8VaryingString wHost="";
    ZStatus wSt=ZS_ERROR;

    wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
                                    pBasePort,       // for pPort
                                    AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                    AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                    -1,          // NonBlocking : no option (default value : blocking socket)
                                    -1,         // no read timeout  (default value)
                                    -1);        // no write timeout (default value)

    while ((wSt!=ZS_SUCCESS)&&(pBasePort < pMaxPort)) {
      pBasePort++;
      wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
                                    pBasePort,       // for pPort
                                    AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                    AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                    -1,          // NonBlocking : no option (default value : blocking socket)
                                    -1,         // no read timeout  (default value)
                                    -1);        // no write timeout (default value)
      } // while
      if (wSt!=ZS_SUCCESS)
        {
        ZException.addToLast(" while setting up server socket");
        return -1;
        }
      fprintf (stdout,"ZServerEpollAbstract::searchPort found available port <%d>\n",pBasePort);
      return pBasePort;
} // ZServerEpollAbstract::searchPort

*/

int
ZServerEpollAbstract::searchPort (int pBasePort , int pMaxPort)
{

    utf8VaryingString wHost="";
    ZStatus wSt=ZS_ERROR;

    wSt=ZServerSocket::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
                                    pBasePort,       // for pPort
                                    AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                    AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                    -1,          // NonBlocking : no option (default value : blocking socket)
                                    -1,         // no read timeout  (default value)
                                    -1);        // no write timeout (default value)

    while ((wSt!=ZS_SUCCESS)&&(pBasePort < pMaxPort)) {
        pBasePort++;
        wSt=ZServerSocket::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
                                        pBasePort,       // for pPort
                                        AF_INET,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                        AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                        -1,          // NonBlocking : no option (default value : blocking socket)
                                        -1,         // no read timeout  (default value)
                                        -1);        // no write timeout (default value)
    } // while
    if (wSt!=ZS_SUCCESS)
    {
        ZException.addToLast(" while setting up server socket");
        return -1;
    }
    fprintf (stdout,"ZServerEpollAbstract::searchPort found available port <%d>\n",pBasePort);
    return pBasePort;
} // ZServerEpollAbstract::searchPort


#ifdef __TEMPLATE__
template<class _ClientSocketType, class _ServerSocketType>
ZStatus ZServerEpollAbstract<_ClientSocketType, _ServerSocketType>::serverSetup(
                                                                                int pPort,
                                                                                int pFamily,
                                                                                ZRunThread pRunThreadFunction,
                                                                                clientCancelCallback pClientCancelRoutine,
                                                                                const int pMaxConnections,
                                                                                const int pEpollTimeout,
                                                                                const bool pNonBlocking,
                                                                                const int pReadTimeout,
                                                                                const int pWriteTimeout)

  ZStatus wSt;
  int wRet=0;

  RunSwitch=false;
  Port=pPort;
  Authenticate=nullptr;
  NonBlocking = pNonBlocking;
  MaxConnections = pMaxConnections;
  if (MaxConnections<0)
  {
    MaxConnections = SOMAXCONN ;
  }
  UserFunction = nullptr;
  RunThread = pRunThreadFunction;
  ClientCancelCallback = pClientCancelRoutine;
  AuthType = ZAUT_Nothing;
  if (pEpollTimeout<1)
  {
    ZException.setMessage(_GET_FUNCTION_NAME_,
        ZS_OUTBOUNDLOW,
        Severity_Fatal,
        "SelectTimeout must have a value greater than 0 (cannot be 0 or negative)");
    ZException.exit_abort();
  }
  _EpollTimeout = ::setTimevalFromMicroSeconds(pEpollTimeout);
  ReadTimeout = pReadTimeout;
  WriteTimeout = pWriteTimeout;


  /* following is done within zsetup()
    Family = pFamily;
    Port = htons((in_port_t)pPort.toLong());
    */
  utf8VaryingString wHost="";
  wSt=_ServerSocketType::zsetup(wHost,          // setup socket for current host : must be an empty string for current host (loopback)
                                pPort,          // for pPort
                                pFamily,        // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                AI_PASSIVE,     // flag is : accept any incoming connection for bind purpose
                                -1,             // NonBlocking : no option (default value : blocking socket)
                                -1,             // no read timeout  (default value)
                                -1);            // no write timeout (default value)
  if (wSt!=ZS_SUCCESS)
  {
    ZException.addToLast(" while setting up server socket");
    return wSt;
  }
  // setting socket reuse address option


  int wOptionValue = 1;
  wRet=setsockopt(_ServerSocketType::Fd,SOL_SOCKET,SO_REUSEADDR,&wOptionValue,sizeof(wOptionValue));
  if (wRet !=0)
  {
    ZException.getErrno(-1,
        _GET_FUNCTION_NAME_,
        ZS_SOCKSETUP,
        Severity_Error,
        "Cannot set option for socket");
    if (__ZNETVERBOSE__)
      fprintf(stderr,"%s>> Cannot set option for socket (SO_REUSEADDR)\n",_GET_FUNCTION_NAME_);
    return ZS_SOCKSETUP;
  }
  if (__ZNETVERBOSE__)
    fprintf (stdout,"%s>> Socket option is set to SO_REUSEADDR\n",_GET_FUNCTION_NAME_);

  //-------------Bind---------------------------------
  wRet=bind(_ServerSocketType::Fd,(struct sockaddr *)_ServerSocketType::SockAddr , _ServerSocketType::AddressLen);

  if( wRet != 0)
  {
    ZException.getErrno(-1,      // search current errno : bind positions errno
        _GET_FUNCTION_NAME_,
        ZS_SOCKSETUP,
        Severity_Error,
        "Cannot bind socket");
    return ZS_SOCKSETUP;
  }
  if (__ZNETVERBOSE__)
    fprintf(stderr,"%s>> Socket binded\n", _GET_FUNCTION_NAME_);

  //====== No read or write timeout for server socket as it will only accept connections=============

  return ZS_SUCCESS;
} // serverSetup
#endif // __TEMPLATE__


ZStatus ZServerEpollAbstract::serverSetup(
                                            int pPort,
                                            int pFamily,
                                            ZRunThread pRunThreadFunction,
                                            clientCancelCallback pClientCancelRoutine,
                                            const int pMaxConnections,
                                            const int pEpollTimeout,
                                            const bool pNonBlocking,
                                            const int pReadTimeout,
                                            const int pWriteTimeout)
{
    ZStatus wSt;
    int wRet=0;

    RunSwitch=false;
    Port=pPort;
    Authenticate=nullptr;
    NonBlocking = pNonBlocking;
    MaxConnections = pMaxConnections;
    if (MaxConnections<0)
    {
        MaxConnections = SOMAXCONN ;
    }
    UserFunction = nullptr;
    RunThread = pRunThreadFunction;
    ClientCancelCallback = pClientCancelRoutine;
    AuthType = ZAUT_Nothing;
    if (pEpollTimeout<1)
    {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_OUTBOUNDLOW,
                              Severity_Fatal,
                              "SelectTimeout must have a value greater than 0 (cannot be 0 or negative)");
        ZException.exit_abort();
    }
    _EpollTimeout = ::setTimevalFromMicroSeconds(pEpollTimeout);
    ReadTimeout = pReadTimeout;
    WriteTimeout = pWriteTimeout;


    /* following is done within zsetup()
    Family = pFamily;
    Port = htons((in_port_t)pPort.toLong());
    */
    utf8VaryingString wHost="";
    wSt=ZServerSocket::zsetup(wHost,          // setup socket for current host : must be an empty string for current host (loopback)
                                    pPort,          // for pPort
                                    pFamily,        // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                    AI_PASSIVE,     // flag is : accept any incoming connection for bind purpose
                                    -1,             // NonBlocking : no option (default value : blocking socket)
                                    -1,             // no read timeout  (default value)
                                    -1);            // no write timeout (default value)
    if (wSt!=ZS_SUCCESS)
    {
        ZException.addToLast(" while setting up server socket");
        return wSt;
    }
    // setting socket reuse address option


    int wOptionValue = 1;
    wRet=setsockopt(ZServerSocket::Fd,SOL_SOCKET,SO_REUSEADDR,&wOptionValue,sizeof(wOptionValue));
    if (wRet !=0)
    {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKSETUP,
                            Severity_Error,
                            "Cannot set option for socket");
        if (__ZNETVERBOSE__)
            fprintf(stderr,"%s>> Cannot set option for socket (SO_REUSEADDR)\n",_GET_FUNCTION_NAME_);
        return ZS_SOCKSETUP;
    }
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> Socket option is set to SO_REUSEADDR\n",_GET_FUNCTION_NAME_);

    //-------------Bind---------------------------------
    wRet=bind(ZServerSocket::Fd,(struct sockaddr *)ZServerSocket::SockAddr , ZServerSocket::AddressLen);

    if( wRet != 0)
    {
        ZException.getErrno(-1,      // search current errno : bind positions errno
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKSETUP,
                            Severity_Error,
                            "Cannot bind socket");
        return ZS_SOCKSETUP;
    }
    if (__ZNETVERBOSE__)
        fprintf(stderr,"%s>> Socket binded\n", _GET_FUNCTION_NAME_);

    //====== No read or write timeout for server socket as it will only accept connections=============

    return ZS_SUCCESS;
} // serverSetup

#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::zstartServer(void)
#endif // __TEMPLATE__

ZStatus
ZServerEpollAbstract::zstartServer(void)
{
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> Creating server thread\n",_GET_FUNCTION_NAME_);
    ServerThread= new ZThread(nullptr);
    ServerThread->setIdentity("Server$root");
    ServerThread->startNoLoopVariadic(&runServerThread,this,nullptr);
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> server thread created\n",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
}

/**
 * @brief ZServerSelect::runServerThread invokes the main server thread (unique) that will listen and manage connections
 * It creates clients threads
 * @param pArglist a ZArglist containing a unique row pointing to ZServerSelect current object
 * @return
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::runServerThread(ZArgList*pArglist)
#endif

ZStatus
ZServerEpollAbstract::runServerThread(ZArgList*pArglist)
{

//    ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>* wServer =
//            static_cast<ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>*>(pArglist->Tab(0));

    ZServerEpollAbstract* wServer =
        static_cast<ZServerEpollAbstract*>(pArglist->Tab(0));
    ZStatus wSt=runCore (wServer);
    return wSt;
}// runServerThread


//================Non static server run()===========================================================
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::run_mainProcess(void)
#endif
ZStatus
ZServerEpollAbstract::run_mainProcess(void)
{
    return runCore(this);
}

#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::zserverInThreadShutdown(void)
#endif
ZStatus
ZServerEpollAbstract::zserverInThreadShutdown(void)
{
    for (long wi=0;wi < _ClientInfoArray.size();wi++) {
        _ClientInfoArray.deleteAndRemove(wi);
    }
    return ZServerSocket::zshutdown();
}//zserverShutdown


#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::zserverShutdown(void)
#endif
ZStatus
ZServerEpollAbstract::zserverShutdown(void)
{
    if (ServerThread == nullptr ) {
        return ZS_NULLPTR;
    }
    ServerThread->addSignalEvent(ZTSGN_CancelRequest);
    ServerThread->wakeup();
    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "ZServerEpollAbstract::zserverShutdown-I Server thread <%ld> <%s> has been sent cancel request signal.\n",
                ServerThread->getId().get_Native_Handle(),
                ServerThread->getIdentity());
        int wi = 0;
        for (; (wi < 3) && (ServerThread->getState()!=ZTHS_Terminated) ; wi++) {
            zsleep (500);
        }
        if (wi==3) {
            ServerThread->kill(); // manages mutex lock/unlock
            if (__ZNETVERBOSE__)
                fprintf(stdout,
                        "ZServerEpollAbstract::zserverShutdown-I Server thread <%ld> <%s> was not responding before timeout. It has been killed.\n",
                        ServerThread->getId().get_Native_Handle(),
                        ServerThread->getIdentity());

        }
        return ZS_SUCCESS;


}//zserverShutdown





#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::clearOneClientData(const ZThread_Id &pId)
#endif
ZStatus
ZServerEpollAbstract::clearOneClientData( ZThread_Id &pId)
{
    int wIdx = _ClientInfoArray.idxByThread(pId);
    if (wIdx<0)
        return ZS_NOTFOUND;
    _ClientInfoArray.removeAt(wIdx);
    return ZS_SUCCESS ;
}//clearOneClientData
/*
void
ZServerSelect::registerServerCancellation(void (*pServerCancelRoutine)(void*))
{
    atThreadExit.registerLocalExit(pServerCancelRoutine,this);
//    userClientCancelRoutine=pClientCancelRoutine;
}*/
/**
 * @brief ZServerSelect::registerClientCancellation register a routine returning ZStatus with a ZArgList* argument.
 *  when starting thread, ZArgList [0] will be a pointer to the current ZSocketSelect
 * @param pClientCancelRoutine
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::registerClientCancellation(clientCancelCallback pClientCancelRoutine)
#endif
void
ZServerEpollAbstract::registerClientCancellation(clientCancelCallback pClientCancelRoutine)
{
    ClientCancelCallback=pClientCancelRoutine;
//    atThreadExit.registerLocalExit(pClientCancelRoutine,pClientCancelArgument);
}

#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::registerServerCancellation(serverCancelCallback pClientCancelRoutine)
#endif
void
ZServerEpollAbstract::registerServerCancellation(serverCancelCallback pClientCancelRoutine)
{
    ServerCancelCallback=pClientCancelRoutine;
//    atThreadExit.registerLocalExit(pClientCancelRoutine,pClientCancelArgument);
}
#ifdef __DEPRECATED__
/**
 * @brief ZServerSocket::registerServerCancellation registers the elements to manage cancellation of client threads and server process.
 * @param[in] pServerSignal a SIGxxx signal for triggering server cancellation routine.
 * If equals -1 (omitted), then __SIG_CANCELSERVER__ is taken.
 * @param[in] pClientSignal a SIGxxx signal for triggering client cancellation routine
 * If equals -1 (omitted), then __SIG_CANCELCLIENT__ is taken.
 * @param[in] pTimeout      period of time in milliseconds for the server to wait for client to cancel.
 * After timeout waiting, client will be brutally killed, not to block the whole server.
 * A good value could be 1000000.
 * @param[in] pServerCancelRoutine address of static user routine containing the code to handle the server cancellation.
 * As this routine is used while Server process receives an unexpected signal (For example SIGINT) it is recommended to register this kind of handler.
 * @param[in] pClientCancelRoutine address of static user routine containing the code to handle the client cancellation.
 */
void
ZServerSelect::registerServerCancellation(const int pServerSignal ,
                                          const int pClientSignal,
                                          unsigned int pTimeout,
                                          userServerCancelRoutine pServerCancelRoutine,
                                          userClientCancelRoutine pClientCancelRoutine)
{
int wServerSignal = pServerSignal, wClientSignal = pClientSignal;
    if (wServerSignal<0)
           wServerSignal = __SIG_CANCELSERVER__ ;

    if (wClientSignal<0)
            wClientSignal = __SIG_CANCELCLIENT__ ;

    if (wServerSignal==wClientSignal)
            {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                            ZS_INVOP,
                            Severity_Fatal,
                            " Error when registering Cancellation handlers. Server signal <%d> and Client signal<%d> must be different.",
                            pServerSignal,
                            pClientSignal);
            }

    errno=0;

    if (signal(wServerSignal, &serverCancellationHandler)==SIG_ERR)
            {
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SYSTEMERROR,
                                Severity_Fatal,
                                " Error when registering ServerCancellation handler. Requested signal code is <%d> name <%s>",
                                wServerSignal,
                                decode_Signal(wServerSignal));
            ZException.exit_abort();
            }


    if (signal(wClientSignal, &clientCancellationHandler)==SIG_ERR)
            {
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SYSTEMERROR,
                                Severity_Fatal,
                                " Error when registering ServerCancellation handler. Requested signal code is <%d> name <%s>",
                                wClientSignal,
                                decode_Signal(wClientSignal));
            ZException.exit_abort();
            }

/*
    ActiveServerPid = getpid();*/

    ActiveServer = this;
    ServerCancelSignal=wServerSignal;
    ClientCancelSignal=wClientSignal;
    ServerPid = getpid();
    Timeout=pTimeout;
    ServerCancelRoutine=pServerCancelRoutine;
    ClientCancelRoutine=pClientCancelRoutine;
    return ;

}


/**
 * @brief ZServerSocket::cancelClient this routine is activated one the client thread received the cancellation signal sent by server routine.
 *      It lauches the ClientCancelRoutine (if any - Not recommended) then exits the thread
 * @param pSignal
 */
template<class _SocketType>
void
ZServerSelectBase<_SocketType>::cancelClient(int pSignal)
{
    if (pSignal!=ClientCancelSignal)
        {
        ZException.setMessage( _GET_FUNCTION_NAME_,
                                ZS_SYSTEMERROR,
                                Severity_Fatal,
                                " Error when receiving Client Cancellation signal. Received signal code is <%d> <%s>"
                                " while expecting <%d> <%s>",
                                pSignal,
                                decode_Signal(pSignal),
                                ClientCancelSignal,
                                decode_Signal(ClientCancelSignal));
        ZException.exit_abort();
        }

    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> Received client cancellation request signal <%s>. Cancelled client rank is <%ld>\n"
                "%s\n",
                _GET_FUNCTION_NAME_,
                decode_Signal(pSignal),
                ClientToCancel,
                (ClientCancelRoutine)?"Launching user client cancellation routine":"No user client cancellation routine defined");

    ZSocket *wSocket = static_cast<ZSocket*>(ClientSockets[ClientToCancel]);
    if (ClientCancelRoutine)
            {
            ClientCancelRoutine(wSocket);
            }

    ClientThreads[ClientToCancel]->exit(ZS_SUCCESS);  // then exit the thread
}// cancelClient


/**
 * @brief ZServerSocket::CancelServer cancels the whole server and any client threads
 *
 * At first, launch user registered cancellation routine for the server,
 * Then :
 *
 * 1- for each client thread for the server :
 *  - send cancel signal to process (and set state of thread to ZTHS_CancelRequested)
 * then
 * 2- for each ZThread : (verifyClientAndKill)
 *    2.1-if State is not  ZTHS_Terminated
 *          - timeout wait to thread termination
 *          - if process is still not terminated :
 *                  . kill it
 *                  . close socket
 *                      if socket cannot be closed : shutdown the socket.
 *    2.2-in any case
 *             remove thread data and socket data
 *
 *
 * @param pSignal received signal : must match defined signal for cancelling server ZServerSocket::ServerCancelSignal
 */
void
ZServerSelect::cancelServer(int pSignal)
{
    if (pSignal!=ServerCancelSignal)
        {
        ZException.setMessage( _GET_FUNCTION_NAME_,
                                ZS_SYSTEMERROR,
                                Severity_Fatal,
                                " Error when receiving ServerCancellation handler. Received signal code is <%d> <%s>"
                                " while expecting <%d> <%s>",
                                pSignal,
                                decode_Signal(pSignal),
                                ServerCancelSignal,
                                decode_Signal(ServerCancelSignal));
        ZException.exit_abort();
        }

    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> received server cancellation signal <%s><%s>. Starting server cancellation.\n",
                _GET_FUNCTION_NAME_,
                decode_Signal(pSignal),
                decode_SignalLib(pSignal));
    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s\n",
                (ServerCancelRoutine)?"Launching user defined server cancellation routine":"No user server cancellation routine defined");
    if (ServerCancelRoutine)
                        ServerCancelRoutine();



    for (long wi=0;wi<ClientThreads.size();wi++)
        {
        ClientThreads[wi]->cancelRequest();
        }// for

    while (ClientThreads.size()>0)
        {
        verifyClientAndKill(0);

        ClientThreads.pop_front();
        ClientSockets.pop_front();
        }// for



// cancel server itself

    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> closing server socket\n",
                _GET_FUNCTION_NAME_);
    zclose();
    fprintf (stdout,
             "%s>> Terminating server run\n",_GET_FUNCTION_NAME_);

    exit (EXIT_SUCCESS);
}//cancelServer
#endif // __DEPRECATED__
/**
 * @brief ZServerSocket::sendCancelToClient send cancel signal to process and set state of thread to ZTHS_CancelRequested
 * @param pClientRank Rank of Thread to be cancelled. This rank is stored in ClientToCancel
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::sendCancelToClient(long pClientRank)
#endif
void
ZServerEpollAbstract::sendCancelToClient(long pClientRank)
{
//    ClientToCancel = pClientRank;
    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> sending client cancel event to client thread rank <%ld>\n",
                _GET_FUNCTION_NAME_,
                pClientRank);

    if ((_ClientInfoArray.getState(pClientRank) == ZTHS_Terminated )||(_ClientInfoArray.getState(pClientRank) < ZTHS_Active))
                    fprintf (stderr,"%s>> Warning trying to send signal to a non active ZThread. State is <%d>\n",
                             _GET_FUNCTION_NAME_,
                             _ClientInfoArray.getState(pClientRank));


    _ClientInfoArray.cancelRequest(pClientRank);
    _ClientInfoArray.wakeup(pClientRank);
    return;
}//sendCancelToClient



/**
 * @brief ZServerSocket::verifyClientAndKill Verify termination of Client thread.
 * If thread is not terminated wait during Timeout and kill it.
 * Close or shutdown the related
 * for each ZThread : (verifyClientAndKill)
 *    2.1-if State is not  ZTHS_Terminated
 *          - timeout wait to thread termination
 *          - if process is not terminated :
 *                  . kill it
 *                  . close socket
 *                      if socket cannot be closed : shutdown the socket.
 *    2.2-in any case
 *          delete ZClientSocket and ZThread object
 *          remove thread data and socket data from respective ZArrays
 * @param pClientRank client rank to remove
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::verifyClientAndKill(long pClientRank)

#else
void
ZServerEpollAbstract::verifyClientAndKill(long pClientRank)
#endif
{
    /*
ZStatus wSt;

    if (pClientRank >= _ClientInfoArray.size()  ) {
        fprintf(stdout, "%s-E-OUTBND Index %d is out of table boundaries.\n",
                _GET_FUNCTION_NAME_,
                pClientRank);
        return ZS_OUTBOUND;
    }

    _ClientInfoArray.Tab(pClientRank)->_Thread->addTerminateEvent();

    while (true) {

        if (_ClientInfoArray.getState(pClientRank)==ZTHS_Terminated) {
            if (__ZNETVERBOSE__)
                fprintf(stdout, "%s>> Client thread id <%ld> identification <%s> has been normally terminated.\n",
                        _GET_FUNCTION_NAME_,
                        _ClientInfoArray.Tab(pClientRank)->_Thread->getId().get_Native_Handle(),
                        _ClientInfoArray.Tab(pClientRank)->_Thread->getIdentity());
            break;
//            goto verifyClientAndKill_end;
        }
        zsleep (500);


        if (_ClientInfoArray.getState(pClientRank)==ZTHS_Terminated) {
            if (__ZNETVERBOSE__)
                fprintf(stdout, "%s>> Client thread id <%ld> identification <%s> has been normally terminated.\n",
                        _GET_FUNCTION_NAME_,
                        _ClientInfoArray.Tab(pClientRank)->_Thread->getId().get_Native_Handle(),
                        _ClientInfoArray.Tab(pClientRank)->_Thread->getIdentity());
                break;
//                    goto verifyClientAndKill_end;
        }
// Naughty thread : must be killed

        _ClientInfoArray.Tab(pClientRank)->_Thread->kill(); // manages mutex lock/unlock


        if (__ZNETVERBOSE__)
            fprintf(stdout,
                    "%s>> Client thread <%ld> was not responding before timeout. It has been killed and related socket closed or shut down.\n",
                    _GET_FUNCTION_NAME_,
                    ClientThreads[pClientRank]->getId());

        break;
    } // while true
//verifyClientAndKill_end:

    wSt=_ClientInfoArray.Tab(pClientRank)->_Socket->zclose(); // close the client socket

    if (wSt!=ZS_SUCCESS)
        _ClientInfoArray.Tab(pClientRank)->_Socket->zshutdown(); // shutdown the client socket

    // delete client objects (Socket and thread) and remove data
*/
    _ClientInfoArray.deleteAndRemove(pClientRank);
/*    delete wClientSocket;
    delete wClientThread;

    ClientSockets.erase(pClientRank);
    ClientThreads.erase(pClientRank);
*/
    return;
}//verifyClientAndKill

/**
 * @brief ZServerSocket::cancelOneClientFromServer
 * @param pClientRank
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::cancelOneClientFromServer(long pClientRank)
#endif
void
ZServerEpollAbstract::cancelOneClientFromServer(long pClientRank)
{
    sendCancelToClient(pClientRank);
    verifyClientAndKill(pClientRank);
    return;
}// cancelOneClientFromServer
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::stopAllClients(void)
#endif
void
ZServerEpollAbstract::stopAllClients(void)
{
    for (long wi=0;wi < _ClientInfoArray.size();wi++) {
        _ClientInfoArray.deleteAndRemove(wi);
    }
    return;
}



#ifdef __TEMPLATE__
template<class _ClientSocketType, class _ServerSocketType>
void
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::manageEndedClients ()
#endif
void
ZServerEpollAbstract::manageEndedClients ()
{
// ----------here process ended threads : remove data-----------------------
ZThread* wThread;

    EndedThreads.lock();
    _ClientInfoArray.lockBlock();

    while (EndedThreads.size()>0)
        {
        wThread = EndedThreads.popRP(&wThread);

        for (long wi=0; wi<_ClientInfoArray.size(); wi++)
            {
            if (_ClientInfoArray.Tab(wi)->hasThreadId( wThread->getId())) {
                if (_ClientInfoArray.Tab(wi)->hasSocket())
                    removeFDFromEpoll(_ClientInfoArray.Tab(wi)->_Socket->Fd);
                delete _ClientInfoArray.Tab(wi);
                _ClientInfoArray.erase(wi);
                break;
                }
            }// for
        } // while
    _ClientInfoArray.unlock();
    EndedThreads.unlock();

} // manageEndedClients


#ifdef __TEMPLATE_
template<class _ClientSocketType, class _ServerSocketType>
char *
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::getPMSreportAll(ZDataBuffer& pOutput)
#endif
utf8VaryingString
ZServerEpollAbstract::getPMSreportAll()
{
    utf8VaryingString wStrOut;
    ZTime wT;
    wT.getCurrentTime();



    wStrOut.sprintf (
             " _______________Clients PMS details as per %s____________________________\n",
             wT.toString().toCChar());


    for (long wi=0; wi < _ClientInfoArray.size();wi++)
    {
        wStrOut += _PMSreportClientCore(wi);

    }
    return wStrOut;

}// PMSreportAll
#ifdef __TEMPLATE__
template<class _ClientSocketType, class _ServerSocketType>
char*
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::getPMSreportClient(long pRank,ZDataBuffer& pOutput)
#endif
utf8VaryingString
ZServerEpollAbstract::getPMSreportClient(long pRank)
{
    utf8VaryingString wStrOut;
    ZTime wT;
    wT.getCurrentTime();


    wStrOut.sprintf (
             " _______________Client PMS per %s____________________________\n",
        wT.toString().toCChar());

    if ((pRank<0)||(pRank > _ClientInfoArray.lastIdx())) {
        wStrOut.addsprintf(" no client with rank %ld can be found.\n",pRank);
        return wStrOut;
        }

    wStrOut += _PMSreportClientCore(pRank);

    return wStrOut;

}// PMSreportClient

utf8VaryingString
ZServerEpollAbstract::_PMSreportClientCore(long pRank)
{
utf8VaryingString wStrOut;

    if (!_ClientInfoArray.hasThread(pRank)) {
        wStrOut.addsprintf (
            " Client rank <invalid> Thread id <none> <nothing>\n"
            "___________________________________________________\n");
        return wStrOut;
    }

    wStrOut.addsprintf (
        " Client rank %ld Thread id <%ld> <%s>\n"
        "___________________________________________________\n",
        pRank,
        (long)_ClientInfoArray.Tab(pRank)->_Thread->get_Native_Handle(),
        _ClientInfoArray.Tab(pRank)->_Thread->getIdentity());


    wStrOut += _ClientInfoArray.Tab(pRank)->_Socket->SocketPMS->getSocketReport();
    return wStrOut;
}


ZStatus
ZServerEpollAbstract::removeFDFromEpoll(int pFd)
{
    struct epoll_event wEpollEvent; // unused. see futher

    /* https://www.man7.org/linux/man-pages/man2/epoll_ctl.2.html
     *
     * Before Linux 2.6.9, the EPOLL_CTL_DEL operation required a non-
       null pointer in event, even though this argument is ignored.
       Since Linux 2.6.9, event can be specified as NULL when using
       EPOLL_CTL_DEL.  Applications that need to be portable to kernels
       before Linux 2.6.9 should specify a non-null pointer in event.
     */
    int wRet = epoll_ctl (epollFd, EPOLL_CTL_DEL, pFd, &wEpollEvent);

    if (wRet < 0)
    {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Error,
                            "error while removing server socket id from epoll context (epoll_ctl)");
        close(pFd);
        return ZS_SYSTEMERROR;
    }
    close(pFd);
}

#ifdef __COMMENT__
#ifdef __TEMPLATE__
template<class _ClientSocketType, class _ServerSocketType>
ZStatus
//ZServerSelectBase<_ClientSocketType,_ServerSocketType>::handleNewConnection(ZTH_Functor prunThread)
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::handleNewConnection(_ClientSocketType& pClientSocket)
#endif
ZStatus
ZServerEpollAbstract::handleNewConnection(ZServerEpollAbstract *wServer, ZBaseSocket *pSocket)

{
    struct epoll_event wEpollEvent ;

    /* add new client socket fd to epoll pool */

    wEpollEvent.events = EPOLLIN ; /* just wait for input no EPOLLET */
    errno = 0;
    if (epoll_ctl(wServer->epollFd, EPOLL_CTL_ADD, pSocket->Fd, &wEpollEvent) == -1) {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKACCEPT,
                            Severity_Error,
                            "Error while adding socket to epoll fd pool.");
    }


    if (__ZNETVERBOSE__) {
        fprintf (stdout,"%s>Creating new client thread\n", _GET_FUNCTION_NAME_);
    }

    ZThread* wThread = new ZThread(wServer->ServerThread); /* main server has nullptr as Father */
    wThread->setIdentity("Client");
    clientInfo<ZBaseSocket>* wCI = new clientInfo<ZBaseSocket>(pSocket,wThread);

    wServer->_ClientInfoArray.lockBlock();
    wServer->_ClientInfoArray.push(wCI);
    wServer->_ClientInfoArray.unlock();
    /*
    wClientSocket->Thread = wThread; // cross reference to ZThread object must be indicated on ZSocketSelect
    wClientSocket->Server = static_cast<ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>*>(this);   // cross reference to Server instance
*/

    threadRoutine *wCancelRoutine =new threadRoutine(wServer->ClientCancelCallback,pSocket,nullptr);
    wThread->ExitRoutinesQueue.push(wCancelRoutine);

    if (wThread->ArgList!=nullptr)
        delete wThread->ArgList;

    if (wServer->ConsoleEpoll!=nullptr) {
        /*Epoll server is console */
        wThread->startNoLoopVariadic(&runClientThread,
                                     pSocket,
                                     wServer->ConsoleEpoll, /* console object to be casted */
                                     nullptr,               /* wServer->UserFunction is ignored because doConsole will be run inside loop */
                                     &wServer->AuthType,
                                     wServer->Authenticate, /* user specific authenticate routine in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);

    } else if (wServer->RunThread==nullptr) {
        /* a client routine has been defined : it will run inside runClientThread main loop at each read/write operation */
        wThread->startNoLoopVariadic(&runClientThread,
                                     pSocket,
                                     wServer->ConsoleEpoll,     /* nullptr in this case */
                                     wServer->UserFunction,     /* will run inside runClientThread loop */
                                     &wServer->AuthType,
                                     wServer->Authenticate,     /* user specific authenticate routine in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);
    } else {
        /* the whole client routine is application defined : no loop is managed, Everything is managed by application routine RunThread.
         *  In that case : no UserFunction is taken because everything is managed within RunThread specific routine
        */
        wThread->startNoLoopVariadic(wServer->RunThread,        /* user provided main loop */
                                     pSocket,
                                     wServer->ConsoleEpoll,     /* nullptr in this case */
                                     nullptr,                   /* wServer->UserFunction is ignored */
                                     &wServer->AuthType,
                                     wServer->Authenticate,     /* user specific authenticate routine in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);

    }
    /*    if (!wThread->_start((void*(*)(void*))&runThread,wClientArgument))
                                                return ZException.Status;
*/


    //    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__) {
        fprintf (stdout,"%s>Client thread has been created and started. Thread pid is <%ld>\n", _GET_FUNCTION_NAME_, (long)wThread->getPid());
    }

    return ZS_SUCCESS;
}// handleNewConnection
#endif // __COMMENT__

#ifdef __TEMPLATE__
template<class _ClientSocketType, class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::handleNewConnection(_ClientSocketType& pClientSocket)
#endif
ZStatus
ZServerEpollAbstract::handleNewConnection( ZBaseSocket *pSocket, ZaiErrors* pErrorLog)
{
    struct epoll_event wEpollEvent ;


    /* add new client socket fd to epoll pool */

    wEpollEvent.events = EPOLLIN ; /* just wait for input no EPOLLET */
    errno = 0;
    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, pSocket->Fd, &wEpollEvent) == -1) {

        pErrorLog->createErrnoZException(errno,_GET_FUNCTION_NAME_,ZS_SOCKACCEPT,Severity_Error,"Error while adding socket to epoll fd pool.");
        return ZS_SOCKACCEPT;
    }


    pErrorLog->log(ZAIES_Info,"Creating new client thread");

    ZThread* wThread = new ZThread(ServerThread); /* main server has nullptr as Father */
    wThread->setIdentity("Client");
    ZClientInfo<ZBaseSocket>* wCI = new ZClientInfo<ZBaseSocket>(pSocket,wThread);

    _ClientInfoArray.lockBlock();
    _ClientInfoArray.push(wCI);
    _ClientInfoArray.unlock();
    /*
    wClientSocket->Thread = wThread; // cross reference to ZThread object must be indicated on ZSocketSelect
    wClientSocket->Server = static_cast<ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>*>(this);   // cross reference to Server instance
*/

    if (ClientCancelCallback) {
        threadRoutine *wCancelRoutine =new threadRoutine(ClientCancelCallback,pSocket,nullptr);
        wThread->ExitRoutinesQueue.push(wCancelRoutine);
    }
    if (wThread->ArgList!=nullptr)
        delete wThread->ArgList;

    ZStatus wRes = ZS_NOTHING;
    if (ServerEpoll!=nullptr) {
        /*Epoll server is console */
        wRes=wThread->startNoLoopVariadic(&runConsoleClientThread,
                                     pSocket,
                                     ServerEpoll, /* console object as void* to be casted */
                                     nullptr,      /* UserFunction is ignored because doConsole will be run inside loop */
                                     &AuthType,
                                     Authenticate,/* user specific authenticate routine mostly ignored but mandatory in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);

    } else if (RunThread==nullptr) { /* if no specific thread loop */

        /* a client routine has been defined : it will run inside runClientThread main loop at each read/write operation */
        wRes=wThread->startNoLoopVariadic(&runClientThread,
                                     pSocket,     /* client socket for server */
                                     ServerEpoll, /* ZServerEpoll object in this case */
                                     UserFunction,/* In this case UserFunction is mandatory : will run inside runClientThread loop */
                                     &AuthType,
                                     Authenticate,/* user specific authenticate routine mostly ignored but mandatory in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);
    } else {
        /* the whole client routine is application defined : no loop is managed, Everything is managed by application routine RunThread.
         *  In that case : no UserFunction is taken because everything is managed within RunThread specific routine
        */
        wRes=wThread->startNoLoopVariadic(RunThread,        /* user provided main loop : application manages all client thread  */
                                     pSocket,     /* client socket for server */
                                     ServerEpoll, /* ZServerEpoll object in this case */
                                     nullptr,     /* wServer->UserFunction is ignored : must be managed within provided RunThread routine */
                                     &AuthType,
                                     Authenticate,/* user specific authenticate routine mostly ignored but mandatory in case wServer->AuthType == ZAUT_Specific */
                                     nullptr);

    }


    //    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__) {
        fprintf (stdout,"%s>Client thread has been created and started. Thread pid is <%ld>\n", _GET_FUNCTION_NAME_, (long)wThread->getPid());
    }

    return ZS_SUCCESS;
}// handleNewConnection

/*************************************/
//#include "zconsoleepoll.h"
/*************************************/

/**
 * @brief ZServerSelect::runClientThread runs the client's thread by default
 *
 *      - cast appropriately arguments to local data
 *      - initiate atThreadExit ZExitHandler (local to thread) with appropriate pointer to ZThread exit routine queue
 *          Nota bene ExitRoutines queue has been initialized with appropriate data by launch function.
 *
 *      Process until ZS_CANCEL or ZS_EXIT.
 *
 * @param pClientArgument a pointer to a ZArgList containing
 *
 *       Index  Depth
 *
 *          0    -5          pointer to Client Socket (SocketServer*) on server side
 *          1    -4          pointer to User defined function : will run within client thread
 *          2    -3          pointer to ZAuthenticateMethod_type     : authenticate method type
 *          3    -2          pointer to Application specific Authenticate function
 *          4    -1          pointer to Application specific Autenticate first argument
 *          5    lastIdx()   pointer to Application specific Autenticate second argument
  *
 * @return
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::runClientThread(ZArgList *pArgList)
#endif
    ZStatus
    ZServerEpollAbstract::runClientThread(ZArgList *pArgList)
{
    ZStatus wSt;
    utf8VaryingString wAuthObject;
    // Cast appropriately Argument data from ZArgList

    /*    fprintf(stdout,"%s>> Arguments:\n",_GET_FUNCTION_NAME_);
    for (long wi=0;wi<pArgList->size();wi++)
            fprintf (stdout,"%ld>> <%p>\n",wi,pArgList->Tab[wi]);*/

    /* depacking argument list
    initial instruction :
    wThread->startNoLoopVariadic(&runClientThread,
                                  pSocket,
                                  wServer->ConsoleEpoll,
                                  wServer->UserFunction,
                                  &wServer->AuthType,
                                  wServer->Authenticate,
                                  nullptr);
 */


    ZAuthenticate_Functor wAuthenticate = reinterpret_cast<ZAuthenticate_Functor>(pArgList->popR());
    ZAuthMethod_type wAuthType = *static_cast<ZAuthMethod_type*>(pArgList->popR());
    ZApplicationClient_Functor wClientFunction = reinterpret_cast<ZApplicationClient_Functor>(pArgList->popR());
    ZConsoleEpoll* wConsole = static_cast<ZConsoleEpoll*>(pArgList->popR());
    ZBaseSocket* wSocket = static_cast<ZBaseSocket*> (pArgList->popR());

    ZaiErrors wErrorLog;

// setup cancel routine locally to the executing thread context

//   atThreadExit.setLocalExitFunctionsQueue(&ThisThread->ExitRoutinesQueue);

    wSt = Authenticate_main<ZBaseSocket> (wSocket,wAuthType,wAuthenticate,pArgList, &wErrorLog);
    if (wSt!=ZS_SUCCESS) {
        if (__ZNETVERBOSE__) {
            ZException.printUserMessage(stderr);
            fprintf (stderr,"%s>> Terminating client thread - thread id <%ld>\n",
                    _GET_FUNCTION_NAME_,
                    (long)getThisThread()->getId().get_Native_Handle());
        }
        //                wAuthObject="Unauthorized";
    } // wSt!= ZS_SUCCESS

    getThisThread()->addIdentity("$");
    getThisThread()->addIdentity(wAuthObject.toCChar());

    while (wSt==ZS_SUCCESS) {

        wSt=getThisThread()->processEventQueue();
        if (wSt!=ZS_SUCCESS) {
            break;
        }

        //------Entering in condition wait mode: waiting for socket available for reading----------------------

        /*  Waiting for available read is made in ZSocketSelect::zread and it processes Thread Event Queue */

        //------Now calling user's function--------------------------

        wSt=(*wClientFunction)(wSocket, pArgList);

        if (wSt!=ZS_SUCCESS) {
            break;
        }
        //-------Here process event queue ----------------

        wSt=getThisThread()->processEventQueue();

        //------ then wait until next wakeup

        if (wSt==ZS_SUCCESS) {
            getThisThread()->setDormant();
        }
    }// while true

    if (__ZNETVERBOSE__) {

        fprintf(stdout,"%s>> After processing event queue, client thread <%ld> terminates with status <%s>\n",
                _GET_FUNCTION_NAME_,
                (long)getThisThread()->get_Native_Handle(),
                decode_ZStatus(wSt));
    }
    //runClientThread_end :
    // ---------here signal to server core to remove all client data --------------------
    EndedThreads.push(getThisThread());        // push thread ptr on ended threads queue

    /* ======= hereafter is no more necessary because declared exit thread routines are executed when atThreadExit (thread local) is deleted and executes its DTOR ========
*/
    // here put client thread's cancelling routine
    //      wThread->ExitFunction(wThread->ExitArguments); // socket close must be made in ExitFunction

    //===========WARNING : Never ever zclose() socket in client thread====================================
    //                              socket close is made in main run thead where select operation is done
    //    if (wSocket->isActive())
    //                wSocket->zclose();   //--> will result select error invalid descriptor because zclose set fd to -1 : FD_CLEAR will not clear this fd
    return wSt;
}// runThread





}// namespace zbs
#endif // ZSERVEREPOLLABSTRACT_H
