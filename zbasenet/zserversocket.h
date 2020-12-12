#ifndef ZSERVERSOCKET_H
#define ZSERVERSOCKET_H

#include <znet/zbasenet/zsocketselect.h>
#include <sys/socket.h>
#include <netdb.h>

/**
 * @brief The ZServerSocket class
 * This socket is the main  ZBASE server socket with which server reads the net and accepts connections.
 * This object uses ZBase protocol.
 */
class ZServerSocket : public ZBaseSocket
{
public:
    typedef ZSocket _Base;
    ZServerSocket() {}
    ZServerSocket(ZThread *pThread) {Thread=pThread;}
    ~ZServerSocket(void) {}

    ZStatus zlisten (int pMaxConnect=-1);

    template <class _ClientSocketType>
    _ClientSocketType* zacceptTemplate(void);

    ZSocketSelect* zaccept(void) {return zacceptTemplate<ZSocketSelect>();}

//    ZStatus zread(ZDataBuffer& pBuffer);

ZThread* Thread=nullptr;

}; // ZServerSocket

template<class _ClientSocketType>
_ClientSocketType *ZServerSocket::zacceptTemplate(void)
{
_ClientSocketType*wClientSocket=new _ClientSocketType;
wClientSocket->AddressLen= sizeof(wClientSocket->AddressBulk);  

wClientSocket->Fd = accept(this->Fd, (struct sockaddr *)&wClientSocket->AddressBulk, (socklen_t*)&wClientSocket->AddressLen);
//                  ------
if (wClientSocket->Fd == SOCKET_ERROR)
        {
        delete wClientSocket;
        ZException.getErrno(-1,
                            _GET_FUNCTION_NAME_,
                            ZS_SOCKACCEPT,
                            Severity_Error,
                            "Error while accepting new connection");
        if (__ZNETVERBOSE__)
                ZException.printLastUserMessage(stderr);
        return nullptr;
        }
    wClientSocket->Family = wClientSocket->AddressIPV6->sin6_family ;
    wClientSocket->Port = wClientSocket->AddressIPV6->sin6_port ;
utfdescString wAddress;
    wAddress = inet_ntop(wClientSocket->Family,&wClientSocket->AddressBulk,(char*)wAddress.toCChar(),cst_desclen);

    if (__ZNETVERBOSE__)
        {

        fprintf (stdout,"%s>> Server is accepting a new connection from host <%s>\n",
                 _GET_FUNCTION_NAME_,
                 wAddress.content
                 );
        } // __ZNETVERBOSE__

return wClientSocket;
}


#endif // ZSERVERSOCKET_H
