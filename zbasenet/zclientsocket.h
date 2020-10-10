#ifndef ZCLIENTSOCKET_H
#define ZCLIENTSOCKET_H


#include <zbasenet/zsocket.h>

/**
 * @brief The ZClientSocket class this socket is used to connect to a remote server
 */
class ZClientSocket : public ZSocket
{
public:
    typedef ZSocket _Base;

    ZStatus clientSetup(utfdescString &pAddress,
                        utfdescString& pPort,
                        int pFamily=AF_INET,
                        bool pBlocking=false,
                        const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                        const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);


    ZStatus clientSetup(const utf8_t*pAddress,
                        const utf8_t*pPort,
                        int pFamily=AF_INET,
                        bool pBlocking=false,
                        const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                        const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__)
    {
        utfdescString wAddress;
        wAddress= pAddress ;
        utfdescString wPort ;
        wPort = pPort;
        return clientSetup(pAddress,pPort,pFamily,pBlocking,pReadTimeout,pWriteTimeout);
    }

    ZStatus clientConnect(ZDataBuffer &pUsername, ZDataBuffer &pPassword);
//#ifdef __USE_LDAP__
    ZStatus clientConnectLDAP(ZDataBuffer &pDomain, ZDataBuffer &pUsername, ZDataBuffer &pPassword);
//#endif // __USE_LDAP__

    utfdescString StringAddress;
};// ZClientSocket

#endif // ZCLIENTSOCKET_H
