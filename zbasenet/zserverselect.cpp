#ifndef ZSERVERSELECT_CPP
#define ZSERVERSELECT_CPP

#include <zbasenet/zserverselect.h>
//#include <zbasenet/zclientsocket.h>
#include <ztoolset/ztime.h>


#ifdef __COMMENT__
/**
 * @brief ZServerSelect::handleNewConnection Manages to create a new client thread, its socket and its data
 * @return
 */
ZStatus
ZServerSelect::handleNewConnection(void)
{
    if (PerfFlag)
            {
            ServerPMS->AcceptClients++;
            }

    ZSocketSelect * wClientSocket = zaccept();
    if (wClientSocket==nullptr)
                    return ZException.getLastStatus();


    addFDSet(wClientSocket->Fd);

    ClientSockets.push(wClientSocket);
//    SocketFds.push(wClientSocket->Fd);

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>Creating new client thread\n", _GET_FUNCTION_NAME_);
        }

    ZThread* wThread = new ZThread;
    wThread->setType(ZTH_Inherit|ZTH_Joinable);  // this is default

    wThread->setIdentity("Client");

    wClientSocket->Thread = wThread;    // cross reference to ZThread object must be indicated on ZSocketSelect
    wClientSocket->Server = this;       // cross reference to Server instance
    wThread->registerExitFunction(ClientCancelRoutine,wClientSocket,nullptr);

    wThread->_startNoLoop(&ZServerSelect::runClientThread,
                          wClientSocket,
                          UserFunction,
                          Authenticate,
                          &AuthType,
                          nullptr);


    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>>New client thread has been created. Client thread rank is <%ld>\n",
                 _GET_FUNCTION_NAME_,
                 ClientThreads.lastIdx());
        }

    return ZS_SUCCESS;
}// handleNewConnection
#endif // __COMMENT__

#ifdef __COMMENT__
/**
 * @brief ZServerSelect Functionalities
 *
 * ZServer could be ran either directly from main process or as a thread
 *
 *
 *
 *
 *                          Method          ZThreadSignal_type (server extension)
 *                                          in the case the server is launched within a thread
 *                          use method from the main process
 *
 *  server initialization
 *  start server            zstart                 n/a                          starts server in a thread
 *                          run_MainProcess        n/a                          starts server in the current process
 *
 *  send a signal           sendSignal          argument is a signal            server must have been started in a thread
 *  to server thread                            (see following)
 *
 *  stop server             zstop               ZTHSGN_SRV_Stop                   send cancel signal to all clients and stop server
 *  cancel client           zclientCancel       ZTHSGN_SRV_CancelClient           send cancel signal to one client
 *  show   client stats     zclientStats        ZTHSGN_SRV_ClientStats            give stats on a client activity
 *  show server params      zparams             ZTHSGN_SRV_Params                 give parameters for server
 *  show server stats       zserverStats        ZTHSGN_SRV_ServerStats            give statistics for the whole server
 *
 * @return
 */



ZStatus
ZServerSelect::zstartServer(void)
{

    fprintf (stdout,"%s>> Creating server thread\n",_GET_FUNCTION_NAME_);
    ServerThread= new ZThread;
    ServerThread->setIdentity("Server$root");
    ServerThread->_startNoLoop(&runServerThread,this,nullptr);
    fprintf (stdout,"%s>> server thread created\n",_GET_FUNCTION_NAME_);
    return ZS_SUCCESS;
}

/**
 * @brief ZServerSelect::runServerThread invokes the main server thread (unique) that will listen and manage connections
 * It creates clients threads
 * @param pArglist a ZArglist containing a unique row pointing to ZServerSelect current object
 * @return
 */
ZStatus
ZServerSelect::runServerThread(ZArgList*pArglist)
{


ZServerSelect* wServer = static_cast<ZServerSelect*>(pArglist->Tab[0]);
ZStatus wSt=runCore (wServer);
    return wSt;
}// runServerThread

/**
 * @brief ZServerSelect::runCore runs the code for either being in main process thread or within a dedicated server thread
 * @param wServer
 * @return
 */
ZStatus
ZServerSelect::runCore(ZServerSelect* wServer)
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
                 " Port number is %s\n"
                 "Max connections number is set to <%ld>\n"
                 "Select timeout is set to <%ld> seconds <%ld> microseconds\n"
                 "Client socket set-up:\n"
                 "      NonBlocking     <%s>\n"
                 "      read timeout is <%ld> \n"
                 "      write timeout is <%ld> \n"
                 "-----------------------------------------------------------\n",
                 _GET_FUNCTION_NAME_,
                 wServer->Port.toString(),
                 wServer->MaxConnections,
                 wServer->SelectTimeout.tv_sec,
                 wServer->SelectTimeout.tv_usec,
                 "Blocking",
                 wServer->ReadTimeout,
                 wServer->WriteTimeout);
        }


    if (PerfFlag)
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


    if (PerfFlag)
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

    if (PerfFlag)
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

ZStatus
ZServerSelect::run_mainProcess(void)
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
 *              -3          pointer to Client Socket (SocketServer*)
 *              -2          pointer to User defined function
 *              -1         pointer to Authenticate function
 *              lastIdx()          pointer to Authenticate type
 *
 * @return
 */

ZStatus
ZServerSelect::runClientThread(ZArgList *pArgList)
{
ZStatus wSt;
utf8VaryingString wAuthObject;
// Cast appropriately Argument data from ZArgList

/*    fprintf(stdout,"%s>> Arguments:\n",_GET_FUNCTION_NAME_);
    for (long wi=0;wi<pArgList->size();wi++)
            fprintf (stdout,"%ld>> <%p>\n",wi,pArgList->Tab[wi]);*/

    ZAuthMethod_type wAuthType = *static_cast<ZAuthMethod_type*>(pArgList->popR());
    ZAuth_Functor wAuthenticate = reinterpret_cast<ZAuth_Functor>(pArgList->popR());
    ZClient_Functor wClientFunction = reinterpret_cast<ZClient_Functor>(pArgList->popR());
    ZSocketSelect* wSocket = static_cast<ZSocketSelect*> (pArgList->popR());


// setup cancel routine locally to the executing thread context

 //   atThreadExit.setLocalExitFunctionsQueue(&ThisThread->ExitRoutinesQueue);


    switch (wAuthType)
        {
        case ZAUT_Base:
            {
            wSt= ZAuthenticate_baseS<ZSocketSelect>(wSocket,&wAuthObject);
            break;
            }
        case ZAUT_LDAP:
                {
#ifdef __USE_LDAP__
                wSt= ZAuthenticate_LDAPS<ZSocketSelect>(wSocket,&wAuthObject);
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
                       (long)getThisThread()->get_Native_Handle());
                    }
                wAuthObject="Unauthorized";
        } // wSt!= ZS_SUCCESS

    getThisThread()->addIdentity("$");
    getThisThread()->addIdentity(wAuthObject.toString());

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
                        (long)ThisThread->get_Native_Handle(),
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


void
ZServerSelect::manageEndedClients ()
{
// ----------here process ended threads : remove data-----------------------
ZThread* wThread;

    EndedThreads.lock();

    while (EndedThreads.size()>0)
        {
        wThread = EndedThreads.popRP_NL(&wThread);
        for (long wi=0;wi<ClientThreads.size();wi++)
            {
            if (ClientThreads[wi]->getId()==wThread->getId())
                {
//                   int wFd = SocketFds[wi];
//                   FD_CLR(wFd,&FDset);                 // remove FD from select FD set:done in zclose()
                   if (ClientSockets[wi]->isActive())
                                   ClientSockets[wi]->zclose(); // will also remove file descriptor from FD set
                   ClientSockets.erase(wi);
                   ClientThreads.erase(wi);
//                   SocketFds.erase(wi);
                   break;
                }
            }// for
        } // while

    EndedThreads.unlock();
//---------recompute Highest FD--------------------
    HighestFD = Fd;             // initialize with server main socket fd

    for (long wi=0;wi<ClientSockets.size();wi++)
        {
        int wFd = ClientSockets[wi]->Fd;
        if (wFd > HighestFD)
                        HighestFD = wFd;
        }
    return;
} // manageEndedClients


ZStatus
ZServerSelect::zserverClose(void)
{
    stopAllClients();
    return zclose();
}//zclose
#endif // __COMMENT__
void
ZServerSelect::zserverShutdown(void)
{
/*    stopAllClients();
    return zshutdown();
*/
    ServerThread->cancelRequest();

}//zshutdown

#ifdef __COMMENT__

char *ZServerSelect::getPMSreportAll(ZDataBuffer& pOutput)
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
char*
ZServerSelect::getPMSreportClient(long pRank,ZDataBuffer& pOutput)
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

#endif // __COMMENT__

#ifdef __DEPRECATED__

/**
 * @brief serverCancellationHandler this routine is invoked when the registered signal ServerCancellationSignal has been sent to active server process.
 * It will launch ZServerSocket::cancelServer() that will process the cancellation.
 * @param[in] pSignal signal received : transmitted as is to cancelServer routine.
 */
void
serverCancellationHandler(int pSignal)
{
// server object data has been registrated to ActiveServer
    ActiveServer->cancelServer(pSignal);
    return;
}//serverCancellationHandler

/**
 * @brief clientCancellationHandler this routine is invoked when the registrered signal ClientCancelSignal has been sent to the client thread.
 * It will launch ZServerSocket::cancelClient() that will process the cancellation.
 * During that process, the user defined client cancellation routine will be launched, if any.
 * @param[in] pSignal signal received : transmitted as is to cancelClient routine.
 */
void
clientCancellationHandler(int pSignal)
{
// server object data has been registrated to ActiveServer
    ActiveServer->cancelClient(pSignal);
    return;
}//clientCancellationHandler

#endif // __DEPRECATED__


ZStatus
ZAuthenticate_baseS_Select(ZSocketSelect* pSocket)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
ZDataBuffer wReturn;
ZStatus     wSt;
ZNetException wNetException;


    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> starting Base linux authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

//    pSocket->Thread->_MtxCond->wait();
    wSt=pSocket->_read(wUserName);  // wait for select process - events queue then read
    if (wSt!=ZS_SUCCESS)
      return wSt;
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.Data);
        }

//    pMtxCond->wait();
    wSt=pSocket->_read(wPassword);
    if (wSt!=ZS_SUCCESS)
      return wSt;
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.Data);
        }

    wSt=ZAuthenticate_system(wUserName,wPassword);
    if (wSt!=ZS_SUCCESS)
        {
        wNetException.setFromZException( (ZExceptionBase&)ZException.last() );
        }
    else
    {
        wNetException.clear();
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Error,
                                 "User <%s>> successful authentication",
                                 wUserName.Data);
        wNetException.Status = ZS_SUCCESS;
    }
    wReturn.setData(&wNetException,sizeof(wNetException));
    wSt=pSocket->zbasewrite(wReturn);
    if (wSt==ZS_SUCCESS)
                wSt=wNetException.Status;
    return wSt;
} // ZAuthenticate_baseS_Select


#endif // ZSERVERSELECT_CPP
