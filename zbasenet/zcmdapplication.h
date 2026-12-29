#ifndef ZCMDAPPLICATION_H
#define ZCMDAPPLICATION_H

#include "zserverepoll.h"

ZStatus processZCMDApplication(ZCMDBase pZCMD,ZConsoleEpoll *pConsole, ZBaseSocket* pSocket, ZArgList *pArgList);

#endif // ZCMDAPPLICATION_H
