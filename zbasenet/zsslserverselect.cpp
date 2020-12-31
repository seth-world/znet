#ifndef ZSSLSERVERSELECT_CPP
#define ZSSLSERVERSELECT_CPP

#include <zbasenet/zsslexception.h>

#include <zbasenet/zsslserverselect.h>
#include <zbasenet/zsslclientsocket.h>

using namespace zbs;

/**
 * @brief ZSSLServerSelect::loadCertificates for a server, loads any certificates and keys that are located in <CAPath> location
 *
 *
 *
 *
 *
 *
 */
ZStatus
ZSSLServerSelect::loadCertificates(const char*pCertFilename, const SSLFileFormat_type pFormat )

{
ZStatus wSt;
int wRet;
int wSSLFormat;
const char* wFormatString;
    if (Context==nullptr)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_SSLINIT,
                              Severity_Fatal,
                              "SSL socket context must first be initialized before loading certificate(s).");
        ZException.exit_abort();
        }




// within CAPath, any file should be a certificate and key
/*    wSt = CertPath.fileList(wCertsList);
    if (wSt!=ZS_SUCCESS)
                    return wSt;

*/

    switch (pFormat)
    {
        case SFF_PEM :
            {
             wSSLFormat= SSL_FILETYPE_PEM;
             wFormatString = "PEM - Ascii";
            break;
            }
        case SFF_ASN1 :
            {
            wSSLFormat= SSL_FILETYPE_ASN1;
            wFormatString = "ASN1 - Binary";
            break;
            }
        default:
            {
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_INVTYPE,
                                  Severity_Severe,
                                  " Invalid given SSLFileFormat_type <%d>",(int)pFormat);
            }
    }// switch



    /* Set the key and cert */
    if ((wRet=SSL_CTX_use_certificate_file(Context, pCertFilename,wSSLFormat)) <= 0)

        {
        getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot load and initialize SSL certificate for SSL socket (NB: required format is %s)",decode_SFF(pFormat));
        return ZS_SSLCERT;
        }
    if (__ZNETVERBOSE__)
                    fprintf (stdout,"%s>> Certificate <%s> format <%s> loaded\n",
                             _GET_FUNCTION_NAME_,
                             pCertFilename,
                             decode_SFF(pFormat));
    CertFile=pCertFilename;
    CertFileType =pFormat;
    return ZS_SUCCESS;
}// loadCertificates

ZStatus
ZSSLServerSelect::loadPrivateKey( const char*pKeyFilename, const SSLFileFormat_type pFormat)

{
//ZStatus wSt;
int wRet;
int wSSLFormat;

    if (Context==nullptr)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_SSLINIT,
                              Severity_Fatal,
                              "SSL socket context must first be initialized before loading Private key.");
        return ZS_SSLINIT;
        }


    switch (pFormat)
        {
        case SFF_PEM :
            {
            wSSLFormat= SSL_FILETYPE_PEM;
            break;
            }
        case SFF_ASN1 :
            {
            wSSLFormat= SSL_FILETYPE_ASN1;
            break;
            }
        default:
            {
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_INVTYPE,
                                  Severity_Severe,
                                  " Invalid given private key SSLFileFormat_type <%d> <%s>",(int)pFormat, decode_SFF(pFormat));
            }
    }// switch

    if ((wRet=SSL_CTX_use_PrivateKey_file(Context, pKeyFilename, wSSLFormat)) <= 0 )
        {
//        ERR_print_errors_fp(stderr);
        getSSLError(_GET_FUNCTION_NAME_,
                    ZS_SSLCERT,
                    Severity_Fatal,
                    "Cannot load and initialize SSL private key for SSL socket (NB: required format is <%s>)",
                    decode_SFF(pFormat));

        zserverShutdown();
        return ZS_SSLCERT;
        }
    if (__ZNETVERBOSE__)
            fprintf (stdout,"%s>> Private Key loaded\n", _GET_FUNCTION_NAME_);
    if ( !SSL_CTX_check_private_key(Context) )
    {
        fprintf(stderr, "Private key does not match the public certificate\n");
        abort();
    }
    fprintf (stdout,"%s>> Private Key Checked\n", _GET_FUNCTION_NAME_);

    KeyFile=pKeyFilename;
    KeyFileType =pFormat;
    return ZS_SUCCESS;
}// loadPrivateKey


ZStatus
ZSSLServerSelect::SSLSetup(const char *pCertFilename, const char *pKeyFilename,const char* pCertPath,const char*pKeyPath)
{
ZStatus wSt;
    wSt=createServerContext();
    if (wSt!=ZS_SUCCESS)
                    return wSt;
/*    wSt=setDefaultCertificatePath(pCertFilename,pCertPath);
    if (wSt!=ZS_SUCCESS)
                    return wSt;
*/
    ZSSL_set_password(__PASSWORD__);
    SSL_CTX_set_default_passwd_cb(Context, &ZSSL_password_callback);

    if (loadCertificates(pCertFilename)!=ZS_SUCCESS)
                                    return ZException.getLastStatus();

    if (loadPrivateKey(pKeyFilename)!=ZS_SUCCESS)
                                    return ZException.getLastStatus();
    return ZS_SUCCESS;

}// SSLSetup
/**
 * @brief ZSSLServerSelect::SSLserverSetup
 *
 *  pClientFunction and pAuthenticate are undifferentiated function that may manage either base connection or SSL connections
 * within its base object _ClientSocketType zread() zwrite() and zclose()
 *
 * @param pCertFilename Certificate file name
 * @param pKeyFilename  Key file name
 * @param pCertPath   path to certificate file
 * @param pKeyPath    path to key file
 * @param pPort       Listening port
 * @param pFamily     Type of socket : AF_ANY, AF_INET, AF_INET6
 * @param pAuthType   defines authentication process :
 *                    could be system standard (ZAUT_Base), LDAP (ZAUT_LDAP) -> pAuthenticate is nullptr and disguarded
 *                    Application specific (ZAUT_Specific: in this case, pAuthenticate routine must exist)
 *                    No authentication (ZAUT_Noauthentication) -> pAuthenticate is nullptr and disguarded
 * @param pUserFunction Mandatory static routine address that will manage application part of client connection.
 * @param pAuthenticate Application specific authentication routine.<b>
 *                      Must be nullptr is authentication is standard (either system ; ZAUT_Base or LDAP : ZAUT_LDAP) and must exist if ap
 * @param pMaxConnections Maximum number of allowed connections. If -1, then set to default system value : SOMAXCONN
 * @param pSelectTimeout mandatory Timeout in seconds for select to wait for sockets to be ready for input operation.
 *                       When this timeout is exhausted, server thread will process its event queue.
 *                       Defaulted to (see zconfig_network.h)__SERVERSELECTTIMEOUT_MILLISECONDS__. It cannot be set to -1.
 * @param pNonBlocking   NonBlocking flag for created client socket.
 *                                  - true : created client sockets will be non blocking.
 *                                  - false : created client sockets will be blocking (default).
 * @param pReadTimeout   Timeout for reading client socket in milliseconds. Defaulted to (see zconfig_network.h)__SERVERREADTIMEOUT_MILLISECONDS__. -1 means infinite wait.
 * @param pWriteTimeout  Timeout for writing client socket in milliseconds. Defaulted to (see zconfig_network.h)__SERVERWRITETIMEOUT_MILLISECONDS__. -1 means infinite wait.
 * @return
 */
ZStatus
ZSSLServerSelect::SSLserverSetup(const char *pCertFilename,
                              const char *pKeyFilename,
                              const char* pCertPath,
                              const char*pKeyPath,
                              int pPort,
                              int pFamily,
                              ZAuthMethod_type pAuthType,
                              ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>::ZClient_Functor pUserFunction,
                              clientCancelCallback pClientCancelRoutine,
                              ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>::ZAuth_Functor pAuthenticate,
                              const int pMaxConnections,
                              const int pSelectTimeout,
                              bool      pNonBlocking,
                              const int pReadTimeout,
                              const int pWriteTimeout)
{
ZStatus wSt;
//    BaseServerSocket = new ZServerSocket();
//    wSt=BaseServerSocket->serverSetup(pPort,
    wSt= ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>::serverSetup(pPort,
                                                                           pFamily,
                                                                           pAuthType,
                                                                           pUserFunction,
                                                                           pClientCancelRoutine,
                                                                           pAuthenticate,
                                                                           pMaxConnections,
                                                                           pSelectTimeout,
                                                                           pNonBlocking,
                                                                           pReadTimeout,
                                                                           pWriteTimeout);

    if (wSt!=ZS_SUCCESS)
                return wSt;

// QED
/*    SSLFunction = pFunction;
    SSLAuthenticate = pAuthenticate;
*/

    wSt=SSLSetup(pCertFilename,pKeyFilename,pCertPath,pKeyPath);
    return wSt;
}// SSLserverSetup

ZStatus
ZSSLServerSelect::zserverClose(void)
{
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,"%s>> Shutting down SSL server : Cleaning up SSL server context for SSL clients : killing all threads and shutting down all connections\n", _GET_FUNCTION_NAME_);
    }
    _Base::stopAllClients();
    cleanup_openssl();

    return _Base::zclose();


}// zserverClose
ZStatus
ZSSLServerSelect::zserverShutdown(void)
{
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,"%s>> Shutting down SSL server : Cleaning up SSL server context for SSL clients : killing all threads and shutting down all connections\n", _GET_FUNCTION_NAME_);
    }
    _Base::stopAllClients();
    cleanup_openssl();
    return _Base::zshutdown();
}// zserverShutdown

ZStatus
ZSSLServerSelect::zstartServer(void)
{

    fprintf (stdout,"%s>> Creating server thread\n",_GET_FUNCTION_NAME_);
    ServerThread= new ZThread;
    ServerThread->setIdentity("Server$root");
    ServerThread->startNoLoopVariadic(&ZSSLServerSelect::runServerThread,this,nullptr);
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
ZSSLServerSelect::runServerThread(ZArgList*pArglist)
{

ZSSLServerSelect* wServer =
        static_cast<ZSSLServerSelect*>(pArglist->Tab[0]);
ZStatus wSt=runCore (wServer);
    return wSt;
}// runServerThread

/**
 * @brief ZServerSelect::runCore runs the code for either being in main process thread or within a dedicated server thread
 * @param wServer
 * @return
 */
ZStatus
ZSSLServerSelect::runCore(ZSSLServerSelect*wServer)
{
ZStatus     wSt;
timeval     wSelectTimeout;
fd_set      wFDset,wFDsetExc;
int         wSocketNb=0; // returned by select : number of file descriptors available for a read operation
//ZServerPMS wPMS;


    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,
                 "%s>> SSL Server will listen to new connections.\n"
                 " SSL Port number is %d\n"
                 "Max connections number is set to <%ld>\n"
                 "Select timeout is set to <%ld> seconds <%ld> microseconds\n"
                 "Client socket set-up:\n"
                 "      NonBlocking     <%s>\n"
                 "      read timeout is <%ld> \n"
                 "      write timeout is <%ld> \n"
                 "-----------------------------------------------------------\n",
                 _GET_FUNCTION_NAME_,
                 wServer->NetPort,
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


    if (wServer->PerfFlag && wServer->ServerPMS)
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

    if (wServer->PerfFlag && wServer->ServerPMS)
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
ZSSLServerSelect::run_mainProcess(void)
{
    return runCore(this);
}




/**
 * @brief ZServerSelect::handleNewConnection Manages to create a new client thread, its socket and its data
 * @return
 */
#ifdef __COMMENT__
ZStatus
ZSSLServerSelect::handleNewConnection(void)
{
    if (PerfFlag)
            {
            ServerPMS->AcceptClients++;
            }

    ZSSLSocketSelect * wClientSocket = zaccept();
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

    wThread->_startNoLoop(&runClientThread,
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
void
ZSSLServerSelect::cleanup(void)
{
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,"%s>> Cleaning up SSL server context for SSL clients : killing all threads and shutting down all connections\n", _GET_FUNCTION_NAME_);
    }
    ClientThreads.lock();
    while (ClientThreads.size()>0)
        {
        ClientThreads.popR()->kill();
        static_cast<ZSSLClientSocket*>(ClientSockets.popR())->zshutdown();
        }
    ClientThreads.unlock();
}// cleanup
#endif // __COMMENT__

#ifdef __COMMENT__
void*
ZSSLServerSelect::SSLrunThread(void *pSSLClientArgument)
{
ZStatus wSt;
//ZSSLClientArgument* wSSLArgument =    static_cast<ZSSLClientArgument*>(pSSLClientArgument);
ZSSLClientSocket*wSSLClientSocket =wSSLArgument->SSLClientSocket;

// Initiate SSL handshaking

    wSSLClientSocket->SSLObject = SSL_new(wSSLClientSocket->Context); // from the SSL server context copied
    if (SSL_set_fd(wSSLClientSocket->SSLObject, wSSLClientSocket->Fd )<=0)
            {
            ZException.getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_SSLACCEPT,
                                   Severity_Error,
                                   "Cannot initiate SSL handshaking with client (SSL_set_fd)");
            wSSLClientSocket->zshutdown();
            ZException.Thread_exit_abort();
             }

    if (SSL_accept(wSSLClientSocket->SSLObject) <= 0) {
        ZException.getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLACCEPT,
                               Severity_Error,
                               "Cannot initiate SSL handshaking with client (SSL_accept)");
        wSSLClientSocket->zshutdown();
        ZException.Thread_exit_abort();
            }

    if (__ZNETVERBOSE__)
            fprintf(stdout,"%s>> SSL Thread successfully negociated SSL handshaking\n"
                    "Authenticating..\n",_GET_FUNCTION_NAME_);

    switch (wSSLArgument->AuthType)
        {
        case ZAUT_Base:
            {
            wSt= ZAuthenticate_baseSSL(wSSLArgument->SSLClientSocket);
            break;
                }
        case ZAUT_LDAP:
                {
#ifdef __USE_LDAP__
                wSt= ZAuthenticate_LDAPSSL(wSSLArgument->SSLSocket);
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
                wSt= wSSLArgument->Authenticate(wSSLArgument->SSLClientSocket);
                break;
                }
        case ZAUT_Noauthentication:
                {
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

    wSSLArgument->Status=wSt;
    if (wSSLArgument->Status!=ZS_SUCCESS)
        {
        wSSLArgument->SSLClientSocket->zshutdown();
        if (__ZNETVERBOSE__)
                   ZException.Thread_exit_abort();
            else
                    pthread_exit(&wSSLArgument->Status);
//        return &wArgument->Status;
        }

//------Now calling user's function--------------------------

    wSSLArgument->Status=wSSLArgument->ClientFunction(wSSLArgument);

    if (__ZNETVERBOSE__)
    {

        fprintf(stdout,"%s>> Client function terminated with status <%s>\n",
                _GET_FUNCTION_NAME_,
                decode_ZStatus(wSSLArgument->Status));

        ZException.Thread_exit_abort();
    }

//!--------Normal termination : Ending server side for client connection---------------------
//!
    wSSLArgument->SSLClientSocket->zclose();
    pthread_exit(&wSSLArgument->Status);
}// runThread

ZStatus
ZSSLServerSelect::SSLrun(const int pMaxConnections)
{
//ZSSLClientArgument *wSSLClientArgument;
int wRet=0;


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

    //Listen
    while (true)
    {
    if ((wRet=listen(ZServerSocket::Fd , MaxConnections))<0)
        {
        ZException.getErrno(-1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKLISTEN,
                             Severity_Error,
                             "Error while server is listening");
        return ZS_SOCKLISTEN;
        }


    ZSSLSocketSelect * wSSLClientSocket = new ZSSLSocketSelect;

    wSSLClientSocket->AddressLen= sizeof(wSSLClientSocket->AddressBulk);

    //                     ------
    wSSLClientSocket->Fd = accept(Fd, (struct sockaddr *)&wSSLClientSocket->AddressBulk, (socklen_t*)&wSSLClientSocket->AddressLen);
    //                     ------
    if (wSSLClientSocket->Id < 0)
            {
            delete wSSLClientSocket;
            ZException.getErrno(-1,
                                _GET_FUNCTION_NAME_,
                                ZS_SOCKACCEPT,
                                Severity_Error,
                                "Error while accepting new connection");
            return ZS_SOCKACCEPT;
            }
    if (__ZNETVERBOSE__)
            {
            utfdescString wAddressToPrint;
            fprintf (stdout,"%s>> Server is accepting a new connection from node <%s>\n",
                     _GET_FUNCTION_NAME_,
                     inet_ntop(wSSLClientSocket->AddressBulk.sin6_family,
                               &wSSLClientSocket->AddressBulk,
                               wAddressToPrint.content,
                               cst_desclen));
            }


    wSSLClientSocket->Family = wSSLClientSocket->AddressIPV6->sin6_family ;
    wSSLClientSocket->Port = wSSLClientSocket->AddressIPV6->sin6_port ;

    wSSLClientSocket->Context = Context;    // SSL context is copied from SSL server context

//    wSSLClientArgument = new ZSSLClientArgument (wSSLClientSocket,SSLFunction,SSLAuthenticate,AuthType);



//    ZClientArgument.Socket = wClientSocket;
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>Creating new client thread\n", _GET_FUNCTION_NAME_);
        }
    ZThread* wThread = new ZThread();
    if (!wThread->start((ZTH_Functor)&SSLrunThread,wSSLClientArgument))
                                                return ZException.getLastStatus();

//    SSLClientArguments.push(wSSLClientArgument);

    ClientThreads.push(wThread);
    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>> Client thread has been created\n", _GET_FUNCTION_NAME_);
        }
    }// while (true)


    return ZS_SUCCESS;
}// SSLrun
#endif // __COMMENT__

#endif //ZSSLSERVERSELECT_CPP
