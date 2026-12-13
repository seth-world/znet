#include "zmainserver.h"

#include "zconsoleepoll.h"
#include "zserverepoll.h"

ZMainServer::ZMainServer()
{
    _Main = new ZServerEpoll;
    _Console = new ZConsoleEpoll(_Main);
}
ZMainServer::~ZMainServer()
{
    if (_Main)
        delete _Main;
    if (_Console)
        delete _Console;
}
