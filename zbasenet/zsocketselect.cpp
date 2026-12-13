#ifndef ZSOCKETSELECT_CPP
#define ZSOCKETSELECT_CPP

#include "zbasenet/zsocketselect.h"
#include "zbasenet/zserverselect.h"

//==================ZSocketSelect======================
ZSocketSelect::ZSocketSelect() {}

ZStatus
ZSocketSelect::_read(ZDataBuffer &pBuffer)
{
ZStatus wSt;
/* wait until
 *      - a read operation signaled by select is transmitted by server process (then wakeup issued)
 * Or another instruction have be transmitted
 *      - an event has been queued

*/
    if (PerfFlag)
        {
        if (SocketPMS)
            SocketPMS->Timer.start();
        }
    Thread->setDormant();
    if (PerfFlag)
        {
        if (SocketPMS)
          {
            SocketPMS->Timer.end();
            SocketPMS->WaitRead +=SocketPMS->Timer.getDeltaTime();
          }
        }
// before anything, treat any event that may have been queued in ZThread

    wSt= Thread->processEventQueue();

    if (wSt!=ZS_SUCCESS)
                return wSt;

    return _Base::zbaseread(pBuffer);   // then effectively read the socket
}

ZStatus
ZSocketSelect::zclose()
{
    static_cast<ZServerSelect*>(Server)->removeFDSet(Fd);
    return _Base::zclose();
}

#endif // ZSOCKETSELECT_CPP
