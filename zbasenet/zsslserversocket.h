#ifndef ZSSLSERVERSOCKET_H
#define ZSSLSERVERSOCKET_H

#include <znet/zbasenet/zserversocket.h>
#include <znet/zbasenet/zsslabstract.h>
#include <znet/zbasenet/zsslsocketselect.h>

/**
 * @brief The ZSSLServerSocket class
 * This socket is the main SSL server socket with which server scans the net and accepts connections thru SSL protocol
 */
class ZSSLServerSocket : public ZSSLAbstract, protected ZServerSocket
{
 public:

   ZSSLServerSocket() {}
   ~ZSSLServerSocket() {if (isActive()) zclose();}
   ZStatus createServerContext(void) { return ZSSLAbstract::createServerContext(); }


   ZStatus zlisten(int pMaxConnections) {return ZServerSocket::zlisten(pMaxConnections);}
   ZSSLSocketSelect* zaccept(void);

   ZStatus zclose(void) {ZSSLAbstract::cleanup_openssl();return ZServerSocket::zclose();}
   ZStatus zshutdown(void) {ZSSLAbstract::cleanup_openssl();return ZServerSocket::zshutdown(); }

};

#endif // ZSSLSERVERSOCKET_H
