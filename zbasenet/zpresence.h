#ifndef ZPRESENCE_H
#define ZPRESENCE_H


#include "ztoolset/zstatus.h"
#include "ztoolset/utfvaryingstring.h"
#include "zbasenet/zsocket.h"


namespace zbs {
class ZPresence
{
public:
  ZPresence();
  ~ZPresence() {}

  static ZStatus exists(const utf8VaryingString& pHost,const int pPort);

};

} // namespace zbs
#endif // ZPRESENCE_H
