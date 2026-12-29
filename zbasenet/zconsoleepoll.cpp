#ifndef ZCONSOLEEPOLL_CPP
#define ZCONSOLEEPOLL_CPP

#include "ztoolset/zerror.h"

#include "znetcommon.h"

#include "zbasenet/zconsoleepoll.h"
#include "zbasenet/znetpms.h"

#include "zserverepoll.h"
#include "zcmdapplication.h"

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


        if (NetServerStats()) {
            if (wConsole->ServerPMS==nullptr)
                wConsole->ServerPMS  = new ZServerPMS;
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
#ifdef __COMMENT__
ZStatus
ZConsoleEpoll::sendClientDesc(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket,const long pClientRank)
{
ZDataBuffer wReturn;
//ZConsoleHeader_type wZCHD=ZCHD_Data;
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
#endif // __COMMENT__
/** For detailed instruction list / syntax, file see zconsolecommand.h
 *
 * @brief ZConsoleEpoll::doConsole
 * @param pConsole
 * @param pSocket
 * @param pArgList
 * @return
 */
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

    ErrorLog.setContext("Console client(server side)");
    wSt=ZS_SUCCESS;
    while (wSt==ZS_SUCCESS)
    {
    wSt=pSocket->zbaseread(wInput,&ErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    if (wInput.Size<(sizeof(ZCMDBase))) {

        wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                          ZS_INVSIZE,
                                          Severity_Error,
                                          "Bad content received from client console. Size is %ld while expected at least %ld \n",
                                          wInput.Size,
                                          sizeof(ZCMDBase));
        if (wSt==ZS_SUCCESS)
            wSt=ZS_INVSIZE;
    }
    if (wSt!=ZS_SUCCESS)
                    return wSt;

    const uint8_t* wURFPtr = wInput.Data ;
    const uint8_t* wURFPtrEnd = wInput.Data+wInput.Size ;

    wZCMD = reverseByteOrder_Ptr<ZCMDBase>(wURFPtr);

    wURFPtr += sizeof(ZCMDBase);

    ZServerEpoll* wSrv = static_cast<ZServerEpoll*> (pConsole->ManagedServer);


    if (__ZNETVERBOSE__)
                fprintf(stdout,"%s>> received console command %X - <%s>\n",
                        _GET_FUNCTION_NAME_,
                         wZCMD,
                        decode_ZCMD(wZCMD));

    /*------------------------------*/

    if (wZCMD > ZCMD_ApplicationBase)
        return processZCMDApplication(wZCMD,pConsole, pSocket, pArgList);

    /*------------------------------*/


    switch (wZCMD) {
/*      ---------------------*/
        case ZCMD_listClients:
/*      ---------------------*/
        {
            if (pConsole->ManagedServer->_ClientInfoArray.isEmpty()) {
                wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                  ZS_EMPTY,
                                                  Severity_Warning,
                                                  "Managed server appears to have no active client.");
//                if (wSt==ZS_SUCCESS)
//                    wSt=ZS_EMPTY;
                return wSt;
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
            return wSt;
            break;
        } // ZCMD_listClients

/*      -----------------------*/
        case ZCMD_cancelClient:
/*      -----------------------*/
        {
            if (pConsole->ManagedServer->_ClientInfoArray.size()==0) {
                wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                  ZS_EMPTY,
                                                  Severity_Warning,
                                                  "No client connected on server at this time.");
                 return wSt;
            }
            ZThread_Id wClientId;
            wSt=extractClientId<ZBaseSocket>(wClientId,pSocket,wURFPtr,wURFPtrEnd,&ErrorLog);
            if (wSt!=ZS_SUCCESS) {
                return ZS_SUCCESS;   /* go to thread main loop */
            }
            ZClientInfo<ZBaseSocket>* wCI = pConsole->ManagedServer->_ClientInfoArray.getByThread(wClientId);

            if (wCI == nullptr) {
                wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                  ZS_NOTFOUND,
                                                  Severity_Error,
                                                  "Cannot find client with thread id %ld. May be it has been already cancelled.",
                                                  wClientId.get_Native_Handle());
                return wSt;
            }
            wCI->cancelRequest();

            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_SUCCESS,
                                              Severity_Information,
                                              "Cancel request has been sent to client with thread id %ld.",
                                              wClientId.get_Native_Handle());
            return wSt;
//            break;
        }//ZCMD_cancelClient

/*      ------------------------*/
        case ZCMD_setClientSleep:  // ZThreadSignal_type + long + long
/*      ------------------------*/
        {
         if (pConsole->ManagedServer->_ClientInfoArray.size()) {
                wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                  ZS_EMPTY,
                                                  Severity_Warning,
                                                  "No client connected on server at this time.");
                return wSt;
            }
         if (wInput.Size<(sizeof(ZCMDBase)+sizeof(long)+sizeof(long))) {
                wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                  ZS_EMPTY,
                                                  Severity_Warning,
                                               "bad content received from client console. Size is %ld while expected %ld \n",
                                               wInput.Size,
                                               sizeof(ZThreadSignal_type)+sizeof(long)+sizeof(long));
                return wSt;
         }

        /* get ZThread_Id */
         ZThread_Native_Handle_type wId ;
         if(_importAtomic<ZThread_Native_Handle_type>(wId,wURFPtr,wURFPtrEnd) < 0 ) {
            return ZS_OUTBOUND;
         }
         ZThread_Id wTId;
         wTId.setNativeHandle(wId);

         /* get milliseconds */

         long wMilliseconds ;

         if( _importAtomic<long>(wMilliseconds,wURFPtr,wURFPtrEnd) < 0) {
            return ZS_OUTBOUND;
         }

         /* search by thread */

         ZClientInfo<ZBaseSocket>* wCI = pConsole->ManagedServer->_ClientInfoArray.getByThread(wTId);

         if (wCI == nullptr) {
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_NOTFOUND,
                                               Severity_Error,
                                               "Cannot find client with thread id %ld. May be it has been already cancelled.",
                                               wTId.get_Native_Handle());
             return wSt;
         }
         wCI->sleepRequest(wMilliseconds);

         wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                           ZS_NOTFOUND,
                                           Severity_Error,
                                           "Sleep request has been sent to client with thread id %ld.",
                                           wTId.get_Native_Handle());
         return wSt;
    }//ZCMD_setClientSleep

/*    ------------------------*/
    case ZCMD_setClientExecute:
/*    ------------------------*/
        {
        wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_INVOP,
                                              Severity_Error,
                                              "Function not yet implemented at this time");

        return wSt;
        }//ZCMD_setClientExecute

/*    -----------------*/
    case ZCMD_EnablePMS:
/*    -----------------*/
        {
        pConsole->ManagedServer->setPMS(true);
        wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                          ZS_SUCCESS,
                                          Severity_Error,
                                          "Network performance has been enabled.");
        return wSt;
        }//ZCMD_sendServerPMS


/*  ---------------------*/
    case ZCMD_DisablePMS:
/*  ---------------------*/
        {

             /* see when PMS is not enabled */

        if (pConsole->ManagedServer->ServerPMS == nullptr) {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_NOTFOUND,
                                              Severity_Error,
                                              "Server has no available performance information.");
            return wSt;
        }

        wSt=ZS_SUCCESS;
        ZDataBuffer wZDB;
        wZDB.setReversedAtomic<ZCMDBase>(ZCMD_sendServerPMS);
        pConsole->ManagedServer->ServerPMS->_exportURF(wZDB,&ErrorLog);

        wSt=pSocket->zbasewrite(wReturn,&ErrorLog);
        return wSt;
//        break;
        }//ZCMD_sendServerPMS

#ifdef __DEPRECATED__
     case ZCMD_sendConsoleServerPMS:
         {
         wReturn.setReversedAtomic<ZCMDBase>(ZCMD_sendConsoleServerPMS);
         pConsole->ServerPMS->_exportURF(wReturn);

          wSt=pSocket->zbasewrite(wReturn);
          break;
         }// ZCMD_sendConsoleServerPMS
#endif // __DEPRECATED__

/*    ----------------------*/
     case ZCMD_sendServerPMS:
/*    ----------------------*/
         {
         if(pConsole->ManagedServer->ServerPMS==nullptr) {
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_EMPTY,
                                               Severity_Error,
                                               "No Performance data available for managed server.");
             return wSt;
         }


         /* see when PMS is not enabled */
         ZDataBuffer wReturn;
         wReturn.setReversedAtomic<ZCMDBase>(ZCMD_sendServerPMS);

         pConsole->ManagedServer->ServerPMS->_exportURF(wReturn,&ErrorLog);

         wSt=pSocket->zbasewrite(wReturn,&ErrorLog);

         return wSt;
         //            break;
         }// ZCMD_sendServerPMS


             /*    ---------------------*/
         case ZCMD_sendClientPMS:
             /*    ---------------------*/
             {
                 /* see when PMS is not enabled */


                 if (pConsole->ManagedServer->_ClientInfoArray.size()) {
                     wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                       ZS_EMPTY,
                                                       Severity_Warning,
                                                       "No client connected on server at this time.");
                     return wSt;
                 }

                 ZThread_Id wClientId;
                 wSt=extractClientId(wClientId,pSocket,wURFPtr,wURFPtrEnd,&ErrorLog);
                 if (wSt!=ZS_SUCCESS)
                     return ZS_SUCCESS; /* go to Thread main Loop */

                 /* search by thread */

                 ZClientInfo<ZBaseSocket>* wCI = pConsole->ManagedServer->_ClientInfoArray.getByThread(wClientId);

                 if (wCI == nullptr) {
                     wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                       ZS_NOTFOUND,
                                                       Severity_Error,
                                                       "Cannot find client with id %ld. May be it has been cancelled.",
                                                       wClientId.get_Native_Handle());
                     return wSt;
                 }
                 if (wCI->_Socket->SocketPMS == nullptr) {
                     wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                       ZS_NOTFOUND,
                                                       Severity_Error,
                                                       "Client with id %ld has no available performance info.",
                                                       wClientId.get_Native_Handle());
                     return wSt;
                 }

                 wSt=ZS_SUCCESS;
                 ZDataBuffer wZDB;
                 wZDB.setReversedAtomic<ZCMDBase>(ZCMD_sendClientPMS);

                 wCI->_Socket->SocketPMS->_exportURF(wZDB,&ErrorLog);

                 wSt=pSocket->zbasewrite(wReturn,&ErrorLog);

                 return wSt;
                 //            break;
             }//ZCMD_sendClientPMS

/*    -------------------*/
     case ZCMD_sendAllPMS:
/*    -------------------*/
    {
        if (pConsole->ManagedServer->_ClientInfoArray.size()) {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_EMPTY,
                                              Severity_Warning,
                                              "No client connected on server at this time.");
            return wSt;
        }

        wSt=ZS_SUCCESS;
        ZDataBuffer wZDB;
        wZDB.setReversedAtomic<ZCMDBase>(ZCMD_sendAllPMS);

        for (long wi=0;(wi<pConsole->ManagedServer->_ClientInfoArray.size()) && (wSt==ZS_SUCCESS);wi++) {

            ZThread_Native_Handle_type wId=pConsole->ManagedServer->_ClientInfoArray.Tab(wi)->_Thread->get_Native_Handle();
            wZDB.appendReversedAtomic<ZThread_Native_Handle_type>(wId);

            pConsole->ManagedServer->_ClientInfoArray.Tab(wi)->_Socket->SocketPMS->_exportURF(wZDB, &ErrorLog);
        }
        wZDB.setReversedAtomic<ZCMDBase>(ZCMD_EndOfData);

        wSt=pSocket->zbasewrite(wReturn,&ErrorLog);

        return wSt;

         }//ZCMD_sendAllPMS

#ifdef __DEPRECATED__
     case ZCMD_sendConsoleClientPMS:
         {
         break;
         }//ZCMD_sendConsoleClientPMS
#endif // __DEPRECATED__

/*    -----------------*/
     case ZCMD_shutdown:
/*    -----------------*/
         {
             pConsole->ManagedServer->cancelRequest();
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_SUCCESS,
                                               Severity_Information,
                                               "Cancelling all clients and shutting down server(%ld clients active) followed by console shutdown.",
                                               pConsole->ManagedServer->_ClientInfoArray.size());
             pConsole->shutdownConsole();
             return ZS_ENDCLIENT;

         }//ZCMD_shutdown

/*  -------------------------*/
     case ZCMD_ConsoleShutdown:
/*  -------------------------*/
         {
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_ENDCLIENT,
                                               Severity_Error,
                                               " Terminating console client and console server thread.");
             fprintf (stdout,"%s>> received ZCMD_ConsoleShutdown command from remote console. Terminating console server and console client thread.\n",_GET_FUNCTION_NAME_);
             pConsole->shutdownConsole();

             return (ZS_ENDCLIENT);
         }//ZCMD_ConsoleShutdown

/*  ----------------------*/
     case ZCMD_ConsoleExit:
/*  ----------------------*/
         {
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_ENDCLIENT,
                                               Severity_Error,
                                               " Terminating console client only.");
             fprintf (stdout,"%s>> received ZCMD_ConsoleExit command from remote console. Terminating console thread.\n",_GET_FUNCTION_NAME_);

             return (ZS_ENDCLIENT);
         }//ZCMD_ConsoleExit



         /*---------------------------------------------*/
         //     Parameters and definitions
         /*---------------------------------------------*/



/*   ------------------------*/
     case ZCMD_LoadParameters:
/*   ------------------------*/
         {
             if (wURFPtr + sizeof(ZTypeBase) > wURFPtrEnd) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_TRUNCATED,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: Message is truncated : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             const ZCMDBase* wZCMDPtr = (const ZCMDBase*)wURFPtr;
             const ZTypeBase* wZTypePtr = (const ZTypeBase*)wURFPtr;
             if ((ZCMD_EndOfData != *wZCMDPtr) && (ZType_Utf8VaryingString!=*wZTypePtr)) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_CORRUPTED,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: Message is corrupted : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             utf8VaryingString wFilePath;
             wSt=wFilePath._importURF(wURFPtr,wURFPtrEnd);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: URF error while parsing parameters file path.");
                 return ZS_SUCCESS;
             }

             wSt=pConsole->ManagedServer->loadParameters(wFilePath);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: Error while loading parameters file.");
                 return ZS_SUCCESS;
             }
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               wSt,
                                               Severity_Error,
                                               "ZCMD_LoadParameters: Parameter file <%s> loaded successfully.",wFilePath.toCChar());
             return ZS_SUCCESS;
         }//ZCMD_LoadParameters


/*   ------------------------*/
     case ZCMD_SaveParameters:
/*   ------------------------*/
         {
             if (wURFPtr + sizeof(ZTypeBase) > wURFPtrEnd) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_TRUNCATED,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: Message is truncated : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             const ZCMDBase* wZCMDPtr = (const ZCMDBase*)wURFPtr;
             const ZTypeBase* wZTypePtr = (const ZTypeBase*)wURFPtr;
             if ((ZCMD_EndOfData != *wZCMDPtr) && (ZType_Utf8VaryingString!=*wZTypePtr)) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_CORRUPTED,
                                                   Severity_Error,
                                                   "ZCMD_LoadParameters: Message is corrupted : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             utf8VaryingString wFilePath;
             wSt=wFilePath._importURF(wURFPtr,wURFPtrEnd);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_SaveParameters: URF error while parsing parameters file path.");
                 return ZS_SUCCESS;
             }

             wSt=pConsole->ManagedServer->saveParameters(wFilePath);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_SaveParameters: Error while saving parameters file.");
                 return ZS_SUCCESS;
             }
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               wSt,
                                               Severity_Error,
                                               "ZCMD_SaveParameters: Parameter file <%s> saved successfully.",wFilePath.toCChar());
             return ZS_SUCCESS;
         }//  ZCMD_SaveParameters


/*   ----------------------------*/
     case ZCMD_LoadAuthorizations:
/*   ----------------------------*/
         {
             if (wURFPtr + sizeof(ZTypeBase) > wURFPtrEnd) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_TRUNCATED,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: Message is truncated : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             const ZCMDBase* wZCMDPtr = (const ZCMDBase*)wURFPtr;
             const ZTypeBase* wZTypePtr = (const ZTypeBase*)wURFPtr;
             if ((ZCMD_EndOfData != *wZCMDPtr) && (ZType_Utf8VaryingString!=*wZTypePtr)) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_CORRUPTED,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: Message is corrupted : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             utf8VaryingString wFilePath;
             wSt=wFilePath._importURF(wURFPtr,wURFPtrEnd);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: URF error while parsing authorizations file path.");
                 return ZS_SUCCESS;
             }

             wSt=pConsole->ManagedServer->loadAuthorizations(wFilePath);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: Error while loading authorizations file.");
                 return ZS_SUCCESS;
             }
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               wSt,
                                               Severity_Error,
                                               "ZCMD_LoadAuthorizations: Authorizations file <%s> loaded successfully.",wFilePath.toCChar());
             return ZS_SUCCESS;
         }//  ZCMD_LoadAuthorizations

/*   ----------------------------*/
     case ZCMD_SaveAuthorizations:
/*   ----------------------------*/
         {
             if (wURFPtr + sizeof(ZTypeBase) > wURFPtrEnd) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_TRUNCATED,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: Message is truncated : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             const ZCMDBase* wZCMDPtr = (const ZCMDBase*)wURFPtr;
             const ZTypeBase* wZTypePtr = (const ZTypeBase*)wURFPtr;
             if ((ZCMD_EndOfData != *wZCMDPtr) && (ZType_Utf8VaryingString!=*wZTypePtr)) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_CORRUPTED,
                                                   Severity_Error,
                                                   "ZCMD_LoadAuthorizations: Message is corrupted : expecting either ZCMD_EndOfData or utf8VaryingString.");
                 return ZS_SUCCESS; /* go to main thread loop */
             }
             utf8VaryingString wFilePath;
             wSt=wFilePath._importURF(wURFPtr,wURFPtrEnd);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_SaveAuthorizations: URF error while parsing authorizations file path.");
                 return ZS_SUCCESS;
             }

             wSt=pConsole->ManagedServer->loadAuthorizations(wFilePath);
             if (wSt!=ZS_SUCCESS) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   wSt,
                                                   Severity_Error,
                                                   "ZCMD_SaveAuthorizations: Error while loading authorizations file.");
                 return ZS_SUCCESS;
             }
             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               wSt,
                                               Severity_Error,
                                               "ZCMD_SaveAuthorizations: Authorizations file <%s> loaded successfully.",wFilePath.toCChar());
             return ZS_SUCCESS;
         }//  ZCMD_SaveAuthorizations




         /*----------------------------------------------*/
         //       User definitions
         /*----------------------------------------------*/

/*   ------------------*/
     case ZCMD_AddUser:
/*   ------------------*/
     {

     } // ZCMD_AddUser

/*      -----------------*/
    case ZCMD_RemoveUser:
/*      -----------------*/
    {
    checkSum wUserHash;

    wUserHash._importURF(wURFPtr);

    wSt = wSrv->_UserArray.removeByUser(wUserHash);
    if (wSt!=ZS_SUCCESS) {
        wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                          ZS_NOTFOUND,
                                          Severity_Error,
                                          "User id <0x%s> is unknown. Cannot remove it.",wUserHash.toHexa().toCChar());
        return wSt;
    }

    wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                      ZS_SUCCESS,
                                      Severity_Information,
                                      "User id <0x%s> has been removed.",wUserHash.toHexa().toCChar());
    return wSt;

    } // ZCMD_RemoveUser


/*      -----------------*/
     case ZCMD_ChangeUserPassword:
/*      -----------------*/
         {
        checkSum wUserHash;
        utf8VaryingString wOldPassB64,wOldPass,wNewPassB64,wNewPass;

        wUserHash._importURF(wURFPtr);

        wOldPassB64._importURF(wURFPtr);
        wNewPassB64._importURF(wURFPtr);


        ZUser* wUser=wSrv->_UserArray.getUser(wUserHash);
        if (wUser==nullptr) {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_USERERROR,
                                              Severity_Error,
                                              "User id <0x%s> is unknown.",wUserHash.toHexa().toCChar());
            return wSt;
        }
        wOldPass = wOldPass.decodeB64();
        wNewPass = wNewPass.decodeB64();
        if (wOldPass != wUser->_Password) {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                              ZS_BADPASSWORD,
                                              Severity_Error,
                                              "For user id <0x%s> : old password does not match.",wUserHash.toHexa().toCChar());
            return wSt;
        }
        wSrv->_UserArray.lock();
        wUser->_Password = wNewPass;
        wSrv->_UserArray.unlock();
        wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                          ZS_SUCCESS,
                                          Severity_Information,
                                          "For user id <0x%s> : password has been changed successfully.",wUserHash.toHexa().toCChar());
        return wSt;
         } // ZCMD_ChangeUserPassword

/*       ------------------------*/
    case ZCMD_ChangeUserPrivilege:
/*       ------------------------*/
         {
             checkSum wUserHash;
             UserPrivilegeBase wUPriv, wOldPriv;

             wUserHash._importURF(wURFPtr);

             ZUser* wUser=wSrv->_UserArray.getUser(wUserHash);
             if (wUser==nullptr) {
                 wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                                   ZS_USERERROR,
                                                   Severity_Error,
                                                   "User id <0x%s> is unknown.",wUserHash.toHexa().toCChar());
                 return wSt;
             }

             _importAtomic<UserPrivilegeBase>(wUPriv,wURFPtr);


             wSrv->_UserArray.lock();
             wOldPriv = wUser->_UserPrivileges;
             wUser->_UserPrivileges = wUPriv;
             wSrv->_UserArray.unlock();

             wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                               ZS_SUCCESS,
                                               Severity_Information,
                                               "Privileges for user id <0x%s> has been changed from <%X-%s> to <%X-%s> .",
                                               wUserHash.toHexa().toCChar(), wOldPriv,decode_UserPrivilege(wOldPriv),
                                               wUPriv, decode_UserPrivilege(wUPriv));
             return wSt;
         } // ZCMD_ChangeUserPrivilege


/**
 * message sent
 *  <ZCMD_ListUser><user hash (checkSum)>
 * server return
 *  <ZCMD_ListUser><user hash (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><UATTR 1><utf8VaryingString content> ...<ZCMD_EndOfData>
 *  or <ZNetException> in case of error
 */

/*     -----------------*/
     case ZCMD_ListUser:
/*     -----------------*/
        {
        checkSum wUserHash;
        wUserHash._importURF(wURFPtr);

        ZUser* wUser=wSrv->_UserArray.getUser(wUserHash);
        if (wUser==nullptr) {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,"List Users(server)",
                                              ZS_USERERROR,
                                              Severity_Error,
                                              "User id <0x%s> is unknown.",wUserHash.toHexa().toCChar());
            return wSt;
        }
        ZDataBuffer wReturn;

        wReturn.setReversedAtomic<ZCMDBase>(ZCMD_ListUser);
        wUserHash._exportURF(wReturn);

    /* Name is sent B64 encoded */
        utf8VaryingString wName;
        wName = wUser->_UserName.encodeB64();
        wName._exportURF(wReturn);

        wReturn.appendReversedAtomic<UserPrivilegeBase>(wUser->_UserPrivileges);

        wUser->_creationDate._exportURF(wReturn);
        wUser->_modificationDate._exportURF(wReturn);


        for (size_t wi=0; wi <  wUser->_Attributes.size() ; wi++) {
            wReturn.appendReversedAtomic<UserAttributeBase>(wUser->_Attributes.Tab(wi)._UATTR);
            wUser->_Attributes.Tab(wi)._Content._exportURF(wReturn);
        }
        wReturn.appendReversedAtomic<ZCMDBase>(ZCMD_EndOfData);
        wSt=pSocket->zbasewrite(wReturn,&ErrorLog);

        return wSt;
        } // ZCMD_ListUser

         /*      -----------------*/
     case ZCMD_ListAllUsers:
         /*      -----------------*/
         {

         } // ZCMD_ListAllUsers



/*      -------------------------*/
     case ZCMD_AddOrChangeUATTR:
/*      -------------------------*/
         {

         } // ZCMD_AddOrChangeUATTR

/*      -------------------------*/
     case ZCMD_RemoveUATTR:
/*      -------------------------*/
         {

         } // ZCMD_RemoveUATTR



/*      -------*/
        default:
/*      -------*/
            {
            wSt=writeException<ZBaseSocket>(pSocket,&ErrorLog,_GET_FUNCTION_NAME_,
                                      ZS_ENDCLIENT,
                                      Severity_Error,
                                                  "Console command code <%X> - <%s> is not recognized/managed",
                                                  (int)wZCMD,decode_ZCMD(wZCMD));
            return ZS_SUCCESS; // go to thread main loop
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
