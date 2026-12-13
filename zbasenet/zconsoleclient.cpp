#include "zconsoleclient.h"
#include "ztoolset/zstatus.h"

#include "zauthorizations.h"
#include "znetexception.h"

//#include "zcppparser/zcppparser.h"
using namespace zbs;

ZConsoleClient::ZConsoleClient() {}

/*
 * message sent
 *  <ZCMD_shutdown>  --no argument--
 * server return
 *  --no return from server--
 */
ZStatus
ZConsoleClient::shutdownServer( ZaiErrors* pErrorLog)
{
    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_shutdown);
    return  zbasewrite(wRecord,pErrorLog);
}
/*
 * message sent
 *  <ZCMD_cancelClient><ZCMD instruction><client id : thread id>
 * server return
 *  ZNetException
 */
ZStatus
ZConsoleClient::cancelClient(ZThread_Id& pClientId,ZNetException& pReturn,ZaiErrors* pErrorLog)
{
    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_cancelClient);
    wRecord.appendReversedAtomic<ZThread_Native_Handle_type>(pClientId.get_Native_Handle());
    ZStatus wSt=zbasewrite(wRecord,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    wRecord.clear();
    wSt=zbaseread(wRecord,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    const uint8_t* wPtr=nullptr;
    return pReturn._importURF(wRecord,wPtr,pErrorLog);
}

/*
 * message sent
 *  <ZCMD_listClients> --no argument--
 * server returns
 *  <ZCMD_listClients><ZClientDescription 1><ZClientDescription 2><ZClientDescription 3>...<ZCMD_EndOfData>
 */

ZStatus
ZConsoleClient::listAllClients(zbs::ZArray<ZClientDescription>& pClientList, ZaiErrors* pErrorLog)
{
    assert(pErrorLog!=nullptr);
    pClientList.clear();

    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_listClients);
    ZStatus wSt = zbasewrite(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;



    wSt = zbaseread(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    const uint8_t* wPtr= wRecord.Data;
    const uint8_t* wPtrEnd = wRecord.Data + wRecord.getByteSize();

    wSt=searchNextGivenCmd(ZCMD_listClients,wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt)) {
        pErrorLog->errorLog("Cannot find <ZCMD_listClients> header in message.");
        return wSt;
    }
    wPtr += sizeof(ZCMDBase);

    ZCMDBase wEODReversed = reverseByteOrder_Conditional<ZCMDBase>(ZCMD_EndOfData);

    const ZCMDBase* wCmdPtr = (const ZCMDBase*)wPtr;


    wSt=ZS_SUCCESS;
    while ((*wCmdPtr!=wEODReversed)&&(!isZStatusErrored(wSt))) {
        while ((*wCmdPtr!=wEODReversed)&&!isZStatusErrored(wSt)) {
            ZClientDescription wCD ;
            wSt=wCD.URFimport(wPtr,wPtrEnd,pErrorLog);
            if (isZStatusErrored(wSt))
                return wSt;
            pClientList.push(wCD);
            wCmdPtr = (const ZCMDBase*)wPtr;
        }

        if (*wCmdPtr!=wEODReversed)  /* if not end : read additional data until end*/
            wSt = zbaseread(wRecord,pErrorLog);
    }
//    if (wSt!=ZS_SUCCESS)
//        return wSt;


    return wSt;
}
