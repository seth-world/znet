#ifndef ZMAINSERVER_H
#define ZMAINSERVER_H

#include "znetcommon.h"

#include "ztoolset/zstatus.h"
#include "zthread/zthread.h"
#include "zserverepollabstract.h"
#include "zserverepoll.h"
#include "zconsoleepoll.h"

namespace zbs {


/**
 * clientCancelCallback  is a static function of method that takes as argument a ZArgList with one element.
 *  ZArgList[0] will contain a pointer to the client socket.
 */
typedef ZStatus   (*clientCancelCallback) (zbs::ZArgList*);
typedef ZStatus   (*serverCancelCallback) (void);
typedef ZStatus (*ZRunThread) (ZArgList*);

//class ZServerEpoll;
//class ZConsoleEpoll;
#ifdef __TEMPLATE__
template <class _ClientSocketType,class _ServerSocketType>
class ZMainServer
#else
class ZMainServer
#endif
{
public:
    ZMainServer();
    ~ZMainServer();

    ZStatus serverSetup(
        int pPort,
        int pFamily,
        ZRunThread pRunThreadFunction,                              /* excecuted inside client loop */
        clientCancelCallback pClientCancelRoutine,
        const int pMaxConnections=SOMAXCONN,
        const int pEpollTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__,,
        const bool pNonBlocking=false,
        const int pReadTimeout= __SERVERREADTIMEOUT_MILLISECONDS__,
        const int pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__);



    ZServerEpoll* _Main=nullptr;
    ZConsoleEpoll* _Console=nullptr;
};



ZStatus
ZMainServer::serverSetup(
    int pPort,
    int pFamily,
    ZRunThread pRunThreadFunction,                              /* excecuted inside client loop */
    clientCancelCallback pClientCancelRoutine,
    const int pMaxConnections=SOMAXCONN,
    const int pEpollTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__,,
    const bool pNonBlocking=false,
    const int pReadTimeout= __SERVERREADTIMEOUT_MILLISECONDS__,
    const int pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__)
{

    return _Main->ZServerEpollAbstract::serverSetup(pPort,pFamily,pRunThreadFunction,pClientCancelRoutine,pMaxConnections,pEpollTimeout,pNonBlocking,pReadTimeout,pWriteTimeout);
}







} // namespace zbs

#endif // ZMAINSERVER_H
