#ifndef ZNETCOMMON_CPP
#define ZNETCOMMON_CPP

#include <zbasenet/znetcommon.h>

#include <ztoolset/zerror.h>
#include <ztoolset/zexceptionmin.h>
#include <errno.h>
#include <zbasenet/zsocket.h>

using namespace zbs;

#if ! defined(__sun)
 #define _BSD_SOURCE     /* Get getpass() declaration from <unistd.h> */
#ifndef _XOPEN_SOURCE
 #define _XOPEN_SOURCE   /* Get crypt() declaration from <unistd.h> */
#endif
#endif


#include <openssl/md5.h>

#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <shadow.h>





utf8VaryingString
ZProtocol::decode (void)
{
    utf8VaryingString wReturn;
    if (Protocol==ZP_Nothing)
        return "ZP_Nothing";

    if ((Protocol&ZP_Base)==ZP_Base)
    {
        wReturn.addConditionalOR( "ZP_Base");
    }
    if (Protocol&ZP_RPC)
    {
        wReturn.addConditionalOR( "ZP_RPC");
    }
    if (Protocol&ZP_Corba)
    {
        wReturn.addConditionalOR( "ZP_Corba");
    }
    if (Protocol&ZP_DBus)
    {
        wReturn.addConditionalOR( "ZP_DBus");
    }
    if (Protocol&ZP_RPC)
    {
        wReturn.addConditionalOR( "ZP_RPC");
    }
    if (Protocol&ZP_XMLRPC)
    {
        wReturn.addConditionalOR( "ZP_XMLRPC");
    }
    if (Protocol&ZP_SSLV5)
    {
        wReturn.addConditionalOR( "ZP_SSLV5");
    }
    if (Protocol&ZP_B64)
    {
        wReturn.addConditionalOR( "ZP_B64");
    }
    if (wReturn.isEmpty())
    {
        return "Unknown ZJProtocol";
    }
    return wReturn;

}// decode

ZProtocol
ZProtocol::encode (const utf8VaryingString& pString)
{

    Protocol = ZP_Nothing;
    if (pString.isEmpty()) {
        return *this;
    }
    utf8VaryingString wString = pString;

    wString.Trim();
    if (wString.compareCase((const utf8_t*)"ZJS_NOTHING")==0)
    {
        return *this;
    }
    if (wString.hasTokenCase((utf8_t*)"ZP_Base"))
        Protocol |= ZP_Base;
    if (wString.hasTokenCase((utf8_t*)"ZP_RPC"))
        Protocol |= ZP_RPC;
    if (wString.hasTokenCase((utf8_t*)"ZP_Corba"))
        Protocol |= ZP_Corba;
    if (wString.hasTokenCase((utf8_t*)"ZP_DBus"))
        Protocol |= ZP_DBus;
    if (wString.hasTokenCase((utf8_t*)"ZP_XML-RPC"))
        Protocol |= ZP_XMLRPC;
    if (wString.hasTokenCase((utf8_t*)"ZP_SSLV5"))
        Protocol |= ZP_SSLV5;
    if (wString.hasTokenCase((utf8_t*)"ZP_B64"))
        Protocol |= ZP_B64;

    return *this;

}// encode







const char*
ZHAT::decode (void)
{
  Buf.clear();
  if (Type==ZHAT_Nothing)
    return "ZHAT_Nothing";

  if (Type&ZHAT_IPV6)
  {
    if (!Buf.isEmpty())
      Buf += "|" ;
    Buf += "ZHAT_IPV6";
  }
  if (Type&ZHAT_IPV4)
  {
    if (!Buf.isEmpty())
      Buf += "|" ;
    Buf += "ZHAT_IPV4";
  }
  if (Type&ZHAT_Default)
  {
    if (!Buf.isEmpty())
      Buf += "|" ;
    Buf += "ZHAT_Default";
  }

  if (Buf.isEmpty())
  {
    return "Unknown ZJState";
  }
  return Buf.toCChar();

}// decode
ZHAT &
ZHAT::encode (const utf8_t *pString)
{
  Type = ZHAT_Nothing;
  if (pString==nullptr)
  {
    return *this;
  }
  if (utfStrlen<utf8_t>(pString)==0)
  {
    return *this;
  }
  utf8VaryingString wBuf;
  wBuf.clear();
  wBuf = pString;
  wBuf.toUpper();
  if (wBuf=="ZHAT_NOTHING")
  {
    return *this;
  }
  if (Buf.contains((utf8_t*)"ZHAT_IPV4"))
    Type |= ZHAT_IPV4;
  if (Buf.contains((utf8_t*)"ZHAT_IPV6"))
    Type |= ZHAT_IPV6;
  if (Buf.contains((utf8_t*)"ZHAT_Default"))
    Type |= ZHAT_Default;

  return *this;

}// encode


#endif // ZNETCOMMON_CPP
