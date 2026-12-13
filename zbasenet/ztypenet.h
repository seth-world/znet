#ifndef ZTYPENET_H
#define ZTYPENET_H

#include "ztoolset/ztypetype.h"

/** @brief ZTypeNet  Extension of ZType_type for Net operations
 *
 */

enum ZTypeNet : ZTypeBase
{
    ZType_NetBase       =  ZType_AppClassBase + 0x0010000,
    ZType_CAuthId       =  ZType_AppClassBase + 0x0010001,
    ZType_CAuthorization=  ZType_AppClassBase + 0x0010002,
    ZType_CSocketPMS    =  ZType_AppClassBase + 0x0010003,
    ZType_CServerPMS    =  ZType_AppClassBase + 0x0010004,
    ZType_CClientDesc   =  ZType_AppClassBase + 0x0010005,

    ZType_ZNETEXCEPT    =  ZType_AppClassBase + 0x0010100,

};



#endif // ZTYPENET_H
