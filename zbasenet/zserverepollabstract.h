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

    ZStatus serverSetup(ZApplicationClient_Functor pInLoopRoutine,
                        clientCancelCallback    pClientCancelRoutine);

    ZStatus serverSetup(int pPort,                                          // port to listen on
                        int pFamily,                                        // socket family : INET or INET_6
                        ZAuthMethod_type            pAuthType,              // if pAuthType NOT equals ZAUT_Specific then pAuthenticate must be nullptr (disguarded)
                        ZApplicationClient_Functor  pUserFunction,          // mandatory
                        clientCancelCallback        pClientCancelRoutine,   // nullptr means : non cancel routine
                        ZAuthenticate_Functor       pAuthenticate=nullptr,  // custom authentication routine. Required if pAuthType equals ZAUT_Specific
//----------------for server socket & epoll ---------------------------------------------------------------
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
                        //----------------for server socket & epoll ---------------------------------------------------------------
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



    ZStatus loadParameters(utf8VaryingString& pFilePath);
    ZStatus saveParameters(utf8VaryingString& pFilePath);

    ZStatus loadAuthorizations(utf8VaryingString& pFilePath);
    ZStatus saveAuthorizations(utf8VaryingString& pFilePath);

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

    void setPMS(bool pOnOff);


    ZStatus removeFDFromEpoll(SOCKET_DESCRIPTOR_TYPE pFd);

    ZStatus clearOneClientData(ZThread_Id &pId);

    void stopAllClients(void);

    utf8VaryingString getPMSreportAll();
    utf8VaryingString getPMSreportClient(long pRank);

    utf8VaryingString _PMSreportClientCore(long pRank);

//    int getSocketFamily(void) {return _ServerSocketType::Family;}

    int getSocketFamily(void) {return ZServerSocket::Family; }

    ZAUTBase getAuthType(void) {return AuthMethod;}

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
    ZAUTBase                    AuthMethod=ZAUT_Nothing ; // Authentication type : will define what authentication routine will be called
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




}// namespace zbs
#endif // ZSERVEREPOLLABSTRACT_H
