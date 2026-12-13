#ifndef ZNETSERVER_H
#define ZNETSERVER_H


#include <zbasenet/zhost.h>


class zxmlElement;
class ZaiErrors;

class ZNetServer
{
public:
  ZNetServer() = default;
  ZNetServer(const ZNetServer &pIn) { _copyFrom(pIn); }

  ZNetServer(const ZNetServer &&pIn) { _copyFrom(pIn); }

  ZNetServer &_copyFrom(const ZNetServer &pIn)
  {
    Port = pIn.Port;
    Host = pIn.Host;
  }
  void clear()
  {
    Port=0;
    Host.clear();
  }
  int   Port = 0;
  ZHost Host;

  utf8VaryingString toXml(int pLevel);
  /** @brief fromXml() loads current object with Xml */
  int fromXml(zxmlElement *pRootElement, ZaiErrors *pErrorLog);
};


#endif // ZNETSERVER_H
