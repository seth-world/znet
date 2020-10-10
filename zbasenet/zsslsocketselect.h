#ifndef ZSSLSOCKETSELECT_H
#define ZSSLSOCKETSELECT_H

#include <znet/zbasenet/zsslbase.h>
#include <znet/zbasenet/zsocketselect.h>


/**
 * @brief The ZSSLSocketSelect class
 * This socket is created and used by a SSLServerSelect to initiate and manage the SSL connection with a remote client endpoint
 * Usage of this socket class is intended to be done within a ZThread thread.
 * Each read operation is conditionned by a wait() putting the thread in dormant state, waiting a wakeup.
 * Before any read operation, Thread event queue is scanned and events are processed.
 * Then read operation occurs.
 */
class ZSSLSocketSelect : public ZSSLBase, public ZSocketSelect
{
public:
    typedef ZSSLBase _Base;
    ZSSLSocketSelect() {}
    ZSSLSocketSelect(ZThread *pThread) {Thread=pThread;}
    virtual ~ZSSLSocketSelect() {}

    ZStatus zread (ZDataBuffer& pBuffer);
    ZStatus zwrite (ZDataBuffer& pBuffer) {return ZSSLBase::zwrite(pBuffer);}
    ZStatus zclose()
        {
        cleanup_openssl();
        return ZSocketSelect::zclose();
        }
    ZStatus zshutdown()
        {
        cleanup_openssl();
        return ZSocketSelect::zshutdown();
        }

    void * Server=nullptr;
    utfdescString Username;
    utfdescString HostAddress;
};
#endif // ZSSLSOCKETSELECT_H
