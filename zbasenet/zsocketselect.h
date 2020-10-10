#ifndef ZSOCKETSELECT_H
#define ZSOCKETSELECT_H
#include <znet/zbasenet/zsocket.h>

class ZServerSelect;
/**
 * @brief The ZSocketSelect class This socket class is created by the server when a client connection is requested.
 * Usage of this socket class is intended to be done within a ZThread thread.
 * Each read operation is conditionned by a wait() putting the thread in dormant state, waiting a wakeup.
 * Before any read operation, Thread event queue is scanned and events are processed.
 * Then read operation occurs.
 */
class ZSocketSelect : public ZSocket
{
public:
    typedef ZSocket _Base;
    ZSocketSelect() {}
    ZSocketSelect(ZThread *pThread,ZServerSelect* pServer) {Thread=pThread; Server=pServer;}
    virtual ~ZSocketSelect(void) {}

    ZStatus zread(ZDataBuffer& pBuffer);
    ZStatus zclose(void);

    ZThread* Thread=nullptr;

//    ZServerSelect *Server=nullptr;
    void *Server=nullptr;
    utfdescString Username;
}; // ZSocketSelect


#endif // ZSOCKETSELECT_H
