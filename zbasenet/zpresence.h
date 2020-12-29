#ifndef ZPRESENCE_H
#define ZPRESENCE_H

#include <zbasenet/zsocket.h>
#include <ztoolset/zstatus.h>
#include <ztoolset/zutfstrings.h>

class ZPresence
{
public:
  ZPresence();
  ~ZPresence() {}

  static ZStatus exists(const utf8String& pHost,const int pPort);

};

#endif // ZPRESENCE_H
