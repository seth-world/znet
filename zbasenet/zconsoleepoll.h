#ifndef ZCONSOLEEPOLL_H
#define ZCONSOLEEPOLL_H

#include "zbasenet/zserverepollabstract.h"
#include "zbasenet/zconsolecommand.h"



namespace zbs
{


/**
 * @brief The ZConsole class
 *
 *  a second auxiliary server (ZSelectServer) referring to main ZSelectServer to which it relates.
 *
 *  This server accepts maximum 1 connection.
 *  It takes most of its parameters from the server to which it relates excepted :
 *
 *  - Port number : console port number : must be given in input
 *  - No user function : User function is coreConsole
 *  - MaxConnection : 1
 *  - userClientCancelRoutine : Console cancel routine
 *
 *  Other parameters are directly taken from 'father' server :
 *
 *  - pFamily
 *  - ZAuthMethod_type
 *  - ZAuth_Functor
 *  - SelectTimeout
 *  - NonBlocking flag if any
 *  - pReadTimeout
 *  - pWriteTimeout
 *
 *
 */

class ZServerEpoll;

class ZConsoleEpoll:public ZServerEpollAbstract
{
public:

    ZConsoleEpoll(ZServerEpollAbstract* pManagedServer)  ;


    ZStatus consoleSetup(int pConsolePort);

/** @brief doConsole console client counterpart code executing remote console client commands */
    static ZStatus doConsole(ZConsoleEpoll* pConsole,ZBaseSocket* pSocket,ZArgList* pArgList);

    ZStatus cancelConsole(ZConsoleEpoll *pConsole, ZBaseSocket*pSocket);

    ZStatus zstartConsole (void);

    static ZStatus runCoreConsole(ZConsoleEpoll* wConsole);

    static ZStatus runConsoleThread(ZArgList *pArgList);

    static ZStatus runConsoleClientThread(ZArgList *pArgList);

    ZStatus handleNewConsoleConnection(void);

    static ZStatus sendClientDesc(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket,const long pClientRank);
    static ZStatus sendClientPMS(ZConsoleEpoll* pConsole,ZBaseSocket*pSocket,const long pClientRank);

    ZServerEpollAbstract* ManagedServer;

//    ZConsole_Functor  ConsoleRoutine;

};
//#include <ztoolset/zexceptionmin.h>

template <class _SocketType>
ZStatus
writeException(ZExceptionBase &pException,_SocketType* pSocket)
{
ZNetException wNetException;
ZDataBuffer wReturn;
ZConsoleHeader_type wZCH=ZCHD_Exception;
    wNetException.fromZException(pException);
//    if (__ZNETVERBOSE__)
//            pException.printLastUserMessage(stderr);
//    ZException.removeLast();
    wReturn.setData(&wZCH,sizeof(ZConsoleHeader_type));
    wNetException._exportURF(wReturn);
//    wReturn.appendData(&wNetException,sizeof(wNetException));
    return pSocket->zbasewrite(wReturn);
}//writeException

ZStatus runConsoleClientThread(ZArgList *pArgList);



} // namespace zbs
#endif // ZCONSOLEEPOLL_H
