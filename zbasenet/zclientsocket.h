#ifndef ZCLIENTSOCKET_H
#define ZCLIENTSOCKET_H

#include "zbasesocket.h"

using namespace zbs;

namespace zbs {

/**
 * @brief The ZClientSocket class this socket is used to simply connect to a remote server without using ZBase protocol
 *    it may use LDAP on top if defined
 *
 */
class ZClientSocket : public ZSocket
{
public:

  ZClientSocket();
  ZStatus clientSetup(const utf8VaryingString &pAddress,
                      int pPort,
                      int pFamily=AF_INET,
                      bool pNonBlocking=false,
                      const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                      const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);



  ZStatus clientConnect(const utf8VaryingString &pUsername,const utf8VaryingString &pPassword, ZaiErrors* pErrorLog);
  ZStatus clientConnectNoAuthentication();
  //#ifdef __USE_LDAP__
  ZStatus clientConnectLDAP(const utf8VaryingString &pDomain, const  utf8VaryingString &pUsername, const utf8VaryingString &pPassword, ZaiErrors *pErrorLog);
  //#endif // __USE_LDAP__

};// ZClientSocket



/**
 * @brief The ZBaseClientSocket class this socket is used to connect to a remote ZBase server using ZBase protocol
 *    it may use LDAP on top if defined
 *
 */
class ZBaseClientSocket : public ZBaseSocket
{
public:

  ZBaseClientSocket();
  ZStatus clientSetup(const utf8VaryingString &pAddress,
                      int pPort,
                      int pFamily=AF_INET,
                      bool pBlocking=false,
                      const long pReadTimeout=__CLIENTREADTIMEOUT_MILLISECONDS__,
                      const long pWriteTimeout=__CLIENTWRITETIMEOUT_MILLISECONDS__);

  ZStatus clientConnect(const utf8VaryingString &pUsername, const utf8VaryingString &pPassword, ZaiErrors *pErrorLog);
  ZStatus clientConnectNoAuthentication();

  ZStatus clientConnectLDAP(const utf8VaryingString &pDomain,const utf8VaryingString &pUsername, const utf8VaryingString &pPassword);


  utf8VaryingString StringAddress;
};// ZClientSocket

} // namespace zbs

#endif // ZCLIENTSOCKET_H
