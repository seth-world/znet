#ifndef ZCLIENTSOCKET_H
#define ZCLIENTSOCKET_H


#include <zbasenet/zbasesocket.h>

/**
 * @brief The ZClientSocket class this socket is used to simply connect to a remote server without using ZBase protocol
 *    it may use LDAP on top if defined
 *
 */
class ZClientSocket : public ZSocket
{
public:
  typedef ZSocket _Base;
  ZClientSocket();
  ZStatus clientSetup(const utf8String &pAddress,
                      int pPort,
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

  ZStatus clientConnect(utf8String &pUsername, utf8String &pPassword);
  //#ifdef __USE_LDAP__
  ZStatus clientConnectLDAP(utf8String &pDomain, utf8String &pUsername, utf8String &pPassword);
  //#endif // __USE_LDAP__

  utfdescString StringAddress;
};// ZClientSocket



/**
 * @brief The ZBaseClientSocket class this socket is used to connect to a remote ZBase server using ZBase protocol
 *    it may use LDAP on top if defined
 *
 */
class ZBaseClientSocket : public ZBaseSocket
{
public:
  typedef ZBaseSocket _Base;
  ZBaseClientSocket();
  ZStatus clientSetup(utfdescString &pAddress,
      int pPort,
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
  ZStatus clientConnectLDAP(utf8String &pDomain, utf8String &pUsername, utf8String &pPassword);
  //#endif // __USE_LDAP__

  utfdescString StringAddress;
};// ZClientSocket

#endif // ZCLIENTSOCKET_H
