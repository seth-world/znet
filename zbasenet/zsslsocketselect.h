#ifndef ZSSLSOCKETSELECT_H
#define ZSSLSOCKETSELECT_H

#include <zbasenet/zsslabstract.h>
#include <zbasenet/zsocketselect.h>


/**
 * @brief The ZSSLSocketSelect class
 * This socket is created and used by a SSLServerSelect to initiate and manage the SSL connection with a remote client endpoint
 * Usage of this socket class is intended to be done within a ZThread thread.
 * Each read operation is conditionned by a wait() putting the thread in dormant state, waiting a wakeup.
 * Before any read operation, Thread event queue is scanned and events are processed.
 * Then read operation occurs.
 */
class ZSSLSocketSelect : public ZSSLAbstract, public ZSocketSelect
{
public:
    typedef ZSSLAbstract _Base;
    ZSSLSocketSelect() {}
    ZSSLSocketSelect(ZThread *pThread) {Thread=pThread;}
    virtual ~ZSSLSocketSelect() {}
/**
 * @brief zbaseread() Process thread events queue then reads the socket according ZBase protocol(*)
 * and returns a ZDataBuffer containing the read content.
 * NB(*): each socket read or write is prefixed with a ssize_t with the length of the data content.
 * @param[out] pBuffer data read from socket : leading size is omitted in result.
 * @return a ZStatus set to ZS_SUCCESS if OK or ZS_READERROR in case of IO error (ZException is positionned)
 */
    ZStatus zbaseread (ZDataBuffer& pBuffer);
/**
 * @brief zbasewrite() writes a ZDataBuffer content to a socket according ZBase protocol :
 * first data size is sent  (ssize_t)
 * then ZDataBuffer full content
 * Data is always prefixed with size of following data
 * @param pBuffer
 * @return  a ZStatus set to ZS_SUCCESS if OK or ZS_WRITEERROR in case of IO error or if size written does not match size to write
 */
    ZStatus zbasewrite (ZDataBuffer& pBuffer) {return ZSSLAbstract::zbasewrite(pBuffer);}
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
    utf8VaryingString Username;
    utf8VaryingString HostAddress;
};
#endif // ZSSLSOCKETSELECT_H
