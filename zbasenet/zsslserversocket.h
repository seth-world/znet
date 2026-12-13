#ifndef ZSSLSERVERSOCKET_H
#define ZSSLSERVERSOCKET_H

#include <zbasenet/zserversocket.h>
#include <zbasenet/zsslabstract.h>
#include <zbasenet/zsslsocketselect.h>

/**
 * @brief The ZSSLServerSocket class
 * This socket is the main SSL server socket with which server scans the net and accepts connections thru SSL protocol
 */
class ZSSLServerSocket : public ZSSLAbstract, protected ZServerSocket
{
 public:

   ZSSLServerSocket() {}
   ~ZSSLServerSocket() {if (isActive()) zshutdown();}
   ZStatus createServerContext(void) { return ZSSLAbstract::createServerContext(); }


   ZStatus zlisten(int pMaxConnections) {return ZServerSocket::zlisten(pMaxConnections);}
   ZSSLSocketSelect* zaccept(void);

   ZStatus zclose(ZaiErrors* pErrorLog) {ZSSLAbstract::cleanup_openssl();return ZServerSocket::zclose(pErrorLog);}
   ZStatus zshutdown(void) {ZSSLAbstract::cleanup_openssl();return ZServerSocket::zshutdown(); }

};

#endif // ZSSLSERVERSOCKET_H
