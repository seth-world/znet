#ifndef ZCONSOLECOMMAND_CPP
#define ZCONSOLECOMMAND_CPP

#include <cstring>

#include <zbasenet/zconsolecommand.h>

namespace zbs {



ZStatus searchNextGivenCmd (ZCMDBase pCMDToSearch, ZDataBuffer& pRecord, const uint8_t* &pPtrStart, ZaiErrors* pErrorLog)
{
    if (pPtrStart==nullptr)
        pPtrStart = pRecord.Data ;
    const uint8_t* wPtrEnd = pRecord.Data + pRecord.getByteSize() ;

    return searchNextGivenCmd (pCMDToSearch,pPtrStart, wPtrEnd, pErrorLog);
}

ZStatus searchNextGivenCmd (ZCMDBase pCMDToSearch,const uint8_t* &pPtr, const uint8_t* pPtrEnd,ZaiErrors* pErrorLog)
{
    ZCMDBase wCmdReversed= reverseByteOrder_Conditional(pCMDToSearch);
    ZCMDBase* wCMDPtr = (ZCMDBase*)pPtr;
    bool wHole=false;
    if (pPtr >= pPtrEnd)
        return ZS_EOF;
    if (*wCMDPtr==wCmdReversed)
        return ZS_SUCCESS;

    while ((*wCMDPtr!=wCmdReversed) && (pPtr < pPtrEnd))  {
        pPtr++;
        wHole = true;
        wCMDPtr = (ZCMDBase*)pPtr;
    }
    if (*wCMDPtr==wCmdReversed)
        return ZS_FOUND;
    return ZS_NOTFOUND;
}// searchNextGivenCmd






}




const char *
decode_ZCMD(ZCMDBase pZTSG)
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


ZCMDBase encode_ZCMD(const utf8VaryingString& pString)
{
 int   State = ZCMD_Nothing;
    if (pString.isEmpty())
                {
                    return State;
                }


    pString.toUpper();
    if (pString=="ZCMD_NOTHING")
            {
                return State;
            }

//============= Console signals===================================


    if (pString.contains((const utf8_t*)"ZCMD_LISTCLIENTS"))
                     State |= ZCMD_listClients;
    if (pString.contains((const utf8_t*)"ZCMD_CANCELCLIENT"))
                     State |= ZCMD_cancelClient;
    if (pString.contains((const utf8_t*)"ZCMD_SETCLIENTSLEEP"))
                     State |= ZCMD_setClientSleep;
    if (pString.contains((const utf8_t*)"ZCMD_SETCLIENTEXECUTE"))
                     State |= ZCMD_setClientExecute;
    if (pString.contains((const utf8_t*)"ZCMD_SENDSERVERPMS"))
                     State |= ZCMD_sendServerPMS;
    if (pString.contains((const utf8_t*)"ZCMD_SENDALLPMS"))
                     State |= ZCMD_sendAllPMS;
    if (pString.contains((const utf8_t*)"ZCMD_SENDCLIENTPMS"))
                     State |= ZCMD_sendClientPMS;
    return State;

}// encode_ZCMD




#endif // ZCONSOLECOMMAND_CPP
