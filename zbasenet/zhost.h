#ifndef ZHOST_H
#define ZHOST_H

#include <ztoolset/zarray.h>
#include <ztoolset/utfvaryingstring.h>

#include <netdb.h>
extern int h_errno;

class ZHostAddress
{
public:
    ZHostAddress() {}
    ZHostAddress(const ZHostAddress& pIn) {_copyFrom(pIn);}

  ZHostAddress&   _copyFrom(const ZHostAddress& pIn)
    {
      IP4Address=pIn.IP4Address;
      IP6Address=pIn.IP6Address;
      NetAdapter=pIn.NetAdapter;
      return *this;
    }
   ZHostAddress&   operator=(const ZHostAddress& pIn) {return _copyFrom(pIn);}
/*
  utf8FixedString<INET_ADDRSTRLEN+1> IP4Address;
  utf8FixedString<INET6_ADDRSTRLEN+1> IP6Address;
*/
  utf8VaryingString IP4Address;
  utf8VaryingString IP6Address;
  utf8VaryingString NetAdapter;
};

class ZHost : public utf8VaryingString
{
public:
  ZHost();
  ZHost(const utf8VaryingString& pIn) {_copyFrom(pIn);}
  ZHost(const ZHost& pIn) {_copyFrom(pIn);}
  ZHost(const ZHost&& pIn) {_copyFrom(pIn);}

  ZHost& operator = (const ZHost& pIn) {_copyFrom(pIn); return *this;}
  ZHost& operator = (const ZHost&& pIn) {_copyFrom(pIn); return *this;}

  using utf8VaryingString::operator=;
  using utf8VaryingString::operator+=;

  bool isLocalHost();
  bool isIpAddress();

  static ZHost getCurrentHostName();
  static utf8VaryingString getCurrentHostAddress();

  static zbs::ZArray<ZHostAddress> getHostAddresses();

  static ZArray<utf8VaryingString> getHostList();
  bool ping ();

private:
  struct addrinfo wAddrInfo_param;
  struct addrinfo* wAddrinfo_chain, *wAddrinfo_current;
};


#endif // ZHOST_H
