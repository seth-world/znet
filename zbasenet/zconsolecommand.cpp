#ifndef ZCONSOLECOMMAND_CPP
#define ZCONSOLECOMMAND_CPP

#include <cstring>
#include <ztoolset/zutfstrings.h>
#include <zbasenet/zconsolecommand.h>
const char *
decode_ZCMD(ZConsoleCommand_type pZTSG)
{
    switch (pZTSG)
    {

    case ZCMD_listClients:
        return "ZCMD_listClients";
    case ZCMD_cancelClient:
        return "ZCMD_cancelClient";
    case ZCMD_setClientSleep:
        return "ZCMD_setClientSleep";
    case ZCMD_setClientExecute:
        return "ZCMD_setClientExecute";
    case ZCMD_sendServerPMS:
        return "ZCMD_sendServerPMS";
    case ZCMD_sendAllPMS:
        return "ZCMD_sendAllPMS";
    case ZCMD_sendClientPMS:
        return "ZCMD_sendClientPMS";
    case ZCMD_sendConsoleClientPMS:
        return "ZCMD_sendConsoleClientPMS";
    case ZCMD_sendConsoleServerPMS:
        return "ZCMD_sendConsoleServerPMS";
    case ZCMD_exitConsole:
        return "ZCMD_exitConsole";
    case ZCMD_shutdown:
        return "ZCMD_shutdown";

    default:
        return "Unknown console command";
    }
}// decodeZCM


int32_t encode_ZCMD(char *pString)
{
 int   State = ZCMD_Nothing;
    if (pString==nullptr)
                {
                    return State;
                }
    if (strlen(pString)==0)
                {
                    return State;
                }
utfdescString wBuf;
    wBuf.clear();
    wBuf = pString;
    wBuf.toUpper();
    if (wBuf=="ZCMD_NOTHING")
            {
                return State;
            }

//============= Console signals===================================


    if (wBuf.contains((const utf8_t*)"ZCMD_LISTCLIENTS"))
                     State |= ZCMD_listClients;
    if (wBuf.contains((const utf8_t*)"ZCMD_CANCELCLIENT"))
                     State |= ZCMD_cancelClient;
    if (wBuf.contains((const utf8_t*)"ZCMD_SETCLIENTSLEEP"))
                     State |= ZCMD_setClientSleep;
    if (wBuf.contains((const utf8_t*)"ZCMD_SETCLIENTEXECUTE"))
                     State |= ZCMD_setClientExecute;
    if (wBuf.contains((const utf8_t*)"ZCMD_SENDSERVERPMS"))
                     State |= ZCMD_sendServerPMS;
    if (wBuf.contains((const utf8_t*)"ZCMD_SENDALLPMS"))
                     State |= ZCMD_sendAllPMS;
    if (wBuf.contains((const utf8_t*)"ZCMD_SENDCLIENTPMS"))
                     State |= ZCMD_sendClientPMS;
    return State;

}// encode_ZCMD




#endif // ZCONSOLECOMMAND_CPP
