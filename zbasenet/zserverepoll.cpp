#ifndef ZSERVEREPOLL_CPP
#define ZSERVEREPOLL_CPP

#include "zserverepoll.h"
//#include "zbasenet/zclientsocket.h>

#include "zsslserverepoll.h"
#include "ztoolset/zerror_min.h"


#include <fcntl.h>

namespace zbs {

ZServerEpoll* ActiveServer=nullptr;
class ZSSLServerEpoll;
ZSSLServerEpoll* ActiveSSLServer=nullptr;


#ifdef __COMMENT__

/**
 * @brief ZServerSocket::serverSetup
 * @param pPort             Port to listen to
 * @param pZHAT             ZHostAddressType (IPV6, IPV4)
 * @param pAuthType         ZAuthMethod_type defining how to authenticate user
 * @param pFunction         User function.
 * @param pAuthenticate     Specific authentication routine if any. nullptr otherwise (most of the case)
 * @param pMaxConnections   Maximum allowed connections number.
 * @param pReadTimeout      Timeout for reading socket in seconds. Defaulted to __SERVERREADTIMEOUT_SECONDS__. -1 means infinite wait.
 * @param pWriteTimeout     Timeout for writing socket in seconds. Defaulted to __SERVERWRITETIMEOUT_SECONDS__. -1 means infinite wait.
 * @return
 */
ZStatus
ZServerEpoll::serverSetup(int               pPort,
                           ZHostAddressType pZHAT,
                           ZAuthMethod_type pAuthType,
                           ZApplicationClient_Functor  pFunction,
                           ZAuthenticate_Functor    pAuthenticate, //!< =nullptr most of the case.Replaced by ZAuthMethod_type: excepted for specific authentication (ZAuthMethod_type ZAUT_Specific)
                           const int        pMaxConnections,
                           const int        pReadTimeout,
                           const int        pWriteTimeout)
{
ZStatus wSt;
int wRet=0;
struct addrinfo wAddrInfo_param;
struct addrinfo* wAddrinfo_chain, *wAddrinfo_current;

    Authenticate=pAuthenticate;
    MaxConnections = pMaxConnections;
    Function = pFunction;
    AuthType = pAuthType;

    Family = AF_INET;
//    HostAddressType = pZHAT;
//    Port = htons((in_port_t)pPort.toLong());
    Port = htons((in_port_t)pPort);

    AddressLen = sizeof(sockaddr_in);
    if ((pZHAT&ZHAT_IPV6)==ZHAT_IPV6)
            {
            AddressLen = sizeof(sockaddr_in6);
            Family = AF_INET6;
            }

    memset(&wAddrInfo_param,0,sizeof(wAddrInfo_param));
    wAddrInfo_param.ai_family=Family;
    wAddrInfo_param.ai_socktype = SOCK_STREAM ;
    wAddrInfo_param.ai_flags = AI_PASSIVE;     // accept any incoming connection

    utf8VaryingString wPortStr;
    wPortStr.sprintf("%d",pPort);

    wRet=getaddrinfo(nullptr,wPortStr.toCChar(),&wAddrInfo_param,&wAddrinfo_chain);
    if (wRet!=0)
        {
        ZException.getAddrinfo(wRet,
                               _GET_FUNCTION_NAME_,
                               ZS_SOCKADDRESS,
                               Severity_Error,
                               "Invalid given address parameters or port number/service name <%s>> ",
                               wPortStr.toCChar());
        return ZS_SOCKADDRESS;
        }

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,
                 "%s>> get address to setup server service/port <%s>\n",
                 _GET_FUNCTION_NAME_,
                 pPort);
        }

// chain on address until success or no more address in chain (error)

    wAddrinfo_current= wAddrinfo_chain ;
    Fd = socket(wAddrinfo_current->ai_family,wAddrinfo_current->ai_socktype ,  wAddrinfo_current->ai_protocol);
    while (Fd<0)
        {
        if (wAddrinfo_current->ai_next==nullptr)
                    {
                    ZException.getErrno(-1,
                                        _GET_FUNCTION_NAME_,
                                        ZS_SOCKSETUP,
                                        Severity_Error,
                                        "Cannot setup socket");
//                    cleanAddrinfo_chain (wAddrinfo_chain);    // do not use
                    return ZS_SOCKSETUP;
                    }
        wAddrinfo_current= wAddrinfo_current->ai_next ;
        Fd = socket(wAddrinfo_current->ai_family,wAddrinfo_current->ai_socktype ,  wAddrinfo_current->ai_protocol);
        }// while (Id<0)

    AddressLen = wAddrinfo_current->ai_addrlen;
    memmove(&AddressBulk,wAddrinfo_current->ai_addr,wAddrinfo_current->ai_addrlen);
    cleanAddrinfo_chain (wAddrinfo_chain);

    wRet=bind(Fd,(struct sockaddr *)&AddressBulk , AddressLen);

    //Bind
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

    wSt=addOption(O_NONBLOCK); // set server socket to be non blocking socket
    if (wSt!=ZS_SUCCESS)
                return wSt;
    if (__ZNETVERBOSE__)
            fprintf(stdout,"%s>> Socket Non blocking option set\n",_GET_FUNCTION_NAME_);

    return wSt;
} // serverSetup


#ifdef __COMMENT__
void
ZServerSocket::cleanup(void)
{
    if (ZNetVerbose)
    {
        fprintf(stdout,"%s>> Cleaning up SSL server context for SSL clients : killing all threads and shutting down all connections\n", _GET_FUNCTION_NAME_);
    }
    while (ClientThreads.size()>0)
        {
        ClientThreads.popR()->kill();
        static_cast<ZClientSocket*>(ClientSockets.popR())->zshutdown();
        }
}// cleanup
#endif // __COMMENT__

/**
 * @brief ZServerSocket::runThread Main thread routine
 * After thread has been created, then :
 *
 * - checks authentication according ZAuthenticate_type
 * - if Authentication is OK, then launches user client function
 *
 * @param pClientArgument
 * @return
 */

void*
ZServerEpoll::runThread(void *pClientArgument)
{
ZStatus wSt;
ZClientArgument* wArgument =    static_cast<ZClientArgument*>(pClientArgument);

    switch (wArgument->AuthType)
        {
        case ZAUT_Base:
            {
            wSt= ZAuthenticate_baseZSocket(wArgument->Socket , wArgument);
            break;
                }
        case ZAUT_LDAP:
                {
#ifdef __USE_LDAP__
                wSt= ZAuthenticate_LDAPS(wArgument->Socket);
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
                wSt= wArgument->Authenticate(wArgument->Socket,wArgument);
                break;
                }
    case ZAUT_Noauthentication:
            {
            if (__ZNETVERBOSE__)
                    fprintf(stdout,
                            "%s>> no authentication requested : connection accepted\n",_GET_FUNCTION_NAME_);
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

    wArgument->Status=wSt;
    if (wArgument->Status!=ZS_SUCCESS)
        {
        wArgument->Socket->zshutdown();
        if (__ZNETVERBOSE__)
                   ZException.Thread_exit_abort();
            else
                    pthread_exit(&wArgument->Status);
//        return &wArgument->Status;
        }

//------Now calling user's function--------------------------

    wArgument->Status=wArgument->ClientFunction(wArgument);

    if (__ZNETVERBOSE__)
    {

        fprintf(stdout,"%s>> Client function terminated with status <%s>\n",
                _GET_FUNCTION_NAME_,
                decode_ZStatus(wArgument->Status));
        if (wArgument->Status!=ZS_SUCCESS)
                    ZException.Thread_exit_abort();
    }
    wArgument->Socket->zshutdown();

//    ZStatus wSt = wArgument->Status;

    pthread_exit(&wArgument->Status);

}// runThread



ZStatus
ZServerEpoll::zclose(void)
{
    ClientThreads.lock();
    while (ClientThreads.size()>0)
            {
            static_cast<ZClientSocket*>(ClientSockets.last())->zclose();
            ClientSockets.pop();
//            ClientThreads.last()->join();
        ClientThreads.popR()->cancel();    // should manage chancel signal within each client Thread
        }
    ClientThreads.unlock();
    return ZSocket::zclose();
}//zclose

ZStatus
ZServerEpoll::zshutdown(void)
{
    ClientThreads.lock();
    while (ClientThreads.size()>0)
            {
            static_cast<ZClientSocket*>(ClientSockets.last())->zshutdown();
            ClientSockets.pop();
//            ClientThreads.last()->join();
        ClientThreads.popR()->kill();    // should manage chancel signal within each client Thread
        }
    ClientThreads.unlock();
    return ZSocket::zshutdown();
}//zshutdown


ZStatus
ZServerEpoll::clearOneClientData(const ZThread_Id pId)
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
ZServerEpoll::registerServerCancellation(const int pServerSignal ,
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

    if (ActiveServer!=nullptr) {
        fprintf(stderr,"Cannot have multiple servers.n");
        abort();
    }

//    wActiveServer = static_cast<ZServerEpoll*>(ActiveServer);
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
void
ZServerEpoll::cancelClient(int pSignal)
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

    if (ZNetVerbose)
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

    ClientThreads[ClientToCancel]->exit();  // then exit the thread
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
ZServerEpoll::cancelServer(int pSignal)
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

    if (ZNetVerbose)
        fprintf(stdout,
                "%s>> received server cancellation signal <%s><%s>. Starting server cancellation.\n",
                _GET_FUNCTION_NAME_,
                decode_Signal(pSignal),
                decode_SignalLib(pSignal));
    if (ZNetVerbose)
        fprintf(stdout,
                "%s\n",
                (ServerCancelRoutine)?"Launching user defined server cancellation routine":"No user server cancellation routine defined");
    if (ServerCancelRoutine)
                        ServerCancelRoutine();



    for (long wi=0;wi<ClientThreads.size();wi++)
        {
        sendCancelToClient(wi);
        }// for

    while (ClientThreads.size()>0)
        {
        verifyClientAndKill(0);

        ClientThreads.pop_front();
        ClientSockets.pop_front();
        }// for



// cancel server itself

    if (ZNetVerbose)
        fprintf(stdout,
                "%s>> closing server socket\n",
                _GET_FUNCTION_NAME_);
    zclose();
    fprintf (stdout,
             "%s>> Terminating server run\n",_GET_FUNCTION_NAME_);

    exit (EXIT_SUCCESS);
}//cancelServer

/**
 * @brief ZServerSocket::sendCancelToClient send cancel signal to process and set state of thread to ZTHS_CancelRequested
 * @param pClientRank Rank of Thread to be cancelled. This rank is stored in ClientToCancel
 */
void
ZServerEpoll::sendCancelToClient(long pClientRank)
{
    ClientToCancel = pClientRank;
    if (__ZNETVERBOSE__)
        fprintf(stdout,
                "%s>> sending client cancel signal <%s><%s> to client thread number <%ld>\n",
                _GET_FUNCTION_NAME_,
                decode_Signal(ClientCancelSignal),
                decode_SignalLib(ClientCancelSignal),
                pClientRank);
    if ((ClientThreads[pClientRank]->getState()>0x10)||(ClientThreads[pClientRank]->getState()<2))
                    fprintf (stderr,"%s>> Warning trying to send signal to a non active ZThread. State is <%d>\n",
                             _GET_FUNCTION_NAME_,
                             ClientThreads[pClientRank]->getState());

    ClientThreads[pClientRank]->setState(ZTHS_CancelRequested);
    ClientThreads[pClientRank]->sendSignal(ClientCancelSignal);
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
void
ZServerEpoll::verifyClientAndKill(long pClientRank)
{
ZStatus wSt;
ZClientSocket* wClientSocket=static_cast<ZClientSocket*>(ClientSockets[pClientRank]);
ZThread* wClientThread = ClientThreads[pClientRank];


    if (ClientThreads[pClientRank]->getState()==ZTHS_Terminated)
            {
            if (ZNetVerbose)
                fprintf(stdout,
                        "%s>> Client thread <%ld> has been normally terminated.\n",
                        _GET_FUNCTION_NAME_,
                        ClientThreads[pClientRank]->getId());

            goto verifyClientAndKill_end;
            }
#ifdef __USE_WINDOWS__
    Sleep(Timeout);
#else
    usleep(Timeout);
#endif

    if (ClientThreads[pClientRank]->getState()==ZTHS_Terminated)
                    {
                    if (ZNetVerbose)
                        fprintf(stdout,
                                "%s>> Client thread <%ld> has been normally terminated.\n",
                                _GET_FUNCTION_NAME_,
                                ClientThreads[pClientRank]->getId());

                    goto verifyClientAndKill_end;
                    }
// Naughty thread : must be killed

    ClientThreads[pClientRank]->kill(); // manages mutex lock/unlock



    wSt=wClientSocket->zclose(); // close the client socket

    if (wSt!=ZS_SUCCESS)
            wClientSocket->zshutdown(); // shutdown the client socket


    if (ZNetVerbose)
        fprintf(stdout,
                "%s>> Client thread <%ld> was not responding before timeout. It has been killed and related socket closed or shut down.\n",
                _GET_FUNCTION_NAME_,
                ClientThreads[pClientRank]->getId());
    // delete client objects (Socket and thread) and remove data

verifyClientAndKill_end:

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
void
ZServerEpoll::cancelOneClientFromServer(long pClientRank)
{
    sendCancelToClient(pClientRank);
    verifyClientAndKill(pClientRank);
    return;
}// cancelOneClientFromServer


/**
 * @brief ZServerEpoll::run  listen to incoming connections. accept connection, verify authentication, create a socket for incoming connection create a thread
 * @param pMaxConnections maximum number of allowed connections. If negative, then accepted connection number is set to minimum value 1
 *
 *  Server connection and client authentication scheme
 *
 *  Server receive connection request from client
 *
 *  server creates a thread with argument : pointer to a structure containing
 *  - a pointer to the ZSocket object
 *  - an authentication routine
 *
 *  Authentication routine reads from socket
 *  - user name B64 coded
 *  - password B64 coded
 *
 *  Then call appropriate Authentication base routine (ZAuthentication_baseLinux) that check credentials and returns
 *  - ZS_SUCCESS if authentication is OK
 *  - error status with ZException set with appropriate message if not : either invalid username, invalid password or access right problem
 *
 *  Authentication routine then send returned status to client
 *
 *  If status is not ZS_SUCCESS (not authenticated) connection is closed.
 *
 *
 *
 * @return
 */
ZStatus
ZServerEpoll::run(const int pMaxConnections, const int pEventQueueLength)
{
    ZClientArgument * wClientArgument;
    int wRet=0;
#define __MAX_EVENTS__  10
    struct epoll_event wEpollEvent , wEventArray[__MAX_EVENTS__];
//    struct epoll_event* wEvents;


    // Cancellation handlers must have been defined

    /*    if ((ServerCancelSignal<0)||(ClientCancelSignal<0))
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                             ZS_SOCKERROR,
                             Severity_Error,
                             "Cancel handlers must have been defined before running the server. Use registerServerCancellation().");
        ZException.exit_abort();
        }
*/
    if (pMaxConnections<0)
    {
        if (MaxConnections<0)
            MaxConnections = 1;
    }
    else
        MaxConnections = pMaxConnections;

    if (__ZNETVERBOSE__)
    {
        fprintf (stdout,"%s>> Server will listen to new connections. Max connections number is %ld\n",
                _GET_FUNCTION_NAME_,
                MaxConnections);
    }

    errno=0;
    epollFd = epoll_create1(0);
    if (epollFd<0)  {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Error,
                            "error while creating epoll environment (epoll_create)");
        return ZS_SYSTEMERROR;
    }

    wEpollEvent.data.fd = ZServerEpoll::Fd ;   //   ZServerEpoll::Fd  (listen socket) is refixed for readability.
//    wEpollEvent.events = EPOLLOUT | EPOLLIN | EPOLLET;   // in input/output and with Edge Triggered option
    wEpollEvent.events = EPOLLIN ;   // in input and WITHOUT Edge Triggered option

    wRet = epoll_ctl (epollFd, EPOLL_CTL_ADD, ZServerEpoll::Fd, &wEpollEvent); // add server fd to epoll base
    if (wRet < 0)
    {
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SYSTEMERROR,
                            Severity_Error,
                            "error while adding server socket fd (listen) to epoll context (epoll_ctl)");
        close(epollFd);
        return ZS_SYSTEMERROR;
    }

    ZArray<struct epoll_event> wEventQueue (pEventQueueLength, _cst_realloc_quota);


    //Listen
    while (true)
    {
            errno=0;
            int wNbFds = epoll_wait(epollFd, wEventArray, __MAX_EVENTS__, -1);
            if (wNbFds < 0) {
                ZException.getErrno(-1,
                                    _GET_FUNCTION_NAME_,
                                    ZS_SOCKLISTEN,
                                    Severity_Error,
                                    "Error while epoll waits (listen) for event (epoll_wait)");
                return ZS_SOCKLISTEN;
            }

            for (int wi = 0; wi < wNbFds; wi++) {
                if (wEventArray[n].data.fd == ZServerEpoll::Fd) {
                    zbs::ZSocket * wClientSocket = new zbs::ZSocket;

                    wClientSocket->AddressLen = sizeof(wClientSocket->AddressBulk);
                    //                  ------
                    wClientSocket->Fd = accept(ZServerEpoll::Fd, (struct sockaddr *)&wClientSocket->AddressBulk, (socklen_t*)&wClientSocket->AddressLen);
                    //                  ------
                    if (wClientSocket->Fd < 0)
                    {
                        delete wClientSocket;
                        ZException.getErrno(-1,
                                            _GET_FUNCTION_NAME_,
                                            ZS_SOCKACCEPT,
                                            Severity_Error,
                                            "Error while accepting new connection");
                        return ZS_SOCKACCEPT;
                    }
                    if (__ZNETVERBOSE__)
                    {
                        fprintf (stdout,"%s>> Server is accepting a new connection at %s\n", _GET_FUNCTION_NAME_,ZTime::currentTime().toString());
                    }

                    wEpollEvent.events = EPOLLIN ; /* no EPOLLET */
                    errno = 0;
                    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, wClientSocket->Fd, &wEpollEvent) == -1) {
                        ZException.getErrno(-1,
                                            _GET_FUNCTION_NAME_,
                                            ZS_SOCKACCEPT,
                                            Severity_Error,
                                            "Error while accepting new connection");
                        delete wClientSocket;
                    }


                } else {
                    do_use_fd(events[n].data.fd);
                }
            }


        if ((wRet=listen(Fd , MaxConnections)) < 0)
        {
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKLISTEN,
                                Severity_Error,
                                "Error while server is listening");
            return ZS_SOCKLISTEN;
        }


        zbs::ZSocket * wClientSocket = new zbs::ZSocket;

        wClientSocket->AddressLen= sizeof(wClientSocket->AddressBulk);

        //                  ------
        wClientSocket->Fd = accept(Fd, (struct sockaddr *)&wClientSocket->AddressBulk, (socklen_t*)&wClientSocket->AddressLen);
        //                  ------
        if (wClientSocket->Fd < 0)
        {
            delete wClientSocket;
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKACCEPT,
                                Severity_Error,
                                "Error while accepting new connection");
            return ZS_SOCKACCEPT;
        }
        if (__ZNETVERBOSE__)
        {
            fprintf (stdout,"%s>> Server is accepting a new connection\n", _GET_FUNCTION_NAME_);
        }
        wClientSocket->Family = wClientSocket->AddressIPV6->sin6_family ;
        wClientSocket->Port = wClientSocket->AddressIPV6->sin6_port ;

        wClientArgument = new ZClientArgument (wClientSocket,Function,Authenticate,AuthType);

        ClientSockets.push(wClientSocket);

        //    ZClientArgument.Socket = wClientSocket;
        if (__ZNETVERBOSE__)
        {
            fprintf (stdout,"%s>Creating new client thread\n", _GET_FUNCTION_NAME_);
        }
        ZThread* wThread = new ZThread();
        if (!wThread->start((ZTH_Functor)&runThread,wClientArgument))
            return ZException.last().Status;

        ClientThreads.push(wThread);
        if (__ZNETVERBOSE__)
        {
            fprintf (stdout,"%s>Client thread has been created\n", _GET_FUNCTION_NAME_);
        }

        // ----------tests--------------
        //   sleep (5);
        //   printf (" ---Test--- cancelling client <%ld>\n",ClientThreads.lastIdx());
        //   cancelOneClientFromServer(ClientThreads.lastIdx());
        //    break;
        // ---------end tests--------------
    }// while (true)


    return ZS_SUCCESS;
}// run


/**
 * @brief ZServerEpoll::handleNewConnection Manages to create a new client thread, its socket and its data
 * @return
 */
ZStatus
ZServerEpoll::handleNewConnection(void)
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

    wThread->startNoLoopVariadic(&ZServerSelect::runClientThread,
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


ZStatus
ZServerEpoll::removeFDFromEpoll(SOCKET_DESCRIPTOR_TYPE pFd)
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
//        close(pFd);
        return ZS_SYSTEMERROR;
    }
    close(pFd);
}

#endif // __COMMENT__

} // namespace zbs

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
    if (ActiveServer!= nullptr) {
//        ActiveServer->cancelServer(pSignal);
        if (ActiveServer->ServerCancelCallback!=nullptr)
            ActiveServer->ServerCancelCallback();
    }
    if (ActiveSSLServer!= nullptr) {
//        ActiveSSLServer->cancelServer(pSignal);
        if (ActiveSSLServer->ServerCancelCallback!=nullptr)
                ActiveSSLServer->ServerCancelCallback();
    }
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

#endif // ZSERVEREPOLL_CPP
