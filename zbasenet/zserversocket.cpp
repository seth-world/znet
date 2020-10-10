#ifndef ZSERVERSOCKET_CPP
#define ZSERVERSOCKET_CPP

#include <znet/zbasenet/zserversocket.h>

ZStatus
ZServerSocket::zlisten (int pMaxConnect)
    {
    int wMaxConnectionQueue=SOMAXCONN, wRet=0;
    if (pMaxConnect>0)
            wMaxConnectionQueue = pMaxConnect;
    if ((wRet=listen(Fd , wMaxConnectionQueue))<0)
        {
        ZException.getErrno(-1,
                             _GET_FUNCTION_NAME_,
                             ZS_SOCKLISTEN,
                             Severity_Error,
                             "Error while server is listening");
        return ZS_SOCKLISTEN;
        }
    return ZS_SUCCESS;
}


#endif //ZSERVERSOCKET_CPP
