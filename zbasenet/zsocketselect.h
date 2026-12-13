#ifndef ZSOCKETSELECT_H
#define ZSOCKETSELECT_H
#include <zbasenet/zbasesocket.h>

class ZServerSelect;
/**
 * @brief The ZSocketSelect class This socket class is created by the server when a ZBASE client connection is requested.
 * This object uses ZBase protocol.
 * Usage of this socket class is intended to be done within a ZThread thread.
 * Each read operation is conditionned by a wait() putting the thread in dormant state, waiting a wakeup.
 * Before any read operation, Thread event queue is scanned and events are processed.
 * Then read operation occurs.
 */
class ZSocketSelect : public ZBaseSocket
{
public:
    typedef ZBaseSocket _Base;
    ZSocketSelect() ;
    ZSocketSelect(ZThread *pThread,ZServerSelect* pServer) {Thread=pThread; Server=pServer;}
    ~ZSocketSelect(void) {}

    /**
     * @brief _read reads according ZBase protocol
     */
    ZStatus _read(ZDataBuffer& pBuffer);
    ZStatus zclose(void);

    ZThread* Thread=nullptr;

//    ZServerSelect *Server=nullptr;
    void *Server=nullptr;
    utf8VaryingString Username;
}; // ZSocketSelect


#endif // ZSOCKETSELECT_H
