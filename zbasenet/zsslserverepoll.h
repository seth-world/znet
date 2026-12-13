#ifndef ZSSLSERVEREPOLL_H
#define ZSLLSERVEREPOLL_H

#include <sys/epoll.h>

#include "config/zconfig_network.h"

#include "znetcommon.h"
#include "zsslserversocket.h"
#include "znetauthenticate.h"
//#include "zbasenet/zserverselectabstract.h"


#include "zclientsocket.h"

#include "ztoolset/utfvaryingstring.h"

/*
class ZClientArgument;

typedef ZStatus (*ZAuth_Functor) (ZSocket* pSocket);
typedef ZStatus (*ZClient_Functor)(ZClientArgument*);
*/
#ifdef __COMMENT__
#ifndef __ZCLIENTARGUMENT__
#define __ZCLIENTARGUMENT__
struct ZClientArgument{
    ZClientArgument(ZBaseClientSocket* pSocket,ZApplicationClient_Functor pFunction, ZAuthenticate_Functor pAuthenticate,const ZAuthMethod_type pAuthType=ZAUT_Base)
    {
        AuthType= pAuthType;
        Socket=pSocket;
        ClientFunction=pFunction,
        Authenticate=pAuthenticate;  // must be nullptr unless a Specific authentication routine (ZAUT_Specific)
    }
    ZAuthMethod_type    AuthType;       //!< Authentication type
    ZBaseClientSocket*  Socket;         //!< Client socket
    ZAuthenticate_Functor       Authenticate;   //!< Authentication function : will be replaced by ZAuthentication_type
    ZApplicationClient_Functor     ClientFunction; //!< Client processing function
    ZStatus             Status;         //!< returned status from Authenticate and Function
}; // ZClientArgument

typedef void    (*userClientCancelRoutine) (ZSocket* pSocket);
typedef void    (*userServerCancelRoutine) (void);

#endif // __ZCLIENTARGUMENT__
#endif // __COMMENT__




#define __MAX_EVENT_QUEUE_LENGTH__ 64

namespace zbs {

class ZSSLServerEpoll : protected ZSSLServerSocket
{
public:
    typedef ZServerSocket _Base;

    ZSSLServerEpoll(void):ZSSLServerSocket() {}
    ~ZSSLServerEpoll(void) {_Base::zshutdown();}

    ZStatus serverSetup(int                 pPort,
                        ZHostAddressType    pZHAT,
                        ZAuthMethod_type    pAuthType,
                        ZApplicationClient_Functor     pFunction,
                        ZAuthenticate_Functor       pAuthenticate,
                        const int           pMaxConnections = -1,
                        const int           pReadTimeout = __SERVERREADTIMEOUT_MILLISECONDS__,
                        const int           pWriteTimeout = __SERVERWRITETIMEOUT_MILLISECONDS__);

    //    listen(void);
    ZStatus run(const int pMaxConnections=-1, const int pEventQueueLength=__MAX_EVENT_QUEUE_LENGTH__);
    static void* runThread(void *pClientArgument);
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


protected:
    ZAuthMethod_type            AuthType=ZAUT_Nothing ; //!< Authentication type : will define what authentication routine will be called
    ZAuthenticate_Functor               Authenticate=nullptr;   //!< nullptr in most of the cases.Specific authentication routine address. Must give ZS_SUCCESS if ok or ZS_AUTHINV if not

    ZArray<ZThread*>            ClientThreads;
    long                        MaxConnections=1; //!< maximum number of clients accepted by server. defaulted to 1
    ZApplicationClient_Functor  Function=nullptr;       //!< client routine (set to client argument)
    ZArray<void*>               ClientSockets;  //!< contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type

    ZThread_Id                  ServerPid;
    unsigned long               Timeout;
    long                        ClientToCancel=-1; //!< in case of cancellation request, client rank to be cancelled
    int                         ServerCancelSignal=-1;
    int                         ClientCancelSignal=-1;

    clientCancelCallback     ClientCancelRoutine=nullptr;
    serverCancelCallback     ServerCancelRoutine=nullptr;
};// ZSSLServerEpoll



class ZServerEpoll;
extern ZServerEpoll* ActiveServer ;

extern ZSSLServerEpoll* ActiveSSLServer;



void serverCancellationHandler(int pSignal);
void clientCancellationHandler(int pSignal);


} // namespace zbs

/*
 * For cancelling clients' threads we cannot use pthread_cancel, as it refers to SIGCANCEL and should be common to both server and clients threads/process
 * So we must differienciate in trapping two kinds of signals : one for server object, the other one for clients threads
 */

#define     __SIG_CANCELSERVER__    SIGUSR1
#define     __SIG_CANCELCLIENT__    SIGUSR2
#define     __SIG_ABORT__           SIGINT

#define     __TIMEOUT_DEFAULT__     5



#endif // ZSERVEREPOLL_H
