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

    if (pPtr >= pPtrEnd) {
        return ZS_EOF;
    }
    if (*wCMDPtr==wCmdReversed) {
        return ZS_SUCCESS;
    }

    while ((*wCMDPtr!=wCmdReversed) && (pPtr < pPtrEnd))  {
        pPtr++;
        wCMDPtr = (ZCMDBase*)pPtr;
    }
    if (*wCMDPtr==wCmdReversed)
        return ZS_FOUND;
    return ZS_NOTFOUND;
}// searchNextGivenCmd






} // namespace zbs




const char *
decode_ZCMD(ZCMDBase pZTSG)
{
    if (pZTSG > ZCMD_ApplicationBase) {
        return "ZCMD application specific";
    }
    switch (pZTSG)
    {
    case ZCMD_Nothing:
        return "ZCMD_Nothing";

    case ZCMD_listClients:
        return "ZCMD_listClients";
    case ZCMD_cancelClient:
        return "ZCMD_cancelClient";
    case ZCMD_setClientSleep:
        return "ZCMD_setClientSleep";
    case ZCMD_setClientExecute:   // not implemented
        return "ZCMD_setClientExecute";

    case ZCMD_sendServerPMS:
        return "ZCMD_sendServerPMS";
    case ZCMD_sendAllPMS:
        return "ZCMD_sendAllPMS";
    case ZCMD_sendClientPMS:
        return "ZCMD_sendClientPMS";
    case ZCMD_EnablePMS:
        return "ZCMD_EnablePMS";
    case ZCMD_DisablePMS:
        return "ZCMD_sendClientPMS";
/*
    case ZCMD_sendConsoleClientPMS:
        return "ZCMD_sendConsoleClientPMS";
    case ZCMD_sendConsoleServerPMS:
        return "ZCMD_sendConsoleServerPMS";
*/
    case ZCMD_shutdown:
        return "ZCMD_shutdown";
    case ZCMD_ConsoleShutdown:
        return "ZCMD_exitConsole";
    case ZCMD_ConsoleExit:
        return "ZCMD_ConsoleExit";


    case ZCMD_LoadParameters:
        return "ZCMD_LoadParameters";
    case ZCMD_SaveParameters:
        return "ZCMD_SaveParameters";
    case ZCMD_LoadAuthorizations:
        return "ZCMD_LoadAuthorizations";
    case ZCMD_SaveAuthorizations:
        return "ZCMD_SaveAuthorizations";



    case ZCMD_AddUser:
        return "ZCMD_AddUser";
    case ZCMD_RemoveUser:
        return "ZCMD_RemoveUser";
    case ZCMD_ListUser:
        return "ZCMD_ListUser";
    case ZCMD_ListAllUsers:
        return "ZCMD_ListAllUsers";

    case ZCMD_ChangeUserPassword:
        return "ZCMD_ChangeUserPassword";

    case ZCMD_AddOrChangeUATTR:
        return "ZCMD_AddOrChangeUATTR";
    case ZCMD_RemoveUATTR:
        return "ZCMD_RemoveUATTR";

    case ZCMD_ChangeUserPrivilege:
        return "ZCMD_ChangeUserPrivilege";

    case ZCMD_EndOfData:
        return "ZCMD_EndOfData";

    case ZCMD_ApplicationBase:
        return "ZCMD_ApplicationBase";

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
