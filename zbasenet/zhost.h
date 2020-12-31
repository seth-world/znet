#ifndef ZHOST_H
#define ZHOST_H

#include <ztoolset/zarray.h>
#include <ztoolset/zutfstrings.h>

#include <netdb.h>
extern int h_errno;

struct ZHostAddress
{
  utf8FixedString<INET_ADDRSTRLEN+1> IP4Address;
  utf8FixedString<INET6_ADDRSTRLEN+1> IP6Address;
  utfcodeString NetAdapter;
};

class ZHost : public utf8String
{
public:
  ZHost();
  ZHost(const utf8String& pIn) {_copyFrom(pIn);}
  ZHost(const ZHost& pIn) {_copyFrom(pIn);}
  ZHost(const ZHost&& pIn) {_copyFrom(pIn);}

  ZHost& operator = (const ZHost& pIn) {_copyFrom(pIn); return *this;}
  ZHost& operator = (const ZHost&& pIn) {_copyFrom(pIn); return *this;}

  bool isLocalHost();
  bool isIpAddress();

  static zbs::ZArray<ZHostAddress> getHostAddresses();

  static ZArray<utf8String> getHostList();
  bool ping ();

private:
  struct addrinfo wAddrInfo_param;
  struct addrinfo* wAddrinfo_chain, *wAddrinfo_current;
};


#endif // ZHOST_H
