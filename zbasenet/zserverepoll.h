#ifndef ZSERVEREPOLL_H
#define ZSERVEREPOLL_H

#include <sys/epoll.h>

#include "config/zconfig_network.h"

#include "znetcommon.h"

#include "znetauthenticate.h"


#include "zserversocket.h"
#include "zclientsocket.h"

#include "ztoolset/utfvaryingstring.h"

#include "zserverepollabstract.h"

#include "zauthorizations.h"


/*

Server side

    ZServerSocket   :   (unique) socket for server used to connect with network

    ZClientSocket   :   (many) Server side : socket used by server to communicate with clients

Client side

    ZClientSocket  :  (unique) Client side : socket used by client to connect and communicate with server







*/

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
 *                                          use method from the main process
 *
 *  server initialization   serverSetup
 *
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




/*
class ZClientArgument;

typedef ZStatus (*ZAuth_Functor) (ZSocket* pSocket);
typedef ZStatus (*ZClient_Functor)(ZClientArgument*);
*/



typedef void    (*userClientCancelRoutine) (ZBaseSocket* pSocket);
typedef void    (*userServerCancelRoutine) (void);


#define __MAX_EVENT_QUEUE_LENGTH__ 64

namespace zbs {

#ifdef __TEMPLATE__
class ZServerEpoll : protected ZServerEpollAbstract<ZClientSocket,ZServerSocket>
#else
class ZServerEpoll : public ZServerEpollAbstract
#endif
{
public:
    typedef ZServerSocket _Base;

    ZServerEpoll(void):ZServerEpollAbstract(this,false) {}
    ~ZServerEpoll(void) {ZServerSocket::zshutdown();}


    // in thread routines



    //    static ZStatus defaultRunThread(ZArgList *pArgList);

//    static ZStatus handleNewConnection(ZServerEpollAbstract *wServer, ZBaseSocket *pSocket);
    ZStatus handleNewConnection( ZBaseSocket *pSocket);

    ZUserArray _UserArray;

#ifdef __SEE_ABSTRACT__
    ZStatus serverSetup(int                 pPort,
                        ZHostAddressType    pZHAT,
                        ZAuthMethod_type    pAuthType,
                        ZApplicationClient_Functor     pFunction,
                        ZAuthenticate_Functor       pAuthenticate,
                        const int           pMaxConnections = -1,
                        const int           pReadTimeout = __SERVERREADTIMEOUT_MILLISECONDS__,
                        const int           pWriteTimeout = __SERVERWRITETIMEOUT_MILLISECONDS__);

    //    listen(void);
    /* runs the main server loop waiting for connection */
    ZStatus run(const int pMaxConnections=-1, const int pEventQueueLength=__MAX_EVENT_QUEUE_LENGTH__);

    ZStatus removeFDFromEpoll(SOCKET_DESCRIPTOR_TYPE pFd);

    static void* runThread(void *pClientArgument);

    ZStatus handleNewConnection(void);

public:
//    void cleanup(void);

    ZStatus zclose(void) ;
    ZStatus zshutdown(void);

    ZStatus clearOneClientData(const ZThread_Id pId);

    void cancelOneClientFromServer(long pClientRank);

    void sendCancelToClient(long pClientRank);
    void verifyClientAndKill(long pClientRank);

    void    registerServerCancellation(const int pServerSignal,
                                       const int pClientSignal,
                                       unsigned int pTimeout,
                                       serverCancelCallback pServerCancelRoutine,
                                       clientCancelCallback pClientCancelRoutine);
    void    cancelServer(int pSignal);
    void    cancelClient(int pSignal);

*/
protected:
    ZAuthMethod_type                AuthType=ZAUT_Nothing ; //!< Authentication type : will define what authentication routine will be called
    ZAuthenticate_Functor               Authenticate=nullptr;   //!< nullptr in most of the cases.Specific authentication routine address. Must give ZS_SUCCESS if ok or ZS_AUTHINV if not

    ZArray<ZThread*>            ClientThreads;
    long                        MaxConnections=1; //!< maximum number of clients accepted by server. defaulted to 1
    ZApplicationClient_Functor             Function=nullptr;       //!< client routine (set to client argument)
    ZArray<void*>               ClientSockets;  //!< contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type

    ZThread_Id                  ServerPid;
    unsigned long               Timeout;
    long                        ClientToCancel=-1; //!< in case of cancellation request, client rank to be cancelled
    int                         ServerCancelSignal=-1;
    int                         ClientCancelSignal=-1;




    clientCancelCallback     ClientCancelRoutine=nullptr;
    serverCancelCallback     ServerCancelRoutine=nullptr;
#endif // __SEE_ABSTRACT__

};// ZServerEpoll


/**
 * @brief ZServerEpoll::runCore runs the code for either being in main process thread or within a dedicated server thread
 * @param wServer
 * @return
 */
#ifdef __TEMPLATE__
template<class _ClientSocketType,class _ServerSocketType>
ZStatus
ZServerEpollAbstract<_ClientSocketType,_ServerSocketType>::runCore(ZServerEpollAbstract *wServer)
#else
ZStatus runCore(ZServerEpoll *wServer)
#endif
{
    ZStatus     wSt;
    timeval     wEpollTimeout;
    ZClientArgument * wClientArgument;
    int wRet=0;
#define __MAX_EVENTS__  10




//    ErrorLog.textWithTimeStamp(ZAIES_Info,"Starting Epoll Server.");

    struct epoll_event wEpollEvent , wEventArray[__MAX_EVENTS__];

    //int         wSocketNb=0; // returned by select : number of file descriptors available for a read operation


    if (__ZNETVERBOSE__) {
        wServer->_ErrorLog.textLog("Epoll Server will listen to new connections.\n"
                " Port number is %d\n"
                " Max connections number is set to <%ld>\n"
                " Epoll timeout is set to <%ld> seconds <%ld> microseconds\n"
                " Client socket set-up:\n"
                "      NonBlocking     <%s>\n"
                "      read timeout is <%ld> \n"
                "      write timeout is <%ld> \n"
                "-------------------------<%s>----------------------------------\n",
                wServer->Port,
                wServer->MaxConnections,
                wServer->_EpollTimeout.tv_sec,
                wServer->_EpollTimeout.tv_usec,
                wServer->NonBlocking?"Non blocking":"Blocking",
                wServer->ReadTimeout,
                wServer->WriteTimeout,
                ZTime::getCurrentTime().toString().toCChar());
        /*
        fprintf (stdout,
                "%s>> Epoll Server will listen to new connections.\n"
                " Port number is %d\n"
                " Max connections number is set to <%ld>\n"
                " Epoll timeout is set to <%ld> seconds <%ld> microseconds\n"
                " Client socket set-up:\n"
                "      NonBlocking     <%s>\n"
                "      read timeout is <%ld> \n"
                "      write timeout is <%ld> \n"
                "-------------------------<%s>----------------------------------\n",
                _GET_FUNCTION_NAME_,
                wServer->Port,
                wServer->MaxConnections,
                wServer->_EpollTimeout.tv_sec,
                wServer->_EpollTimeout.tv_usec,
                "Blocking",
                wServer->ReadTimeout,
                wServer->WriteTimeout,
                ZTime::getCurrentTime().toString().toCChar());
*/
    }


    if ((wServer->PerfFlag)&& (wServer->ServerPMS)) {
        wServer->ServerPMS->Start.getCurrentTime();
        wServer->ServerPMS->TimerProcessing.start();
    }

    errno=0;
    wServer->epollFd = epoll_create1(0);
    if (wServer->epollFd<0)  {
        wServer->_ErrorLog.createErrnoZException(errno,_GET_FUNCTION_NAME_,ZS_SYSTEMERROR,Severity_Error,"error while creating epoll environment (epoll_create).");
/*        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Error,
                            "error while creating epoll environment (epoll_create)");*/
        return ZS_SYSTEMERROR;
    }

    /* creating epoll context */

    wEpollEvent.data.fd = wServer->ZServerSocket::Fd ;   //   ZServerSocket::Fd  (listen socket) is prefixed for readability.
    //    wEpollEvent.events = EPOLLOUT | EPOLLIN | EPOLLET;   // in input/output and with Edge Triggered option
    wEpollEvent.events = EPOLLIN ;   // in input and WITHOUT Edge Triggered option

    wRet = epoll_ctl (wServer->epollFd, EPOLL_CTL_ADD, wServer->ZServerSocket::Fd, &wEpollEvent); // add server listen fd to epoll base
    if (wRet < 0) {
        wServer->_ErrorLog.createErrnoZException(errno,_GET_FUNCTION_NAME_,ZS_SYSTEMERROR,Severity_Fatal,"fatal error while adding server socket fd (listen) to epoll context (epoll_ctl).");
 /*       ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Fatal,
                            "fatal error while adding server socket fd (listen) to epoll context (epoll_ctl)");
*/
        close(wServer->epollFd);
        return ZS_SYSTEMERROR;
    }

    wSt=wServer->ServerThread->processEventQueue(); // Break status could be ZS_CANCEL or any bad status returned by an executed user function

    // listen thru epoll

    while (wSt==ZS_SUCCESS ) {
        errno=0;
        int wNbFds = epoll_wait(wServer->epollFd, wEventArray, __MAX_EVENTS__, -1);

        if ((wServer->PerfFlag)&& (wServer->ServerPMS)) {
            wServer->ServerPMS->TimerProcessing.end();
            wServer->ServerPMS->ProcessingTime +=wServer->ServerPMS->TimerProcessing.getDeltaTime();

            wServer->ServerPMS->TimerIdle.start();
        }

        if (wNbFds < 0) {
            wServer->_ErrorLog.createErrnoZException(errno,_GET_FUNCTION_NAME_,ZS_SOCKLISTEN,Severity_Severe,"Error while epoll waits (listen) for event (epoll_wait).");
 /*
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKLISTEN,
                                Severity_Severe,
                                "Error while epoll waits (listen) for event (epoll_wait)");
*/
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
                if (wEventArray[wi].data.fd == wServer->ZServerSocket::Fd) {  /* new connection request ? */

                    zbs::ZBaseSocket * wSocket = new zbs::ZBaseSocket;
                    //                wClientSocket->AddressLen = sizeof(wClientSocket->AddressBulk);  // already done in ZSocket constructor
                    errno=0;
                    //                  ------
                    wSocket->Fd = accept(wServer->ZServerSocket::Fd, (struct sockaddr *)&wSocket->AddressBulk, (socklen_t*)&wSocket->AddressLen);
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


                    wServer->handleNewConnection(wSocket);
                    break;
                } // /* new connection request ? */

                /* here input from client socket : events[n].data.fd */

                ZClientInfo<ZBaseSocket>* wCI = wServer->_ClientInfoArray.getBySocketFd(wEpollEvent.data.fd);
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


        wServer->manageEndedClients();  // Server must clean Clients that could have been exited or cancelled

        wSt=wServer->ServerThread->processEventQueue(); // Break status could be ZS_CANCEL or any bad status returned by an executed user function
        //          if (wSt!=ZS_SUCCESS) // Break status could be ZS_CANCEL or any bad status returned by an executed user function
        //              break;
    }// while (wSt==ZS_SUCCESS )


    wServer->zserverInThreadShutdown(); // in thread routine : cancel all active threads and quit server

    return wSt;
}//runCore





extern ZServerEpoll* ActiveServer ;

} // namespace zbs

/*
 * For cancelling clients' threads we cannot use pthread_cancel, as it refers to SIGCANCEL and should be common to both server and clients threads/process
 * So we must differienciate in trapping two kinds of signals : one for server object, the other one for clients threads
 */

#ifdef __DEPRECATED__
#define     __SIG_CANCELSERVER__    SIGUSR1
#define     __SIG_CANCELCLIENT__    SIGUSR2
#define     __SIG_ABORT__           SIGINT

#define     __TIMEOUT_DEFAULT__     5

void serverCancellationHandler(int pSignal);
void clientCancellationHandler(int pSignal);
#endif // __DEPRECATED__





#endif // ZSERVEREPOLL_H
