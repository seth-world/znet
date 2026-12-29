
#include "zserverepollabstract.h"

#include "config/zgeneralparameters.h"


namespace zbs {

ZStatus
ZServerEpollAbstract::loadParameters(utf8VaryingString& pFilePath)
{

}
ZStatus
ZServerEpollAbstract::saveParameters(utf8VaryingString& pFilePath)
{

}

ZStatus
ZServerEpollAbstract::loadAuthorizations(utf8VaryingString& pFilePath)
{

}
ZStatus
ZServerEpollAbstract::saveAuthorizations(utf8VaryingString& pFilePath)
{

}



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




void
ZServerEpollAbstract::setPMS(bool pOnOff)
{
    PerfFlag = pOnOff;

    if (PerfFlag) {
        if (ServerPMS==nullptr) {
            ServerPMS=new ZServerPMS;
        }
        for (size_t wi = 0; _ClientInfoArray.size(); wi++) {
            if (_ClientInfoArray.Tab(wi)->_Socket != nullptr) {
                _ClientInfoArray.Tab(wi)->_Socket->setSocketPerformance(true);
            }
        }
        return;
    }

    /* disable pms for sockets */
    for (size_t wi = 0; _ClientInfoArray.size(); wi++) {
        if (_ClientInfoArray.Tab(wi)->_Socket != nullptr) {
            _ClientInfoArray.Tab(wi)->_Socket->setSocketPerformance(false);
        }
    }
}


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
    AuthMethod = pAuthType;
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


ZStatus
ZServerEpollAbstract::serverSetup(ZApplicationClient_Functor pInLoopRoutine,
                                  clientCancelCallback    pClientCancelRoutine)
{
    ZStatus wSt;
    int wRet=0;

    RunSwitch=false;
    Port=GeneralParameters._Port;
    Authenticate=nullptr;
    NonBlocking = GeneralParameters._NonBlocking;
    MaxConnections = GeneralParameters._MaxConnections;
    if (MaxConnections<0)
    {
        MaxConnections = SOMAXCONN ;
        _ErrorLog.infoLog("ZServerEpollAbstract::serverSetup-I-DEFVAL Max connections is less than zero. set to max connections %d",SOMAXCONN);
    }
    UserFunction = pInLoopRoutine;
    ClientCancelCallback = pClientCancelRoutine;
    AuthMethod = GeneralParameters._AuthMethod;
    if (GeneralParameters._EpollTimeoutMS<1)
    {
        _ErrorLog.createZException(_GET_FUNCTION_NAME_,
                              ZS_OUTBOUNDLOW,
                              Severity_Fatal,
                              "Epoll timeout must have a value greater than 0 (cannot be 0 or negative) NB: current epoll timeoutMS is %d",GeneralParameters._EpollTimeoutMS);
/*        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_OUTBOUNDLOW,
                              Severity_Fatal,
                              "Epoll timeout must have a value greater than 0 (cannot be 0 or negative) NB: current epoll timeoutMS is %d",GeneralParameters._EpollTimeoutMS);
*/
        ZException.exit_abort();
    }
    _EpollTimeout = ::setTimevalFromMicroSeconds(GeneralParameters._EpollTimeoutMS);
    ReadTimeout = GeneralParameters._ReadTimeoutMS;
    WriteTimeout = GeneralParameters._WriteTimeoutMS;


    PerfFlag = __ZNETSERVERPERFORMANCE__;
    if (PerfFlag) {
        ServerPMS = new ZServerPMS;
        _ErrorLog.infoLog("ZServerEpollAbstract::serverSetup-I-PMSSET Performance monitoring is on.");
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
                                GeneralParameters._Port,       // for pPort
                                GeneralParameters._SocketFamily,     // with pFamily = AF_INET or AF_INET6 or AF_UNSPEC
                                AI_PASSIVE,  // flag is : accept any incoming connection for bind purpose
                                -1,          // For server :  NonBlocking : no option (default value : blocking socket)
                                -1,         // For server : no read timeout  (default value)
                                -1,         // For server :  no write timeout (default value)
                                &_ErrorLog);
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
    AuthMethod = ZAUT_Nothing;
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
                                            &AuthMethod,
                                            Authenticate,/* user specific authenticate routine mostly ignored but mandatory in case wServer->AuthType == ZAUT_Specific */
                                            nullptr);

    } else if (RunThread==nullptr) { /* if no specific thread loop */

        /* a client routine has been defined : it will run inside runClientThread main loop at each read/write operation */
        wRes=wThread->startNoLoopVariadic(&runClientThread,
                                            pSocket,     /* client socket for server */
                                            ServerEpoll, /* ZServerEpoll object in this case */
                                            UserFunction,/* In this case UserFunction is mandatory : will run inside runClientThread loop */
                                            &AuthMethod,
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
                                            &AuthMethod,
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


} // namespace zbs
