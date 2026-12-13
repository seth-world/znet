#ifndef ZSERVERSELECTBASE_H
#define ZSERVERSELECTBASE_H

#include <sys/socket.h>
#include <sys/select.h>
#include <netdb.h>

#include "ztoolset/zerror.h"
#include "zthread/zthread.h"
#include "ztoolset/utfvaryingstring.h"

#include "zbasenet/znetcommon.h"
#include "zbasenet/znetauthenticate.h"
#include "ztoolset/ztime.h"
#include "zbasenet/znetpms.h"

#ifdef __USE_WINDOWS__
typedef handle SOCKET SOCKET_DESCRIPTOR_TYPE;
#else
typedef int SOCKET_DESCRIPTOR_TYPE;
#endif // __USE_WINDOWS__



/**
 * clientCancelCallback  is a static function of method that takes as argument a ZArgList with one element.
 *  ZArgList[0] will contain a pointer to the client socket.
 */
typedef ZStatus   (*clientCancelCallback) (zbs::ZArgList*);
typedef ZStatus   (*serverCancelCallback) (void);

namespace zbs {

template <class _ClientSocketType>
/**
 * @brief The ZClientSocketArray class this ZArray contains pointers to any non terminated client socket that are managed by the server.
 *  It contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type
 */
class ZClientSocketArray : public ZArray<_ClientSocketType*>
{
public:
    typedef ZArray<_ClientSocketType*> _Base;
    long pop() { delete _Base::last();return _Base::pop();}
};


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
template <class _ClientSocketType,class _ServerSocketType>
class ZServerSelectAbstract : public _ServerSocketType
{
public:
    ZServerSelectAbstract(const ZServerSelectAbstract& pIn) {_copyFrom(pIn);}

    ZServerSelectAbstract& _copyFrom (const ZServerSelectAbstract& pIn)
    {

        return *this;
    }
    typedef _ServerSocketType _Base;



    ZServerSelectAbstract(void):_ServerSocketType() {}
    ~ZServerSelectAbstract(void) {if (ServerThread) delete ServerThread;}

    int searchPort (int pBasePort, int pMaxPort);

    ZStatus serverSetup(int pPort,                                  // port (ascii format) to listen on
                        int pFamily,                                // socket family : INET or INET_6
                        ZAuthMethod_type            pAuthType,            // if given pAuthenticate must be nullptr
                        ZApplicationClient_Functor  pUserFunction,        // mandatory
                        clientCancelCallback        pClientCancelRoutine, // nullptr means : non cancel routine
                        ZAuthenticate_Functor       pAuthenticate=nullptr,// custom authentication routine. Required if pAuthType equals ZAUT_Specific
//----------------for server socket & select ---------------------------------------------------------------
                        const int                   pMaxConnections=SOMAXCONN,
                        const int                   pSelectTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__, // mandatory - Cannot be -1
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
                        const int pSelectTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__, // mandatory - Cannot be -1
                        //----------------for created client sockets---------------------------------------------------------
                        const bool pNonBlocking = false,                                // true to generate non blocking client sockets
                        const int pReadTimeout=__SERVERREADTIMEOUT_MILLISECONDS__,      // if non blocking socket, then not necessary
                        const int pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__);

    ZStatus run(const int pMaxConnections=-1);

    ZStatus handleNewConnection(void);   // managed with zserverselect and zsslserverselect

    static ZStatus defaultRunThread(ZArgList *pArgList);


    void manageEndedClients ();
    ZStatus zstartServer();
    ZStatus zlisten(long pMaxConnections) {return _Base::zlisten(pMaxConnections);}


    static ZStatus runCore(ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>* wServer);
    static ZStatus runServerThread(ZArgList *pArglist);
    ZStatus run_mainProcess(void);
    static ZStatus runClientThread(ZArgList *pArgList);
    ZStatus zserverClose(void) ;

    ZStatus clearOneClientData(const ZThread_Id &pId);

    void stopAllClients(void);

    char* getPMSreportAll(ZDataBuffer &pOutput);
    char* getPMSreportClient(long pRank,ZDataBuffer& pOutput);

    int getSocketFamily(void) {return _ServerSocketType::Family;}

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



    bool join() {return ServerThread->join(); }
    bool detach() {return ServerThread->detach(); }
    void cancelRequest() {ServerThread->cancelRequest(); return;}
//protected:
    ZAuthMethod_type            AuthType=ZAUT_Nothing ; // Authentication type : will define what authentication routine will be called
    ZAuthenticate_Functor       Authenticate=nullptr;   // nullptr in most of the cases.Specific authentication routine address. Must give ZS_SUCCESS if ok or ZS_AUTHINV if not

    ZArray<ZThread*>                        ClientThreads;
    ZClientSocketArray<_ClientSocketType>   ClientSockets;
//   ZArray<int>                             SocketFds;

    long                        MaxConnections=1;   // maximum number of clients accepted by server. defaulted to 1

    ZApplicationClient_Functor  UserFunction=nullptr;// client routine for processing one client transaction

    ZRunThread                  RunThread=nullptr;

    timeval                 SelectTimeout;      //! select timeout is mandatory and must be greater than zero
    bool                    NonBlocking=false;  //! Non blocking flag : true non blocking - false blocking
    long                    ReadTimeout=-1;     //! Read timeout -1 means NO TIMEOUT on read for created client sockets
    long                    WriteTimeout=-1;    //! Write timeout -1 means NO TIMEOUT on write for created client sockets

    clientCancelCallback     ClientCancelCallback=nullptr;
    serverCancelCallback     ServerCancelCallback=nullptr;

//---------Specific to select operations----------------------

    ZMutex FDsetMtx;
    int         HighestFD;  // contains the highest file descriptor value. must be used as (HighestFD + 1) as argument for select call.
    fd_set      FDset;      // bits set for select


    bool isSetFDset(int pFd)
    { bool wRet=false;
        FDsetMtx.lock();
        wRet=FD_ISSET(pFd,&FDset);
        FDsetMtx.unlock();
        return wRet;
    }// isSet
    void zeroFDSet(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        FDsetMtx.lock();
        FD_ZERO(&FDset);
        FDsetMtx.unlock();
        return ;
    }// zeroFDSet

    void addFDSet(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        FDsetMtx.lock();
        FD_SET(pFd,&FDset);
        if (pFd > HighestFD)
                               HighestFD=pFd;
        FDsetMtx.unlock();
        return ;
    }// addFDSet

    void removeFDSet(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        FDsetMtx.lock();
        FD_CLR(pFd,&FDset);
        if (pFd > HighestFD)
                               HighestFD=pFd;
        FDsetMtx.unlock();
        return ;
    }// addFDSet
    void createFDSet(void)
    {
        FDsetMtx.lock();
        FD_ZERO(&FDset);
        FD_SET (this->Fd,&FDset);  // set server socket id to FDset as part of select set

        HighestFD=this->Fd ;    // initialize highest FD to server socket for the first time (need to be +1 for select operation see further)

        for (long wi=0;wi<ClientSockets.size();wi++)
                    {
                     FD_SET(ClientSockets[wi]->Fd,&FDset);
                     if (ClientSockets[wi]->Fd > HighestFD)
                                            HighestFD=ClientSockets[wi]->Fd;
                    }


        FDsetMtx.unlock();
        return;
    }// createFDSet


    /** @brief setServerPerformance sets server performance monitoring on/off */
    void setServerPerformance(bool pOnOff)
    {
      PerfFlag=pOnOff;
      if ((PerfFlag) && (ServerPMS==nullptr))
            ServerPMS = new ZServerPMS;

      _Base::setSocketPerformance(pOnOff);
    }

    ZThread*    ServerThread=nullptr;
    int         Port;

    bool        PerfFlag=false; /* performance monitoring flag*/
    ZServerPMS* ServerPMS=nullptr;  /* performance monitor data for servers*/

    bool        RunSwitch=false;

//    ZServerPMS ServerPMS;
    ZThreadState_type  ServerState=ZTHS_Active;
};// ZServerSelectBase

static ZArray<ZThread*>             EndedThreads;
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




/* ===============Template methods code=============================*/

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
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::serverSetup
                                            (int             pPort,
                                            int              pFamily,
                                            ZAuthMethod_type      pAuthType,
                                            ZApplicationClient_Functor       pUserFunction,
                                            clientCancelCallback  pClientCancelRoutine,
                                            ZAuthenticate_Functor         pAuthenticate, // =nullptr most of the case.Replaced by ZAuthMethod_type: excepted for specific authentication (ZAuthMethod_type ZAUT_Specific)
                                            const int        pMaxConnections,
                                            const int        pSelectTimeout,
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
    if (pSelectTimeout<1)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_OUTBOUNDLOW,
                              Severity_Fatal,
                              "SelectTimeout must have a value greater than 0 (cannot be 0 or negative)");
        ZException.exit_abort();
        }
    SelectTimeout = ::setTimevalFromMicroSeconds(pSelectTimeout);
    ReadTimeout = pReadTimeout;
    WriteTimeout = pWriteTimeout;


/* following is done within zsetup()
    Family = pFamily;
    Port = htons((in_port_t)pPort.toLong());
*/
    utf8VaryingString wHost="";
    wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty utf8VaryingString for current host (loopback)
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


template<class _ClientSocketType,class _ServerSocketType>
int
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::searchPort (int pBasePort , int pMaxPort)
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

while ((wSt!=ZS_SUCCESS)&&(pBasePort < pMaxPort))
  {
  pBasePort++;
  wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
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
  fprintf (stdout,"find available port <%d>\n",pBasePort);
  return pBasePort;
}
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::serverSetup
        (int                  pPort,
        int                   pFamily,
        ZRunThread            pRunThreadFunction,
        clientCancelCallback  pClientCancelRoutine,
        const int             pMaxConnections,
        const int             pSelectTimeout,
        const bool            pNonBlocking,
        const int             pReadTimeout,
        const int             pWriteTimeout)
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
  if (pSelectTimeout<1)
  {
    ZException.setMessage(_GET_FUNCTION_NAME_,
        ZS_OUTBOUNDLOW,
        Severity_Fatal,
        "SelectTimeout must have a value greater than 0 (cannot be 0 or negative)");
    ZException.exit_abort();
  }
  SelectTimeout = ::setTimevalFromMicroSeconds(pSelectTimeout);
  ReadTimeout = pReadTimeout;
  WriteTimeout = pWriteTimeout;


  /* following is done within zsetup()
    Family = pFamily;
    Port = htons((in_port_t)pPort.toLong());
*/
  utf8VaryingString wHost="";
  wSt=_ServerSocketType::zsetup(wHost, // setup socket for current host : must be an empty string for current host (loopback)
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


template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::zstartServer(void)
{

    fprintf (stdout,"%s>> Creating server thread\n",_GET_FUNCTION_NAME_);
    ServerThread= new ZThread(nullptr);
    ServerThread->setIdentity("Server$root");
    ServerThread->startNoLoopVariadic(&runServerThread,this,nullptr);
    fprintf (stdout,"%s>> server thread created\n",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
}
/**
 * @brief ZServerSelect::runServerThread invokes the main server thread (unique) that will listen and manage connections
 * It creates clients threads
 * @param pArglist a ZArglist containing a unique row pointing to ZServerSelect current object
 * @return
 */
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::runServerThread(ZArgList*pArglist)
{


ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>* wServer =
        static_cast<ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>*>(pArglist->Tab(0));
ZStatus wSt=runCore (wServer);
    return wSt;
}// runServerThread

/**
 * @brief ZServerSelect::runCore runs the code for either being in main process thread or within a dedicated server thread
 * @param wServer
 * @return
 */
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::runCore(ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>*wServer)
{
ZStatus     wSt;
timeval     wSelectTimeout;
fd_set      wFDset,wFDsetExc;
int         wSocketNb=0; // returned by select : number of file descriptors available for a read operation
//ZServerPMS wPMS;


    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,
                 "%s>> Server will listen to new connections.\n"
                 " Port number is %d\n"
                 "Max connections number is set to <%ld>\n"
                 "Select timeout is set to <%ld> seconds <%ld> microseconds\n"
                 "Client socket set-up:\n"
                 "      NonBlocking     <%s>\n"
                 "      read timeout is <%ld> \n"
                 "      write timeout is <%ld> \n"
                 "-----------------------------------------------------------\n",
                 _GET_FUNCTION_NAME_,
                 wServer->Port,
                 wServer->MaxConnections,
                 wServer->SelectTimeout.tv_sec,
                 wServer->SelectTimeout.tv_usec,
                 "Blocking",
                 wServer->ReadTimeout,
                 wServer->WriteTimeout);
        }


    if ((wServer->PerfFlag)&& (wServer->ServerPMS))
      {
            wServer->ServerPMS->Start.getCurrentTime();
            wServer->ServerPMS->TimerProcessing.start();
      }
    if ((wSt=wServer->zlisten(wServer->MaxConnections))!=ZS_SUCCESS)
                                            return wSt;
    FD_ZERO(&wServer->FDset);     // initialize FDset to zero using select macro

    FD_SET (wServer->Fd,&wServer->FDset);  // set server socket id to FDset as part of select set

    int wCount=0;
    wServer->HighestFD=wServer->Fd ;    // initialize highest FD to server socket for the first time (need to be +1 for select operation see further)

    while (true)
    {

    wSocketNb=0;


    while (wSocketNb==0)  // while timeout
    {
    wSelectTimeout = wServer->SelectTimeout; // reset by select operation. needs to be updated

    memmove(&wFDset,&wServer->FDset,sizeof(wServer->FDset));

    if ((wServer->PerfFlag)&& (wServer->ServerPMS))
            {
            wServer->ServerPMS->TimerProcessing.end();
            wServer->ServerPMS->ProcessingTime +=wServer->ServerPMS->TimerProcessing.getDeltaTime();

            wServer->ServerPMS->TimerIdle.start();
            }

    wSocketNb = select((wServer->HighestFD + 1),
                       &wFDset,     // capture read operations
                       nullptr,     // do not capture write operations
                       &wFDsetExc,     // [do not] capture sockets in exception state
                       &wSelectTimeout);  // time out for select has been set previously
//    nullptr);  // no timeout for debug

    if ((wServer->PerfFlag)&& (wServer->ServerPMS))
            {
            wServer->ServerPMS->TimerIdle.end();
            wServer->ServerPMS->SelectWaitTime +=wServer->ServerPMS->TimerIdle.getDeltaTime();

            wServer->ServerPMS->TimerProcessing.start();
            }


    if (wSocketNb == SOCKET_ERROR)
        {
        ZException.getErrno(-1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKSELECT,
                             Severity_Error,
                             "Error during socket select ");
        if (__ZNETVERBOSE__)
                {
                fprintf(stderr,"%s>>Error during select operation \n",_GET_FUNCTION_NAME_);
                ZException.printLastUserMessage(stderr);
                }
        return ZS_SOCKSELECT;
        }

    wSt=wServer->ServerThread->processEventQueue();
    if (wSt!=ZS_SUCCESS) // Break status could be ZS_CANCEL or any bad status returned by an executed user function
                    break;


    }// while wSocketNb==0
//-----------Test and process server instructions here ---------


    if (wSt!=ZS_SUCCESS) // Break status could be ZS_CANCEL or any bad status returned by an executed user function
                    break;
//----------Test server socket for incoming connection---------

    if (FD_ISSET(wServer->Fd,&wFDset))        // is there a new connection ? (server socket is ready to read when a new connection is requested)
        {
        wSt=wServer->handleNewConnection();  // create client thread for accepting new connection
        wSocketNb--;                // decrease the socket number to test
        }
//---------Test sockets for ready to read state-------------------
    wCount=0;
    for (long wi=0;(wi<wServer->ClientSockets.size())&&(wCount<wSocketNb);wi++)

        {
        int wFd = wServer->ClientSockets[wi]->Fd;
        if (FD_ISSET(wFd,&wFDset)) // a read must occur on the given FD
            { // handle read
            wCount++;
//            ClientArguments[wi]->MtxCond->signal(); // wake-up the corresponding client thread : it must tread the incomming read
            wServer->ClientThreads[wi]->wakeup(); // wake-up the corresponding client thread : it must treat the incomming read
            }
        }// for


    wServer->manageEndedClients();  // Server must clean Clients that could have been exited or cancelled

    wServer->createFDSet();



    }// while true

    wServer->zserverClose(); // cancel all active threads and quit server

    return wSt;
}//runCore


//================Non static server run()===========================================================

template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::run_mainProcess(void)
{
    return runCore(this);
}
/**
 * @brief ZServerSelect::runClientThread runs the client's thread
 *
 *      - cast appropriately arguments to local data
 *      - initiate atThreadExit ZExitHandler (local to thread) with appropriate pointer to ZThread exit routine queue
 *          Nota bene ExitRoutines queue has been initialized with appropriate data by launch function.
 *
 *      Process until ZS_CANCEL or ZS_EXIT.
 *
 * @param pClientArgument a pointer to a ZArgList containing
 *
 *              Depth
 *
 *              -5          pointer to Client Socket (SocketServer*)
 *              -4          pointer to User defined function
 *              -3          pointer to ZAuthMethod_type
 *              -2          pointer to Application specific Authenticate function
 *              -1          pointer to Application specific Autenticate first argument
 *              lastIdx()   pointer to Application specific Autenticate second argument
 *
 * @return
 */

template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::runClientThread(ZArgList *pArgList)
{
ZStatus wSt;
utf8VaryingString wAuthObject;
// Cast appropriately Argument data from ZArgList

/*    fprintf(stdout,"%s>> Arguments:\n",_GET_FUNCTION_NAME_);
    for (long wi=0;wi<pArgList->size();wi++)
            fprintf (stdout,"%ld>> <%p>\n",wi,pArgList->Tab[wi]);*/

    ZAuthMethod_type wAuthType = *static_cast<ZAuthMethod_type*>(pArgList->popR());
    ZAuthenticate_Functor wAuthenticate = reinterpret_cast<ZAuthenticate_Functor>(pArgList->popR());
    ZApplicationClient_Functor wClientFunction = reinterpret_cast<ZApplicationClient_Functor>(pArgList->popR());
    _ClientSocketType* wSocket = static_cast<_ClientSocketType*> (pArgList->popR());


// setup cancel routine locally to the executing thread context

 //   atThreadExit.setLocalExitFunctionsQueue(&ThisThread->ExitRoutinesQueue);


    switch (wAuthType)
        {
        case ZAUT_Base:
            {
            wSt= ZAuthenticate_baseS<_ClientSocketType>(wSocket,&wAuthObject);
            break;
            }
        case ZAUT_LDAP:
                {
#ifdef __USE_LDAP__
                wSt= ZAuthenticate_LDAPS<_ClientSocketType>(wSocket,&wAuthObject);
#else
                ZException.setMessage(_GET_FUNCTION_NAME_,
                                      ZS_INVOP,
                                      Severity_Fatal,
                                      " ZAUT_LDAP authentication method is requested while LDAP is not available on this platform");

                ZException.exit_abort();
#endif
                break;
                }
        case ZAUT_Specific:
                {
                wSt= (*wAuthenticate) (wSocket,&wAuthObject);
                break;
                }
    case ZAUT_Noauthentication:
            {
            if (__ZNETVERBOSE__)
                    fprintf(stdout,
                            "%s>> no authentication requested : connection accepted\n",_GET_FUNCTION_NAME_);
            wAuthObject="NotAuthenticated";
            wSt= ZS_SUCCESS;
            break;
            }
        default:
                {
                ZException.setMessage(_GET_FUNCTION_NAME_,
                                      ZS_INVTYPE,
                                      Severity_Severe,
                                      "Invalid Authentication type");
                wSt=ZS_INVTYPE;
                }
        }// switch


    if (wSt!=ZS_SUCCESS)
        {
        if (__ZNETVERBOSE__)
                    {
                   ZException.printUserMessage(stderr);
                   fprintf (stderr,"%s>> Terminating client thread - thread id <%ld>\n",
                            _GET_FUNCTION_NAME_,
                            (long)getThisThread()->ThreadId.get_Native_Handle());
                    }
                wAuthObject="Unauthorized";
        } // wSt!= ZS_SUCCESS

    getThisThread()->addIdentity("$");
    getThisThread()->addIdentity(wAuthObject.toCChar());

    while (wSt==ZS_SUCCESS)
        {
//------Entering in condition wait mode: waiting for socket available for reading----------------------

/*  Waiting for available read is made in ZSocketSelect::zread and it processes Thread Event Queue */

//------Now calling user's function--------------------------

        wSt=(*wClientFunction)(wSocket);

        if (wSt!=ZS_SUCCESS)
                                {
                                break;
                                }
//-------Here process event queue ----------------

        wSt=getThisThread()->processEventQueue();

        }// while true

            if (__ZNETVERBOSE__)
                {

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

template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::zserverClose(void)
{
    stopAllClients();
    return _ServerSocketType::zclose();
}//zclose


template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::clearOneClientData(const ZThread_Id &pId)
{
    ClientThreads.lock();
    for (long wi=0;wi<ClientThreads.size();wi++)
                if (ClientThreads[wi]->getId()==pId)
                                    {
                                    ClientThreads.erase(wi);
                                    ClientSockets.erase(wi);
                                    ClientThreads.unlock();
                                    return ZS_FOUND;
                                    }
    ClientThreads.unlock();
    return ZS_NOTFOUND;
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
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::registerClientCancellation(clientCancelCallback pClientCancelRoutine)
{
    ClientCancelCallback=pClientCancelRoutine;
//    atThreadExit.registerLocalExit(pClientCancelRoutine,pClientCancelArgument);
}
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::registerServerCancellation(serverCancelCallback pClientCancelRoutine)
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
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::sendCancelToClient(long pClientRank)
{
//    ClientToCancel = pClientRank;
    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> sending client cancel event to client thread rank <%ld>\n",
                _GET_FUNCTION_NAME_,
                pClientRank);
    if ((ClientThreads[pClientRank]->getState()>0x10)||(ClientThreads[pClientRank]->getState()<2))
                    fprintf (stderr,"%s>> Warning trying to send signal to a non active ZThread. State is <%d>\n",
                             _GET_FUNCTION_NAME_,
                             ClientThreads[pClientRank]->getState());

//    ClientThreads[pClientRank]->setState(ZTHS_CancelRequested);
    ClientThreads[pClientRank]->cancelRequest();
    ClientThreads[pClientRank]->wakeup();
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
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::verifyClientAndKill(long pClientRank)
{
ZStatus wSt;
_ClientSocketType* wClientSocket=ClientSockets[pClientRank];
ZThread_Base* wClientThread = ClientThreads[pClientRank];

    while (true)
    {
    if (ClientThreads[pClientRank]->getState()==ZTHS_Terminated)
            {
            if (__ZNETVERBOSE__)
                fprintf(stdout,
                        "%s>> Client thread <%ld> has been normally terminated.\n",
                        _GET_FUNCTION_NAME_,
                        ClientThreads[pClientRank]->getId());
            break;
//            goto verifyClientAndKill_end;
            }
    zsleep (500);


    if (ClientThreads[pClientRank]->getState()==ZTHS_Terminated)
                    {
                    if (__ZNETVERBOSE__)
                        fprintf(stdout,
                                "%s>> Client thread <%ld> has been normally terminated.\n",
                                _GET_FUNCTION_NAME_,
                                ClientThreads[pClientRank]->getId());
                    break;
//                    goto verifyClientAndKill_end;
                    }
// Naughty thread : must be killed

    ClientThreads[pClientRank]->kill(); // manages mutex lock/unlock

    wSt=wClientSocket->zclose(); // close the client socket

    if (wSt!=ZS_SUCCESS)
            wClientSocket->zshutdown(); // shutdown the client socket


    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> Client thread <%ld> was not responding before timeout. It has been killed and related socket closed or shut down.\n",
                _GET_FUNCTION_NAME_,
                ClientThreads[pClientRank]->getId());

    } // while true
verifyClientAndKill_end:

    // delete client objects (Socket and thread) and remove data

    delete wClientSocket;
    delete wClientThread;

    ClientSockets.erase(pClientRank);
    ClientThreads.erase(pClientRank);

    return;
}//verifyClientAndKill

/**
 * @brief ZServerSocket::cancelOneClientFromServer
 * @param pClientRank
 */
template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::cancelOneClientFromServer(long pClientRank)
{
    sendCancelToClient(pClientRank);
    verifyClientAndKill(pClientRank);
    return;
}// cancelOneClientFromServer

template<class _ClientSocketType,class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::stopAllClients(void)
{
    ClientThreads.lock();
    ClientSockets.lock();
    for (long wi=0;wi<ClientThreads.size();wi++)
                        {
                        ClientThreads[wi]->cancelRequest();
                        ClientThreads[wi]->wakeup();
                        }
    zsleep(500);
    while (ClientThreads.size()>0)
            {
            ZThread* wThread = ClientThreads.last();
            if (ClientThreads.last()->getState()!=ZTHS_Terminated)
                                            {
                                            wThread->kill();    // should manage chancel signal within each client Thread
                                            wThread->wakeup();
                                            }
            ClientThreads._pop_nolock();
            ClientSockets._pop_nolock();
            }
    ClientThreads.unlock();
    ClientSockets.unlock();
    return;
}




template<class _ClientSocketType, class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::run(const int pMaxConnections)
{

ZStatus wSt;
timeval                     wSelectTimeout;


    if (pMaxConnections<0)
    {
        if (MaxConnections<0)
                MaxConnections = SOMAXCONN ;
    }
    else
        MaxConnections = pMaxConnections;

//--------for select-------------------
int         wSocketNb=0; // returned by select : number of file descriptors available for a read operation

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>> Server will listen to new connections. Max connections number is %ld\n",
                 _GET_FUNCTION_NAME_,
                 MaxConnections);
        }

    //Listen

    if ((wSt=_ServerSocketType::zlisten(MaxConnections))!=ZS_SUCCESS)
                                            return wSt;
    FD_ZERO(&FDset);     // initialize FDset to zero using select macro

    FD_SET (_ServerSocketType::Fd,&FDset);  // set server socket id to FDset as part of select set

    int wCount=0;
    HighestFD=_ServerSocketType::Fd ;    // initialize highest FD to server socket plus one for the first time

    while (true)
    {
//    for (long wi=0;wi<wSocketlist.size();wi++)
//                            FD_SET(wSocketlist[wi],wFDset);

    while (wSocketNb==0)  // while timeout
    {
    wSelectTimeout = SelectTimeout; // reset by select operation. needs to be updated

    wSocketNb = select((HighestFD + 1),
                       &FDset,       // capture read operations
                       nullptr,     // do not capture write operations
                       nullptr,     // do not capture sockets in exception state
                       &wSelectTimeout);  // time out for select has been set previously
//    nullptr);  // for debug

    if (wSocketNb == SOCKET_ERROR)
        {
        ZException.getErrno(-1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKSELECT,
                             Severity_Error,
                             "Error during socket select ");
        return ZS_SOCKSELECT;
        }
    if (ServerState==ZTHS_CancelRequested)
                                    break;  // if cancel requested, force to terminate any client thread and terminate

        }// wSocketNb==0
//-----------Test and process server instructions here ---------


//----------Test server socket for incoming connection---------

    if (FD_ISSET(_ServerSocketType::Fd,&FDset))        // is there a new connection ? (server socket is ready to read when a new connection is requested)
        { // handle new connection
        wSt=handleNewConnection();  // create client thread
        wSocketNb--;                // decrease the socket number to test
        }
//---------Test sockets for ready to read state-------------------
    wCount=0;
    for (long wi=0;(wi<ClientSockets.size())&&(wCount<wSocketNb);wi++)

        {
        int wFd = ClientSockets[wi]->Fd;
        if (FD_ISSET(wFd,&FDset)) // a read must occur on the given FD
            { // handle read
            wCount++;
//            ClientArguments[wi]->MtxCond->signal(); // wake-up the corresponding client thread : it must tread the incomming read
            ClientThreads[wi]->wakeup(); // wake-up the corresponding client thread : it must tread the incomming read
            }
        }// for


    manageEndedClients();
    // Now find highest file descriptor value
#ifdef __COMMENT__
//  Below is not necessary because treated within handlenewconnection()
    HighestFD =Fd;
    for (long wi=0;wi<ClientSockets.size();wi++)
    {
        int wFd = static_cast<ZSocketSelect*> (ClientSockets[wi])->Fd;
//        if (ClientArguments[wi]->Socket->Fd > HighestFD)
//                                        HighestFD = ClientArguments[wi]->Socket->Fd;
        if (wFd > HighestFD)
                    HighestFD = wFd;
    }
#endif // __COMMENT__

    }// while true

//----------Need to cancel any threads----------------
    for (long wi=0;wi<ClientThreads.size();wi++)

        {
        ClientThreads[wi]->cancelRequest();    // set to state CancelRequested
// wake up thread to make it taken into account
        ClientThreads[wi]->wakeup(); // wake up thread to make it taken into account
        }// for


    _ClientSocketType* wClientSocket=nullptr;
    ZThread * wClientThread=nullptr;
    while (ClientSockets.size() > 0)
        {
        wClientSocket = ClientSockets.popR();
        wClientThread = ClientThreads.popR();

        FD_CLR(wClientSocket->Fd,&FDset);  // remove FD from select FD set

        if (wClientThread->getState()!=ZTHS_Terminated)
            {
            wClientThread->kill();
            }

        }// while


    return ZS_SUCCESS;
}// run

template<class _ClientSocketType, class _ServerSocketType>
ZStatus
//ZServerSelectBase<_ClientSocketType,_ServerSocketType>::handleNewConnection(ZTH_Functor prunThread)
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::handleNewConnection(void)
{
    _ClientSocketType * wClientSocket = _ServerSocketType::zaccept();
    if (wClientSocket==nullptr)
                    return ZException.getLastStatus();

/*    FD_SET (wClientSocket->Fd , &FDset);

    if (wClientSocket->Fd > HighestFD)
                                HighestFD = wClientSocket->Fd ;
*/
    addFDSet(wClientSocket->Fd);
    ClientSockets.push(wClientSocket);
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>Creating new client thread\n", _GET_FUNCTION_NAME_);
        }

    ZThread* wThread = new ZThread(ServerThread); /* main server has nullptr as Father */
    wThread->setIdentity("Client");
    wClientSocket->Thread = wThread; // cross reference to ZThread object must be indicated on ZSocketSelect
    wClientSocket->Server = static_cast<ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>*>(this);   // cross reference to Server instance


   threadRoutine *wCancelRoutine =new threadRoutine(ClientCancelCallback,wClientSocket,nullptr);
   wThread->ExitRoutinesQueue.push(wCancelRoutine);

   if (wThread->ArgList!=nullptr)
          delete wThread->ArgList;


   if (RunThread==nullptr)
    wThread->startNoLoopVariadic(&defaultRunThread,
                                  wClientSocket,
                                  UserFunction,
                                  Authenticate,
                                  &AuthType,
                                  nullptr);
   else
     wThread->startNoLoopVariadic(RunThread,
                                 wClientSocket,
                                 nullptr,
                                 nullptr,
                                 &AuthType,
                                 nullptr);


/*    if (!wThread->_start((void*(*)(void*))&runThread,wClientArgument))
                                                return ZException.Status;
*/


    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>Client thread has been created. Thread pid is <%ld>\n", _GET_FUNCTION_NAME_, (long)wThread->getPid());
        }

    return ZS_SUCCESS;
}// handleNewConnection



/**
 * @brief ZServerSelect::runThread
 *
 *      - cast appropriately arguments to local data
 *      - initiate atThreadExit ZExitHandler (local to thread) with appropriate pointer to ZThread exit routine queue
 *          Nota bene ExitRoutines queue has been initialized with appropriate data by launch function.
 *
 *      Process until ZS_CANCEL or ZS_EXIT.
 *
 * @param pClientArgument a pointer to a ZArgList containing
 *
 *              Depth
 *
 *              -3          pointer to Client Socket (SocketServer*)
 *              -2          pointer to User defined function
 *                          pointer to Authenticate type
 *              -1          pointer to Authenticate function
 *                          pointer to ZArgList*
 *              lastIdx()
 *
 * @return
 */
template<class _ClientSocketType, class _ServerSocketType>
ZStatus
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::defaultRunThread(ZArgList *pArgList)
{
ZStatus     wSt;
utf8VaryingString  wAuthObject;
ZDataBuffer wReturn;

// Cast appropriately Argument data from ZArgList

  if (pArgList->count() < 1)
      {
      fprintf(stderr,"ZServerSelectAbstract::runThread-E-IVARGCOUNT Invalid arguments count <%d> while at least 1 was expected.\n",
          pArgList->count());
      return ZS_INVVALUE;
      }
  if  (pArgList->count() < 3)
      {
      fprintf(stdout,"ZServerSelectAbstract::runThread-I-NOAUTH no authentication routine and/or authentication mode specified : no authentication will be processed.\n");
      wAuthObject = "noauth";
      return ZS_SUCCESS;
      }

    ZThread*wThread=getThisThread();
      _ClientSocketType* wSocket = static_cast<_ClientSocketType*> (pArgList->Tab(0));

    if (pArgList->Tab(1)==nullptr)
      {
      fprintf(stdout,"ZServerSelectAbstract::runThread-I-NOAUTH no authentication routine specified : no authentication will be processed.\n");
      wAuthObject = "noauth";
      return ZS_SUCCESS;
      }
    ZApplicationClient_Functor wClientFunction = reinterpret_cast<ZApplicationClient_Functor>(pArgList->Tab(1));
      ZAuthMethod_type wAuthType = *static_cast<ZAuthMethod_type*>(pArgList->Tab(2));


    switch (wAuthType)
        {
        case ZAUT_Base:
            {
            wSt= ZAuthenticate_baseS<_ClientSocketType>(wSocket,&wAuthObject);
            break;
            }
        case ZAUT_LDAP:
            {
#ifdef __USE_LDAP__
            wSt= ZAuthenticate_LDAPS<_ClientSocketType>(wSocket,&wAuthObject);
#else
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_INVOP,
                                  Severity_Fatal,
                                  " ZAUT_LDAP authentication method is requested while LDAP is not available on this platform");

            ZException.exit_abort();
#endif
                break;
            }
        case ZAUT_Specific:
          {
          ZAuthenticate_Functor wAuthenticate;
//          if (pArgList->count() < 5)
//          zbs::ZArgList* wArgList= reinterpret_cast<zbs::ZArgList*>(pArgList->Tab[4]);
          wAuthenticate = reinterpret_cast<ZAuthenticate_Functor>(pArgList->Tab(3));
          wSt= (*wAuthenticate) (wSocket,&wAuthObject,pArgList);
          break;
          }
    case ZAUT_Noauthentication:
            {
            if (__ZNETVERBOSE__)
                    fprintf(stdout,
                            "%s>> no authentication requested : connection accepted\n",_GET_FUNCTION_NAME_);
            wAuthObject = "noauth";
            wSt= ZS_SUCCESS;
            break;
            }
        default:
                {
                ZException.setMessage(_GET_FUNCTION_NAME_,
                                      ZS_INVTYPE,
                                      Severity_Severe,
                                      "Invalid Authentication type");
                wSt=ZS_INVTYPE;
                }
        }// switch


    if (wSt!=ZS_SUCCESS)
        {
        if (__ZNETVERBOSE__)
                    {
                   ZException.printUserMessage(stderr);
                   fprintf (stderr,"%s>> Wrong authentication return status : Terminating client console thread - thread id <%ld>\n",
                            _GET_FUNCTION_NAME_,
                            (long)getThisThread()->get_Native_Handle());
                    }
        wAuthObject="Unauthorized";
        } // wSt!= ZS_SUCCESS

    getThisThread()->addIdentity("$");
    getThisThread()->addIdentity(wAuthObject.toCChar());

    if (wSt==ZS_SUCCESS)
    {
      ZStatusBase wSt1=wSt;
      wSt1=reverseByteOrder_Conditional<ZStatusBase>(wSt1);
      wReturn.setData(&wSt1,sizeof(ZStatusBase));
      wReturn.appendText(" loggin accepted.");
      wSt=wSocket->zbasewrite(wReturn);
    }

    while (wSt==ZS_SUCCESS)
    {
//------Entering in condition wait mode: waiting for socket available for reading----------------------

/*  Waiting for available read is made in ZSocketSelect::zread and it processes Thread Event Queue */

//------Now calling user's function--------------------------

        wSt=(*wClientFunction)(wSocket,pArgList);

        if (wSt!=ZS_SUCCESS)
                                {
                                return wSt;
//                                wExitThread = true;
//                                break;
                                }
//-------Here process event queue from server main thread----------------


        wSt=getThisThread()->processEventQueue();
        if (wSt!=ZS_SUCCESS)
                    return wSt;
//                    wExitThread = true ;


        }// while !wExitThread

            if (__ZNETVERBOSE__)
                {

                fprintf(stdout,"%s>> Client thread terminating with status <%s>\n",
                        _GET_FUNCTION_NAME_,
                        decode_ZStatus(wSt));
                }

        // ---------here signal to main process to remove all client data --------------------
            EndedThreads.lock();
            EndedThreads.push(getThisThread());        // push thread ptr on ended threads queue
            EndedThreads.unlock();

//            wArgument->Socket->zclose();

        // here put thread's cancelling routine
//      wThread->ExitFunction(wThread->ExitArguments); // socket close must be made in ExitFunction
        /*    wThread->setState(ZTHS_Terminated);
            exit (wSt);*/
//            getThisThread()->exitThread(wSt);
    return wSt;
}// runThread

//====================Generic main authentication template routine=======================================

template <class _ClientSocketType>
ZStatus
Authenticate_main(_ClientSocketType*pSocket,ZAuthMethod_type pAuthType,ZStatus (*pAuthenticate) (_ClientSocketType*,utf8VaryingString*),utf8VaryingString* pAuthObject )
{
ZStatus wSt;
switch (pAuthType)
    {
    case ZAUT_Base:
        {
        wSt= ZAuthenticate_baseS<_ClientSocketType>(pSocket,pAuthObject);
        break;
        }
    case ZAUT_LDAP:
            {
#ifdef __USE_LDAP__
            wSt= ZAuthenticate_LDAPS<_ClientSocketType>(pSocket,pAuthObject);
#else
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_INVOP,
                                  Severity_Fatal,
                                  " ZAUT_LDAP authentication method is requested while LDAP is not available on this platform");

            ZException.exit_abort();
#endif
            break;
            }
    case ZAUT_Specific:
            {
            wSt= (*pAuthenticate) (pSocket,pAuthObject);
            break;
            }
case ZAUT_Noauthentication:
        {
        if (__ZNETVERBOSE__)
                fprintf(stdout,
                        "%s>> no authentication requested : connection accepted\n",_GET_FUNCTION_NAME_);
        if (pAuthObject!=nullptr)
                pAuthObject->fromUtf8((const utf8_t*)"NotAuthenticated");
        wSt= ZS_SUCCESS;
        break;
        }
    default:
            {
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_INVTYPE,
                                  Severity_Severe,
                                  "Invalid Authentication type");
            wSt=ZS_INVTYPE;
            }
    }// switch

    return wSt;
}//Authenticate_main


template<class _ClientSocketType, class _ServerSocketType>
void
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::manageEndedClients ()
{
// ----------here process ended threads : remove data-----------------------
ZThread* wThread;

    EndedThreads.lock();

    while (EndedThreads.size()>0)
        {
        wThread = EndedThreads.popRP(&wThread);
        for (long wi=0;wi<ClientThreads.size();wi++)
            {
            if (ClientThreads[wi]->getId()==wThread->getId())
                {
//                   int wFd = SocketFds[wi];
//                FD_CLR(ClientSockets[wi]->Fd,&FDset);                 // remove FD from select FD set
                if (ClientSockets[wi]->isActive())
                                ClientSockets[wi]->zclose(); // will also remove File descriptor from FD set
//                this->removeFDset(ClientSockets[wi]->Fd,&FDset);                 // remove FD from select FD set
                ClientSockets.erase(wi);
                ClientThreads.erase(wi);
//                   SocketFds.erase(wi);
                   break;
                }
            }// for
        } // while

    EndedThreads.unlock();
//---------recompute Highest FD--------------------
    HighestFD = _ServerSocketType::Fd;             // initialize with server main socket fd

    for (long wi=0;wi<ClientSockets.size();wi++)
        {
        int wFd = ClientSockets[wi]->Fd;
        if (wFd > HighestFD)
                        HighestFD = wFd;
        }
    return;
} // manageEndedClients



template<class _ClientSocketType, class _ServerSocketType>
char *
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::getPMSreportAll(ZDataBuffer& pOutput)
{
    ZDataBuffer wOutput;
    ZTime wT;
    char wTimeBuf[25];
    wT.getCurrentTime();
    wT.toString(wTimeBuf,sizeof(wTimeBuf));

    char wOutBuf[cst_outbuf];

    int wRet=snprintf (wOutBuf, cst_outbuf,
             " _______________Clients PMS details as per %s____________________________\n",
             wTimeBuf);

    pOutput=wOutBuf;

    for (long wi=0;wi<ClientSockets.size();wi++)
    {
        snprintf(wOutBuf,cst_outbuf,
                " Client rank %ld Thread id <%ld>\n"
                "___________________________________________________\n",
                wi,
                (long)ClientThreads[wi]->get_Native_Handle());
        pOutput += wOutBuf;
        ClientSockets[wi]->SocketPMS->getSocketReport(wOutput);
        pOutput += wOutput;
    }
    return pOutput.Data;
}// PMSreportAll

template<class _ClientSocketType, class _ServerSocketType>
char*
ZServerSelectAbstract<_ClientSocketType,_ServerSocketType>::getPMSreportClient(long pRank,ZDataBuffer& pOutput)
{
    ZDataBuffer wZDBOut;
    ZTime wT;
    char wTimeBuf[25];
    wT.getCurrentTime();
    wT.toString(wTimeBuf,sizeof(wTimeBuf));
    char wOutBuf[cst_outbuf];


    snprintf (wOutBuf,cst_outbuf,
             " _______________Client PMS per %s____________________________\n",
             wTimeBuf);
    pOutput = wOutBuf;
    if ((pRank<0)||(pRank>ClientSockets.lastIdx()))
            {
            snprintf(wOutBuf,cst_outbuf," no client with rank %ld can be found.\n",pRank);
            pOutput += wOutBuf;
            return pOutput.Data;
            }
    snprintf(wOutBuf,cst_outbuf,
                " Client rank %ld Thread id <%ld>\n"
                "___________________________________________________\n",
                pRank,
                (long)ClientThreads[pRank]->get_Native_Handle());

    pOutput += wOutBuf;
    ClientSockets[pRank]->SocketPMS->getSocketReport(wZDBOut);
    pOutput += wZDBOut;
    return pOutput.Data;

}// PMSreportClient



}// namespace zbs
#endif // ZSERVERSELECTBASE_H
