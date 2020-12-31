#ifndef ZSSLSOCKETSELECT_CPP
#define ZSSLSOCKETSELECT_CPP

#include "zsslsocketselect.h"


ZStatus
ZSSLSocketSelect::zbaseread(ZDataBuffer &pBuffer)
{
ZStatus wSt;
/* wait until
 *      - a read operation signaled by select is transmitted by server process (then wakeup issued)
 * Or another instruction have be transmitted
 *      - an event has been queued

*/
    if (PerfFlag)
            {
            Socket->SocketPMS->Timer.start();
            }
    Thread->setDormant();
    if (PerfFlag)
            {
            Socket->SocketPMS->Timer.end();
            Socket->SocketPMS->WaitRead +=Socket->SocketPMS->Timer.getDeltaTime();
            }

// before anything, treat any event that may have been queued in ZThread

    wSt= Thread->processEventQueue();

    if (wSt!=ZS_SUCCESS)
                return wSt;

    return ZSSLAbstract::zbaseread(pBuffer);   // then effectively read the socket
}//ZSSLread




#endif // ZSSLSOCKETSELECT_CPP
