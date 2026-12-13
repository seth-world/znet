#include "zbasenet/zpresence.h"

using namespace zbs;

ZPresence::ZPresence()
{
}

ZStatus ZPresence::exists(const utf8VaryingString& pHost,const int pPort)
{
  ZSocket wSocket;

  return wSocket.zsetup(pHost,pPort,AF_UNSPEC,false,3000,3000);
}
