/*
 * Gérard POLO 09/11/2015
 *
*
 *
 *
 */

#define __MAIN__

/**
ZDaemon f


  */



#include <QCoreApplication>

#include <cstdio>
#include <iostream>
#include <stdio.h>
#include <stddef.h>
//#include <zio/zdir.h>

#include "config/zconfig_network.h"
#include "ztoolset/zarray.h"
#include <ztoolset/zerror.h>
//#include <zindexedfile/zmasterfile.h>


#include "zbasenet/zserverepoll.h"

#include "zbasenet/zconsoleepoll.h"

#ifdef __USE_SSL__

//#include "zbasenet/zsslserverselect.h"
//#include "zbasenet/zsslconsole.h"
#endif


#include "ztoolset/zerror.h"
//#include <ztoolset/zmodulestack.h>

using namespace zbs;

#define __USE_CONSOLE__

 /**
 * @brief main daemon for ZMasterFile journaling
 * @param argc
 * @param argv
 * @return
 */

//--------------User defined server routines------------------------------

/*  this function is called when client socket is ready for read :
 *
 *  - thread is awakened
 *  - control is passed to routine
 *  - within user defined routine, first socket instruction must be a socket read (ZSocketSelect::zread)
 *
 *  During ZSocketSelect::zread() and BEFORE effective socket read, ZThread event queue is processed.
 *
 *  - user defined routine return status must be :
 *
 *      . ZS_SUCCESS    : thread will loop to continue receiving wake up signal whenever socket will be ready for read
 *                        (ZThread state is set to ZTHS_Active)
 *                        thread will be sleeping for a ready read signal from main server process
 *                        (ZThread state is set to ZTHS_Dormant)
 *
 *      . ZS_EXIT  : client thread will end normally. Socket will be closed before thread is finished.
 *
 *      . ZS_CANCEL : A cancelRequest has been received by the thread and thread is terminated
 *
 *      . other error status : client thread will be terminated. Socket will be closed before thread is finished.
 *
 *      When thread terminates (even if thread is brutally stopped or killed) ExitRoutines are executed prior to terminate the thread.
 */


 ZStatus serverUserFunction(ZBaseSocket *pSocket)
 {
    while (true) {}

     return ZS_SUCCESS;
 }
/*
 ZStatus SSLserverUserFunction(ZSSLSocketSelect *pSocket)
 {
    while (true) {}

     return ZS_SUCCESS;
 }
*/
/*
 ZStatus SSLserverFunction(ZSSLSocketSelect *pSocket)
 {
     ZSSLClientArgument* wArgument = static_cast<ZSSLClientArgument*>(pArgument);
     return ZS_SUCCESS;
 }
*/

 /*
  *  This routine will be stacked (there could be more than one routine) to be executed successively at thread end.
  *    It follows ZThread ExitRoutinesQueue container format ( see @zbs::threadRoutine_struct )
  *
  *     ZArgList contains ONE unique element pointing to the ZSocketSelect binded to the thread.
  *
  *  At the end of the thread, whatever this even could come from, the queue of routine defined for the thread is executed one after the other.
  *
  *  You need to register this routine BEFORE the server starts using ZServerSelect::registerClientCancellation()
  *
  * This method must comply with ZThread callback routine format :
  *    Status   (*userClientCancelRoutine) (zbs::ZArgList*);
  *
  *     When this method is called, pArgument (a ZArgList pointer set ) contains ONE element : a pointer to current socket.
  *
  */

 ZStatus ClientCancelHandler(zbs::ZArgList* pArgument)
 {
ZStatus wSt;
     ZBaseSocket *pSocket = static_cast<ZBaseSocket*>(pArgument->last());
     ZDataBuffer wMes;
     wMes = "Cancelling";// must send a status here
     fprintf(stdout,"%s>> entering in ClientCancelHandler\n",_GET_FUNCTION_NAME_);

     wSt=pSocket->zbasewrite (wMes);
     fprintf(stdout,"%s>> closing client ZSocket\n",_GET_FUNCTION_NAME_);
     pSocket->zshutdown();

     return wSt;
 }



int main(int argc, char *argv[])
{
//_MODULEINIT_ ;



ZStatus wSt;
int     wPort;

#ifdef __USE_LINUX__
    signal(SIGPIPE, SIG_IGN); // ignore SIGPIPE signal and manage this error at read/write level
#endif

//    setNetVerbose (ZVB_Detailed);
    setVerbose(ZVB_Net | ZVB_Thread | ZVB_NetStats);  // show message for net ops ZThread and collect net performance stats



//#define __BASE_SOCKET__

#ifdef __BASE_SOCKET__

        wPort=ZFileServerPort;
ZServerSelect wServer;

    fprintf(stdout,
            "+-------------------------------------+\n"
            "|           Base socket server        |\n"
            "+-------------------------------------+\n");

    fprintf (stdout,
             "  server pid is <%ld>\n",(long)getpid());

#ifdef __USE_LDAP__
        wSt=wServer.serverSetup(wPort,
                                AF_INET,
                                ZAUT_LDAP,
                                &serverUserFunction,
                                nullptr,
                                &_AUTHENTICATE_,
                                1,
                                10000000);
#else
    wSt=wServer.serverSetup(wPort,              // port number in ascii
                            AF_INET,            // socket is IPV4
                            ZAUT_Base,          // base authentication
                            &serverUserFunction,    // user function to be run for any client thread
                            nullptr,
                            &_AUTHENTICATE_,    // authentication routine is default routine
                            1,                  // max connections number
                            1000000);           // timeout for select
                                                // timeout for read and write operations is default (-1 : no timeout)
#endif
    if (wSt!=ZS_SUCCESS)
                ZException.exit_abort();

//    wServer.registerServerCancellation(SIGUSR1,SIGUSR2,2000000,nullptr,&ClientCancelHandler);

    // register static routine that will be executed when client threads end

    wServer.registerClientCancellation(&ClientCancelHandler);




    wSt=wServer.zstartServer();  // run the server
    if (wSt!=ZS_SUCCESS)
                ZException.exit_abort();
#ifdef __USE_CONSOLE__

//    descString wConsolePort= descString(ZFSConsolePort);
    ZConsole wConsole;

    wConsole.consoleSetup(&wServer,descString(ZFSConsolePort));
    wConsole.zstartConsole();
#endif // __USE_CONSOLE__
    while (!wServer.join())         // waiting for main server thread to terminate
                zsleep (5000000);

    while (!wConsole.join())        // then wait if console thread has not yet ended
                zsleep (5000000);
//    wServer.run_mainProcess();

#else // __BASE__SOCKET__
    wPort=atoi(ZSSLFileServerPort);
ZSSLServerSelect wServer;

        fprintf(stdout,
                "+-------------------------------------+\n"
                "|           SSL  socket server        |\n"
                "+-------------------------------------+\n");

const char* wCertificatePath="/home/gerard/Development/zbasesystem/openssl/Repository/";
const char* wKeyPath="/home/gerard/Development/zbasesystem/openssl/Repository/";
const char* wCertificateFilename="/home/gerard/Development/zbasesystem/openssl/Repository/zbasesystem.crt";
const char* wKeyFilename="/home/gerard/Development/zbasesystem/openssl/Repository/zbasesystem_private.key_pem";
//const char* wCertificateFilename="zbasesystem.cert_pem";
//const char* wKeyFilename="zbasesystem_private.key_pem";


#ifdef __USE_LDAP__
     wSt=wServer.SSLserverSetup(wPort,ZHAT_IPV4,ZAUT_LDAP, &serverFunction,&_AUTHENTICATE_,1);
#else
    wSt=wServer.SSLserverSetup(
                wCertificateFilename,
                wKeyFilename,
                wCertificatePath,
                wKeyPath,
                wPort,
                ZHAT_IPV4,
                ZAUT_Base,
                &SSLserverUserFunction,
                nullptr,
                &ZAuthenticate_baseS<ZSSLSocketSelect>,
                10,
                10000000,
                -1
                -1);
    if (wSt!=ZS_SUCCESS)
                ZException.exit_abort();
    wSt=wServer.zstartServer();
    if (wSt!=ZS_SUCCESS)
                ZException.exit_abort();
#ifdef __USE_CONSOLE__

//    descString wConsolePort= descString(ZFSConsolePort);
    ZSSLConsole wConsole;

    wConsole.consoleSetup(&wServer,descString(ZSSLFSConsolePort));
    wConsole.zstartConsole();
#endif // __USE_CONSOLE__

    while (!wServer.join())         // waiting for main server thread to terminate
                zsleep (5000000);
    while (!wConsole.join())        // then wait if console thread has not yet ended
                zsleep (5000000);
#endif


#endif // else ifdef __BASE_SOCKET__












_RETURN_ (0);


} // main

