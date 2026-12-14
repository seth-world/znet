#ifndef ZCONSOLEEPOLL_CPP
#define ZCONSOLEEPOLL_CPP

#include "zbasenet/zconsoleepoll.h"
//#include <ztoolset/zstrings.h>

using namespace zbs;

ZConsoleEpoll::ZConsoleEpoll(ZServerEpollAbstract *pManagedServer) : ZServerEpollAbstract(this, true) , ManagedServer(pManagedServer)
{
    assert(pManagedServer!=nullptr);
}

/**
 * @brief ZConsole::zsetup uses the same parameters as ZServerSelect to which ZConsole relates excepted
 *
 *  - Port number : console port number : must be given in input
 *  - No user function : User function is coreConsole
 *  - MaxConnection : 1
 *  - userClientCancelRoutine : Console cancel routine
 *
 *  Parameters for ZServerSelect used :
 *  - pFamily
 *  - ZAuthMethod_type
 *  - ZAuth_Functor
 *  - SelectTimeout
 *  - NonBlocking flag if any
 *  - pReadTimeout
 *  - pWriteTimeout
 *
 * @param pServer
 * @return
 */
#ifdef __COMMENT__
ZStatus
ZConsoleEpoll::consoleSetup( int pConsolePort)
{
    ZStatus wSt=serverSetup(  pConsolePort,
                              ManagedServer->Family,
                              ManagedServer->AuthType,
                              nullptr,                      // user client functor will be defined later (because not the same functor)
                              nullptr,                      // user client cancel routine idem
                              ManagedServer->Authenticate,  // same authentication process as main server
                              1,                            // MaxConnections is 1 : only 1 console client allowed per server
                              ::getMicroSecondsFromTimeval( ManagedServer->_EpollTimeout),
                              ManagedServer->NonBlocking,
                              ManagedServer->ReadTimeout,
                              ManagedServer->WriteTimeout
                              );
    return wSt;

ZStatus wSt=ZS_SUCCESS;
    ManagedServer = pServer;
    wSt=serverSetup(pConsolePort,            // Console port is not the same as the one from server to manage
                           ManagedServer->Family,       // socket family : INET or INET_6
                           ManagedServer->AuthType,
                           nullptr,                 // user client functor will be defined later (because not the same functor)
                           nullptr,                 // user client cancel routine idem
                           ManagedServer->Authenticate,
                           1,                       // MaxConnections is 1 : only 1 console client allowed per server
                           ::getMicroSecondsFromTimeval( ManagedServer->_EpollTimeout),
                           ManagedServer->NonBlocking,
                           ManagedServer->ReadTimeout,
                           ManagedServer->WriteTimeout);


/*    _Base::UserFunction = &doConsole;
    _Base::ClientCancelRoutine = &cancelConsole;*/
    return wSt;

}// consoleSetup

#endif // __COMMENT__

ZStatus
ZConsoleEpoll::zstartConsole(void)
{
    if (ManagedServer==nullptr)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_INVOP,
                              Severity_Fatal,
                              "Cannot start console. Please setup console first (Managed server is missing).");
        ZException.exit_abort();
        }
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> Creating Console thread\n",_GET_FUNCTION_NAME_);
        ServerThread= new ZThread;
    ServerThread->setIdentity("ConsoleServer$root");
    ServerThread->startNoLoopVariadic(&runConsoleThread,this,nullptr);
    if (__ZNETVERBOSE__)
        fprintf (stdout,"%s>> Console thread created\n",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
}//zstartConsole
/**
 * @brief ZServerSelect::runServerThread invokes the main server thread (unique) that will listen and manage connections
 * It creates clients threads
 * @param pArglist a ZArglist containing a unique row pointing to ZServerSelect current object
 * @return
 */
ZStatus
ZConsoleEpoll::runConsoleThread(ZArgList*pArglist)
{

ZConsoleEpoll* wConsole = static_cast<ZConsoleEpoll*>(pArglist->Tab(0));
ZStatus wSt=ZConsoleEpoll::runCoreConsole (wConsole);
    return wSt;
}// runServerThread
/**
 * @brief ZServerSelect::runCore runs the code for either being in main process thread or within a dedicated server thread
 * @param wServer
 * @return
 */
ZStatus
ZConsoleEpoll::runCoreConsole(ZConsoleEpoll* wConsole)
{
ZStatus     wSt;
timeval     wEpollTimeout;
#define __MAX_EVENTS__  10
int wRet=0;
struct epoll_event wEpollEvent , wEventArray[__MAX_EVENTS__];

int         wSocketNb=0; // returned by select : number of file descriptors available for a read operation

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>> Console will listen to new connections.\n"
                 " Port number is %d\n"
                 "Max connections number is set to <%ld>\n"
                 "Epoll timeout is set to <%ld> seconds <%ld> microseconds\n"
                 "Client socket set-up:\n"
                 "      NonBlocking     <%s>\n"
                 "      read timeout is <%ld> \n"
                 "      write timeout is <%ld> \n"
                 "-------------------------<%s>----------------------------------\n",
                 _GET_FUNCTION_NAME_,
                 wConsole->Port,
                 wConsole->MaxConnections,
                 wConsole->_EpollTimeout.tv_sec,
                 wConsole->_EpollTimeout.tv_usec,
                 "Blocking",
                 wConsole->ReadTimeout,
                 wConsole->WriteTimeout,
                ZTime::getCurrentTime().toString().toCChar());
        }


    if (__ZNETPERFORMANCE__)
            {
            wConsole->ServerPMS->Start.getCurrentTime();
            wConsole->ServerPMS->TimerProcessing.start();
            }




    errno=0;
    wConsole->epollFd = epoll_create1(0);
    if (wConsole->epollFd<0)  {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Error,
                            "error while creating epoll environment (epoll_create)");
        return ZS_SYSTEMERROR;
    }

    /* creating epoll context */

    wEpollEvent.data.fd = wConsole->ZServerSocket::Fd ;   //   ZServerSocket::Fd  (listen socket) is prefixed for readability.
    //    wEpollEvent.events = EPOLLOUT | EPOLLIN | EPOLLET;   // in input/output and with Edge Triggered option
    wEpollEvent.events = EPOLLIN ;   // in input and WITHOUT Edge Triggered option

    wRet = epoll_ctl (wConsole->epollFd, EPOLL_CTL_ADD, wConsole->ZServerSocket::Fd, &wEpollEvent); // add server listen fd to epoll base
    if (wRet < 0)
    {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Fatal,
                            "fatal error while adding server socket fd (listen) to epoll context (epoll_ctl)");
        close(wConsole->epollFd);
        return ZS_SYSTEMERROR;
    }

    wSt=wConsole->ServerThread->processEventQueue(); // Break status could be ZS_CANCEL or any bad status returned by an executed user function

    // listen thru epoll

    while (wSt==ZS_SUCCESS ) {
        errno=0;
        int wNbFds = epoll_wait(wConsole->epollFd, wEventArray, __MAX_EVENTS__, -1);

        if ((wConsole->PerfFlag)&& (wConsole->ServerPMS)) {
            wConsole->ServerPMS->TimerProcessing.end();
            wConsole->ServerPMS->ProcessingTime +=wConsole->ServerPMS->TimerProcessing.getDeltaTime();

            wConsole->ServerPMS->TimerIdle.start();
        }

        if (wNbFds < 0) {
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKLISTEN,
                                Severity_Severe,
                                "Error while epoll waits (listen) for event (epoll_wait)");
            wSt =  ZS_SOCKLISTEN;
            break;
        }

        /* see end of loop
    *
    wSt=wServer->ServerThread->processEventQueue(); // Break status could be ZS_CANCEL or any bad status returned by an executed user function
    if (wSt!=ZS_SUCCESS) // Break status could be ZS_CANCEL or any bad status returned by an executed user function
      break;
    */
        for (int wi = 0; wi < wNbFds; wi++) { /* scroll list of input request on fds */
            while (true) {
                if (wEventArray[wi].data.fd == wConsole->ZServerSocket::Fd) {  /* new connection request ? */

                    zbs::ZBaseSocket * wSocket = new zbs::ZBaseSocket;
                    //                wClientSocket->AddressLen = sizeof(wClientSocket->AddressBulk);  // already done in ZSocket constructor
                    errno=0;
                    //                  ------
                    wSocket->Fd = accept(wConsole->ZServerSocket::Fd, (struct sockaddr *)&wSocket->AddressBulk, (socklen_t*)&wSocket->AddressLen);
                    //                  ------
                    if (wSocket->Fd < 0)
                    {
                        delete wSocket;
                        ZException.getErrno(-1,
                                            _GET_FUNCTION_NAME_,
                                            ZS_SOCKACCEPT,
                                            Severity_Error,
                                            "Error while accepting new connection");
                        return ZS_SOCKACCEPT;
                    }

                    if (__ZNETVERBOSE__) {
                        fprintf (stdout,"%s>> Server is accepting a new connection at %s\n", _GET_FUNCTION_NAME_,ZTime::currentTime().toString());
                    }


                    wConsole->handleNewConnection(wSocket,&wConsole->_ErrorLog);
                    break;
                } // /* new connection request ? */

                /* here input from client socket : events[n].data.fd */

                ZClientInfo<ZBaseSocket>* wCI = wConsole->_ClientInfoArray.getBySocketFd(wEpollEvent.data.fd);
                if (wCI==nullptr) {
                    break;
                }
                wCI->_Thread->wakeup();
                break;
            } // while true

        }//for (int wi = 0; wi < wNbFds; wi++)


        // ----------tests--------------
        //   sleep (5);
        //   printf (" ---Test--- cancelling client <%ld>\n",ClientThreads.lastIdx());
        //   cancelOneClientFromServer(ClientThreads.lastIdx());
        //    break;
        // ---------end tests--------------


        wConsole->manageEndedClients();  // Server must clean Clients that could have been exited or cancelled

        wSt=wConsole->ServerThread->processEventQueue(); // Break status could be ZS_CANCEL or any bad status returned by an executed user function

    }// while (wSt==ZS_SUCCESS )


    wConsole->zserverInThreadShutdown(); // in thread routine : cancel all active threads and quit server

    return wSt;
}//runCoreConsole

/**
 * @brief ZServerSelect::handleNewConnection Manages to create a new client thread, its socket and its data
 * @return
 */
#ifdef __DEPRECATED__
ZStatus
ZConsoleEpoll::handleNewConsoleConnection(void)
{
    if (__ZNETPERFORMANCE__) {
        ServerPMS->AcceptClients++;
    }

    ZBaseSocket * wClientSocket = zaccept();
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
        fprintf (stdout,"%s>Creating new client console thread\n", _GET_FUNCTION_NAME_);
        }

    ZThread* wThread = new ZThread;
    wThread->setType(ZTH_Inherit|ZTH_Joinable);  // this is default

//    wClientSocket->Thread = wThread; // cross reference to ZThread object must be indicated on ZSocketSelect
//    wClientSocket->Server = this;       // cross reference to Server instance

    wThread->registerExitFunction(serverCancelRoutine,wClientSocket,nullptr);

    wThread->startNoLoopVariadic(&ZConsole::runConsoleClientThread,
                          wClientSocket,    // console socket
                          this,             // pass current ZConsole object as argument
                          Authenticate,
                          &AuthType,
                          nullptr);

    wThread->setIdentity("ConsoleClient");

    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>>New Client console thread has been created. Console thread rank is <%ld>\n",
                 _GET_FUNCTION_NAME_,
                 ClientThreads.lastIdx());
        }

    return ZS_SUCCESS;
}// handleNewConsoleConnection
#endif // __DEPRECATED__

ZStatus
ZConsoleEpoll::sendClientDesc(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket,const long pClientRank)
{
ZDataBuffer wReturn;
ZConsoleHeader_type wZCHD=ZCHD_Data;
utf8VaryingString wHostAddress;
ZThread_Native_Handle_type wId;
ZThreadState_type wState;
ZBaseSocket* wClientSocket;
utf8VaryingString wThreadDesc;

    zbs::ZServerEpollAbstract * wSrv=static_cast<ZServerEpollAbstract *>(pConsole->ManagedServer);
    wId=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Thread->get_Native_Handle();
    wState=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->getState();
    wThreadDesc=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Thread->getIdentity();

    wClientSocket =pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Socket;

    wHostAddress.clear();
    wHostAddress.allocateUnitsBZero(50);
    inet_ntop(wClientSocket->Family,&wClientSocket->AddressBulk,(char*)wHostAddress.toCChar(),49);


    /* return message :
     *              ZCHD_Data           (ZConsoleHeaderBase)
     *              Host address        (utf8VaryingString)
     *              Thread description  (utf8VaryingString)
     *              Thread id           (unsigned long int pthread_t ZThread_Native_Handle_type)
     *              Thread state        (ZThreadStateBase uint16_t)
     */

    wReturn.clear();
    wReturn.setData(&wZCHD,sizeof(ZConsoleHeader_type));
    wHostAddress._exportURF(wReturn);
    wThreadDesc._exportURF(wReturn);
    URFexportAtomic<ZThread_Native_Handle_type>(wId,wReturn,nullptr);
    URFexportAtomic<ZThreadStateBase>(wState,wReturn,nullptr);
 /*
    wReturn.appendData(wThreadDesc.content,cst_desclen);
    wReturn.appendData(wHostAddress.toCChar(),wHostAddress.strlen()+1);  // include __END_OF_STRING__ (0)
    wReturn.appendData(&wId,sizeof(ZThread_Native_Handle_type));
    wReturn.appendData(&wState,sizeof(ZThreadStateBase));
*/
    return pSocket->zbasewrite(wReturn);
}

ZStatus
ZConsoleEpoll::sendClientPMS(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket,const long pClientRank)
{
    ZDataBuffer wReturn;
    ZConsoleHeader_type wZCHD=ZCHD_Data;
    utf8VaryingString wHostAddress;
    ZThread_Native_Handle_type wId;
    ZThreadState_type wState;
    ZBaseSocket* wClientSocket;
    utf8VaryingString wThreadDesc;

    wId=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Thread->get_Native_Handle();
    wState=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->getState();
    wThreadDesc=pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Thread->getIdentity();

    wClientSocket =pConsole->ManagedServer->_ClientInfoArray[pClientRank]->_Socket;

    wHostAddress.clear();
    wHostAddress.allocateUnitsBZero(50);
    inet_ntop(wClientSocket->Family,&wClientSocket->AddressBulk,(char*)wHostAddress.toCChar(),49);


    /* return message :
     *              ZCHD_Data           (ZConsoleHeaderBase)
     *              Host address        (utf8VaryingString)
     *              Thread description  (utf8VaryingString)
     *              Thread id           (unsigned long int pthread_t ZThread_Native_Handle_type)
     *              Thread state        (ZThreadStateBase uint16_t)
     */

    wReturn.clear();
    wReturn.setData(&wZCHD,sizeof(ZConsoleHeader_type));
    wHostAddress._exportURF(wReturn);
    wThreadDesc._exportURF(wReturn);
    URFexportAtomic<ZThread_Native_Handle_type>(wId,wReturn,nullptr);
    URFexportAtomic<ZThreadStateBase>(wState,wReturn,nullptr);
    /*
    wReturn.appendData(wThreadDesc.content,cst_desclen);
    wReturn.appendData(wHostAddress.toCChar(),wHostAddress.strlen()+1);  // include __END_OF_STRING__ (0)
    wReturn.appendData(&wId,sizeof(ZThread_Native_Handle_type));
    wReturn.appendData(&wState,sizeof(ZThreadStateBase));
*/
    return pSocket->zbasewrite(wReturn);
}

ZStatus
ZConsoleEpoll::doConsole(ZConsoleEpoll *pConsole, ZBaseSocket* pSocket, ZArgList *pArgList)
{
ZStatus wSt;

ZDataBuffer wInput;
ZDataBuffer wReturn;


ZCMDBase wZCMD=ZCMD_Nothing;
long    wRank=0;
long*   wRankPtr=nullptr;

ZaiErrors ErrorLog;

/*

  List all clients      console sends <ZCMD_listClients>
                        Server returns <ZCMD_listClients><<ZClientDescription 1>><ZClientDescription 2>
                                            ....
                                       <ZCMD_EndOfData>
                        Or             <ZNetException> if errored

  Send all client PMS   console sends  <ZCMD_sendAllPMS>
                        Server returns <ZCMD_sendAllPMS><client id 1><ZSocketPMS><client id 2><ZSocketPMS>
                                            ....
                                       <ZCMD_EndOfData>
                        Or             <ZNetException> if errored


  Send one client PMS   console sends  <ZCMD_sendClientPMS><client rank as a long>
                        Server returns <ZCMD_sendClientPMS><ZThread_id><ZSocketPMS> for the client of given rank
                        Or             <ZNetException> if errored

  send console server PMS       console sends <ZCMD_sendConsoleServerPMS>
                                server returns <ZCHD_Data><ZServerPMS> for console server

  Send console client PMS   console sends  <ZCMD_sendConsoleClientPMS><client rank as a long>
                            Server returns <ZCHD_Data><ZSocketPMS> for the console client
                            Or             <ZCHD_Exception><ZNetException> if errored

  send server PMS       console sends <ZCMD_sendServerPMS>
                        server returns <ZCHD_Data><ZServerPMS> for the managed server (not the one from console)


  Client Sleep  Console sends  <ZCMD_setClientSleep><ZThread_id><milliseconds to sleep as long>
                Server returns Nothing
                deprecated [Server returns <ZNetException> : saying client is requested to sleep]
                Or             <ZCHD_Exception><ZNetException> if errored

  exit console  console sends <ZCMD_exitConsole>
  (disconnect)  server returns Nothing
                deprecated [<ZNetException> : saying console thread will be terminated at request]
                Or             <ZCHD_Exception><ZNetException> if errored


  shutdown      console sends <ZCMD_shutdown>
                server returns Nothing
                deprecated [<ZCHD_Exception> <ZNetException> : saying server will terminate at request]
                Or             <ZCHD_Exception><ZNetException> if errored

*/
    ErrorLog.setContext("Console client(server side)");
    wSt=ZS_SUCCESS;
    while (wSt==ZS_SUCCESS)
    {
    wSt=pSocket->zbaseread(wInput,&ErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    if (wInput.Size<(sizeof(ZCMDBase))) {
        ZExceptionBase wException;
        wException.create(_GET_FUNCTION_NAME_,
                              ZS_INVSIZE,
                              Severity_Error,
                              "bad content received from client console. Size is %ld while expected at least %ld \n",
                              wInput.Size,
                              sizeof(ZCMDBase));
        ErrorLog.logZException(wException);

        wSt=writeException<ZBaseSocket>(wException,pSocket);
    }
    if (wSt!=ZS_SUCCESS)
                    return wSt;

    uint8_t* wPtr = wInput.Data ;
    wZCMD = reverseByteOrder_Ptr<ZCMDBase>(wPtr);

    wPtr += sizeof(ZCMDBase);



    if (__ZNETVERBOSE__)
                fprintf(stdout,"%s>> received console command %X - <%s>\n",
                        _GET_FUNCTION_NAME_,
                         wZCMD,
                        decode_ZCMD(wZCMD));


    switch (wZCMD) {
        case ZCMD_listClients:
        {
            if (pConsole->ManagedServer->_ClientInfoArray.isEmpty()) {
                ZExceptionBase wE;
                wE.create(_GET_FUNCTION_NAME_,
                                      ZS_EMPTY,
                                      Severity_Warning,
                                      "Managed server appears to have no active client\n");
                ErrorLog.logZException(wE);
                wSt=writeException<ZBaseSocket>(wE,pSocket);
                break;
                }
            wSt=ZS_SUCCESS;
            ZDataBuffer wZDB;
            wZDB.setReversedAtomic<ZCMDBase>(ZCMD_listClients);
            for (long wi=0;(wi< pConsole->ManagedServer->_ClientInfoArray.size())&&(wSt==ZS_SUCCESS);wi++) {
                ZClientDescription wCD = pConsole->ManagedServer->_ClientInfoArray.Tab(wi)->getDescription();
                wCD.URFexport(wZDB);
            }
            wZDB.appendReversedAtomic<ZCMDBase>(ZCMD_EndOfData);

            wSt=pSocket->zbasewrite(wReturn);
            break;
        } // ZCMD_listClients

        case ZCMD_cancelClient:
        {
            if (pConsole->ManagedServer->_ClientInfoArray.size()) {
                ZExceptionBase wZE;

                 wZE.create(_GET_FUNCTION_NAME_,
                                       ZS_OUTBOUND,
                                       Severity_Error,
                                       "No client connected on server at this time.");
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
                break;
            }
            if (wInput.Size<(sizeof(ZCMDBase)+sizeof(long))) {
                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                                       ZS_INVSIZE,
                                       Severity_Error,
                                       "bad content received from client console. Size is %ld while expected %ld \n",
                                       wInput.Size,
                                       sizeof(ZThreadSignal_type)+sizeof(long)+sizeof(long));
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
                break;
            }
            wRankPtr =(long*) (wInput.Data+sizeof(ZCMDBase));
            wRank=(long)*wRankPtr;
            if ((wRank<0)||(wRank>pConsole->ManagedServer->_ClientInfoArray.size())) {
                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                           ZS_OUTBOUND,
                           Severity_Error,
                           "Client rank is out of boundaries- no client with rank %ld",
                           wRank);
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
                break;
            }

// here send signal to client to cancel

            pConsole->ManagedServer->_ClientInfoArray[wRank]->cancelRequest();

            ZExceptionBase wZE;
            wZE.create(_GET_FUNCTION_NAME_,
                       ZS_OUTBOUND,
                       Severity_Error,
                       "cancel request has been sent to client rank %ld",
                       wRank);
            ErrorLog.logZException(wZE);
            wSt=writeException<ZBaseSocket>(wZE,pSocket);

            break;
        }//ZCMD_cancelClient

        case ZCMD_setClientSleep:  // ZThreadSignal_type + long + long
            {
         if (pConsole->ManagedServer->_ClientInfoArray.size()) {

             ZExceptionBase wZE;
             wZE.create(_GET_FUNCTION_NAME_,
                        ZS_EMPTY,
                        Severity_Error,
                        "No client connected on server at this time.");
             ErrorLog.logZException(wZE);
             wSt=writeException<ZBaseSocket>(wZE,pSocket);
             break;
            }
         if (wInput.Size<(sizeof(ZCMDBase)+sizeof(long)+sizeof(long))) {
                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                            ZS_INVSIZE,
                            Severity_Error,
                            "bad content received from client console. Size is %ld while expected %ld \n",
                            wInput.Size,
                            sizeof(ZThreadSignal_type)+sizeof(long)+sizeof(long));
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
             }
            wRank=(long)*wRankPtr;
            if ((wRank<0)||(wRank>pConsole->ManagedServer->_ClientInfoArray.size())) {
                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                           ZS_OUTBOUND,
                           Severity_Error,
                           "cancel request has been sent to client rank %ld",
                           wRank);
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
                break;
            }
            wRankPtr += sizeof(long);
            long wMilliseconds= *wRankPtr;
            pConsole->ManagedServer->_ClientInfoArray.Tab(wRank)->sleepRequest(wMilliseconds);
            if (__ZNETVERBOSE__)
                    fprintf(stdout,"%s>> sent sleep request to client rank %ld for %ld milliseconds\n",
                            _GET_FUNCTION_NAME_,
                            wRank,
                            wMilliseconds);
            break;
        }//ZCMD_setClientSleep

    case ZCMD_setClientExecute:
        {
         if (pConsole->ManagedServer->_ClientInfoArray.size()) {
            ZExceptionBase wZE;
            wZE.create(_GET_FUNCTION_NAME_,
                       ZS_EMPTY,
                       Severity_Error,
                       "No client connected on server at this time.");
            ErrorLog.logZException(wZE);
            wSt=writeException<ZBaseSocket>(wZE,pSocket);
            break;
            }
            wRank=(long)*wRankPtr;
            if ((wRank<0)||(wRank>pConsole->ManagedServer->_ClientInfoArray.size())) {
                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                           ZS_OUTBOUND,
                           Severity_Error,
                           "Client rank is out of boundaries- no client with rank %ld",
                           wRank);
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);

                break;
                }

            ZExceptionBase wZE;
            wZE.create(_GET_FUNCTION_NAME_,
                       ZS_INVOP,
                       Severity_Error,
                       "Function not yet implemented at this time");
            ErrorLog.logZException(wZE);
            wSt=writeException<ZBaseSocket>(wZE,pSocket);
            break;
        }//ZCMD_setClientExecute

     case ZCMD_exitConsole:
         {
         /*  no return from server expected
          *
            ZExceptionBase wZE;
            wZE.create(_GET_FUNCTION_NAME_,
                               ZS_ENDCLIENT,
                               Severity_Information,
                               "Received command ZCMD_exitConsole : terminating normal console thread at remote request");
            ErrorLog.logZException(wZE);
            wSt=writeException<ZBaseSocket>(wZE,pSocket);

         ZException.setMessage(_GET_FUNCTION_NAME_,
                               ZS_ENDCLIENT,
                               Severity_Information,
                               "Received command ZCMD_exitConsole : terminating normal console thread at remote request");
         fprintf (stdout,"%s>> received ZCMD_exitConsole command from remote console. Terminating console thread.\n",
                  _GET_FUNCTION_NAME_);
         wSt=writeException<ZBaseSocket>(ZException,pSocket);
*/
            fprintf (stdout,"%s>> received ZCMD_exitConsole command from remote console. Terminating console thread.\n",_GET_FUNCTION_NAME_);
            return (ZS_ENDCLIENT);
         }//ZCMD_exitConsole

    case ZCMD_sendServerPMS:
        {
         ZServerPMS wPMS;
         memmove(&wPMS,&pConsole->ManagedServer->ServerPMS,sizeof(ZServerPMS));
         ZConsoleHeader_type wZCH=ZCHD_Data;
         wReturn.setData(&wZCH,sizeof(ZConsoleHeader_type));
         wReturn.appendData(&pConsole->ManagedServer->ServerPMS,sizeof(ZServerPMS));
         wSt=pSocket->zbasewrite(wReturn);
         break;
        }//ZCMD_sendServerPMS

     case ZCMD_sendConsoleServerPMS:
         {
         wReturn.setReversedAtomic<ZCMDBase>(ZCMD_sendConsoleServerPMS);
         pConsole->ServerPMS->_exportURF(wReturn);

          wSt=pSocket->zbasewrite(wReturn);
          break;
         }// ZCMD_sendConsoleServerPMS

    case ZCMD_sendClientPMS:
        {
         if (pConsole->ManagedServer->_ClientInfoArray.size()) {

             ZExceptionBase wZE;
             wZE.create(_GET_FUNCTION_NAME_,
                        ZS_OUTBOUND,
                        Severity_Error,
                        "No client connected on server at this time.");
             ErrorLog.logZException(wZE);
             wSt=writeException<ZBaseSocket>(wZE,pSocket);

             break;
            }
            wRank=(long)*wRankPtr;
            if ((wRank<0)||(wRank>pConsole->ManagedServer->_ClientInfoArray.size())) {

                ZExceptionBase wZE;
                wZE.create(_GET_FUNCTION_NAME_,
                            ZS_OUTBOUND,
                            Severity_Error,
                            "Client rank is out of boundaries- no client with rank %ld",
                            wRank);
                ErrorLog.logZException(wZE);
                wSt=writeException<ZBaseSocket>(wZE,pSocket);
                break;
                }
            ZConsoleHeader_type wZCH=ZCHD_Data;
            wReturn.setData(&wZCH,sizeof(ZConsoleHeader_type));
            wReturn.appendData(&pConsole->ManagedServer->_ClientInfoArray.Tab(wRank)->_Socket->SocketPMS,sizeof(ZSocketPMS));
            wSt=pSocket->zbasewrite(wReturn);
            break;
        }//ZCMD_sendClientPMS

     case ZCMD_sendAllPMS:
         {
         if (pConsole->ManagedServer->_ClientInfoArray.size()==0)  {
             ZExceptionBase wZE;
             wZE.create(_GET_FUNCTION_NAME_,
                        ZS_EMPTY,
                        Severity_Error,
                        "No client connected on server at this time.");
             ErrorLog.logZException(wZE);
             wSt=writeException<ZBaseSocket>(wZE,pSocket);
             break;
            }
          for (long wi=0;wi<pConsole->ManagedServer->_ClientInfoArray.size();wi++)
             {
              wSt=sendClientDesc(pConsole,pSocket,wi);
              ZConsoleHeader_type wZCH=ZCHD_Data;
              wReturn.setData(&wZCH,sizeof(ZConsoleHeader_type));
              wReturn.appendData(&pConsole->ManagedServer->_ClientInfoArray.Tab(wi)->_Socket->SocketPMS,sizeof(ZSocketPMS));
              wSt=pSocket->zbasewrite(wReturn);
             }
          ZConsoleHeader_type wZCH=ZCHD_EndofData;
          wReturn.setData(&wZCH,sizeof(ZConsoleHeader_type));
          wSt=pSocket->zbasewrite(wReturn);
          break;
         }//ZCMD_sendAllPMS

     case ZCMD_sendConsoleClientPMS:
         {
             /* return message :
     *              ZCHD_Data           (ZConsoleHeaderBase)
     *              Host address        (utf8VaryingString)
     *              Thread description  (utf8VaryingString)
     *              Thread id           (unsigned long int pthread_t ZThread_Native_Handle_type)
     *              Thread state        (ZThreadStateBase uint16_t)
     */


         ZConsoleHeader_type wZCHD=ZCHD_Data;

         utf8VaryingString wHostAddress;
         ZThread_Native_Handle_type wId;
         ZThreadState_type wState;
         ZBaseSocket* wClientSocket;
         utf8VaryingString wThreadDesc;

         wId=getThisThread()->get_Native_Handle();
         wState=getThisThread()->getState();
         wThreadDesc=getThisThread()->getIdentity();

         wClientSocket =pSocket;
         wHostAddress.clear();
         wHostAddress.allocateUnitsBZero(50);
         inet_ntop(wClientSocket->Family,&wClientSocket->AddressBulk,(char*)wHostAddress.toCChar(),49);

         wReturn.clear();
         wReturn.setData(&wZCHD,sizeof(ZConsoleHeader_type));
         wHostAddress._exportURF(wReturn);
         wThreadDesc._exportURF(wReturn);
         URFexportAtomic<ZThread_Native_Handle_type>(wId,wReturn,nullptr);
         URFexportAtomic<ZThreadStateBase>(wState,wReturn,nullptr);
         pSocket->SocketPMS->_exportURF(wReturn,&pConsole->_ErrorLog);
     /*


         wReturn.setData(&wZCHD,sizeof(ZConsoleHeader_type));
         wThreadDesc._exportURF(wReturn);
         wHostAddress._exportURF(wReturn);

         wReturn.appendData(wThreadDesc.content,cst_desclen);
         wReturn.appendData(wHostAddress.content,cst_desclen);
         wReturn.appendData(&wId,sizeof(ZThread_Native_Handle_type));
         wReturn.appendData(&wState,sizeof(ZThreadState_type));
*/
         wSt= pSocket->zbasewrite(wReturn);
         if (wSt!=ZS_SUCCESS)
            {
             ZException.printLastUserMessage();
             return wSt;
            }

//         wReturn.setData(&wZCHD,sizeof(ZConsoleHeader_type));
//         wReturn.appendData(&pSocket->SocketPMS,sizeof(ZSocketPMS));
//         wSt=pSocket->zbasewrite(wReturn);
         break;
         }//ZCMD_sendConsoleClientPMS

     case ZCMD_shutdown:
         {
         /*  Nothing is returned for server shutdown
          *
         ZException.setMessage(_GET_FUNCTION_NAME_,
                               ZS_SUCCESS,
                               Severity_Information,
                               "Cancelling all clients and shutting down server. %ld clients active",
                               pConsole->ManagedServer->_ClientInfoArray.size());
         wSt=writeException<ZBaseSocket>(ZException,pSocket);
        */
         fprintf (stdout,"%s>> received server shutdown message. Sending cancel request to Managed server and to Console server.\n",
                  _GET_FUNCTION_NAME_);
         pConsole->ManagedServer->cancelRequest();
         pConsole->cancelRequest();
         return ZS_ENDCLIENT;
         }//ZCMD_shutdown

        default:
            {
             ZExceptionBase wZE;
             wZE.create(_GET_FUNCTION_NAME_,
                        ZS_INVTYPE,
                        Severity_Error,
                        "Console command code <%d> is not recognized",
                        (int)wZCMD);
             ErrorLog.logZException(wZE);
             wSt=writeException<ZBaseSocket>(wZE,pSocket);
            break;
            }
    }// switch

    }//while (wSt==ZS_SUCCESS)
    return wSt;
}

ZStatus
ZConsoleEpoll::cancelConsole(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket)
{

    return ZS_SUCCESS;
}


namespace zbs {


ZStatus runConsoleClientThread(ZArgList *pArgList)
{
    ZStatus wSt;
    ZaiErrors ErrorLog;
    //utf8VaryingString wAuthObject;

    // Cast appropriately Argument data from ZArgList

    /*   fprintf(stdout,"%s>> Arguments:\n",_GET_FUNCTION_NAME_);
    for (long wi=0;wi<pArgList->size();wi++)
            fprintf (stdout,"%ld>> <%p>\n",wi,pArgList->Tab[wi]);
*/
    ZAuthMethod_type wAuthType = *static_cast<ZAuthMethod_type*>(pArgList->popR());
    ZAuthenticate_Functor wAuthenticate = reinterpret_cast<ZAuthenticate_Functor>(pArgList->popR());
    pArgList->popR(); /* user function is nullptr */
    ZConsoleEpoll* wConsole = static_cast<ZConsoleEpoll*>(pArgList->popR());
    ZBaseSocket* wSocket = static_cast<ZBaseSocket*> (pArgList->popR());

    wSt=Authenticate_main<ZBaseSocket>(wSocket,wAuthType,wAuthenticate,pArgList,&ErrorLog);  // check thru authentication process

    if (wSt!=ZS_SUCCESS)
    {
        if (__ZNETVERBOSE__) {
            ZException.printUserMessage(stderr);
            fprintf (stderr,"%s>> Wrong authentication return status : Terminating client console thread - thread id <%ld>\n",
                    _GET_FUNCTION_NAME_,
                    (long)getThisThread()->get_Native_Handle());
        }

    } // wSt!= ZS_SUCCESS

    getThisThread()->addIdentity("$Console");
    //    getThisThread()->addIdentity(wAuthObject.toString());

    while (wSt==ZS_SUCCESS) {

        wSt=getThisThread()->processEventQueue();
        if (wSt!=ZS_SUCCESS) {
            break;
        }
        //------Entering in condition wait mode: waiting for socket available for reading----------------------

        /*  Waiting for available read is made in ZSocketSelect::zread and it processes Thread Event Queue */

        //------Now calling user's function--------------------------

        wSt=ZConsoleEpoll::doConsole(wConsole,wSocket,pArgList);

        if (wSt!=ZS_SUCCESS) {
            break;
        }
        //-------Here process event queue ----------------

        wSt=getThisThread()->processEventQueue();

        //------ then wait until next wakeup

        if (wSt==ZS_SUCCESS)
            getThisThread()->setDormant();

    }// while true

    if (__ZNETVERBOSE__)
    {

        fprintf(stdout,"%s>> Console thread <%ld> terminates with status <%s>\n",
                _GET_FUNCTION_NAME_,
                (long)getThisThread()->get_Native_Handle(),
                decode_ZStatus(wSt));
    }
    //runClientThread_end :
    // ---------here signal to server core to remove all client data --------------------
    wConsole->EndedThreads.push(getThisThread());        // push thread ptr on ended threads queue

    //    if (wSocket->isActive())
    //                wSocket->zclose();   //--> will result select error invalid descriptor because zclose set fd to -1 : FD_CLEAR will not clear this fd
    return wSt;
}// runConsoleThread

} // namespace zbs


#endif // ZCONSOLEEPOLL_CPP
