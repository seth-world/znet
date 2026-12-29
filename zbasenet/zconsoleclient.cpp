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
    wSt = pReturn._importURF(wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    return pReturn.Status;
}

ZStatus
ZConsoleClient::setClientSleep(ZThread_Id& pClientId,long pMilliSeconds,ZNetException& pReturn,ZaiErrors* pErrorLog)
{
    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_setClientSleep);
    wRecord.appendReversedAtomic<ZThread_Native_Handle_type>(pClientId.get_Native_Handle());
    wRecord.appendReversedAtomic<long>(pMilliSeconds);

    ZStatus wSt=zbasewrite(wRecord,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    wRecord.clear();
    wSt=zbaseread(wRecord,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    const uint8_t* wPtr=nullptr;
    wSt = pReturn._importURF(wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    return pReturn.Status;
}
/*
 * message sent
 *  <ZCMD_listClients> --no argument--
 * server returns
 *  <ZCMD_listClients><ZClientDescription 1><ZClientDescription 2><ZClientDescription 3>...<ZCMD_EndOfData>
 *  Or             <ZNetException> if errored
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

    ZTypeBase wZNetExcpReversed = reverseByteOrder_Conditional<ZTypeBase>( ZType_ZNETEXCEPT);
    ZTypeBase* wZTypePtr = (ZTypeBase*) wPtr;

    if (wZNetExcpReversed == *wZTypePtr) {
        ZNetException wZNetE;
        wSt=wZNetE._importURF(wPtr,wPtrEnd,pErrorLog);
        if (wSt==ZS_SUCCESS) {
            ZExceptionBase wEB = wZNetE.toZExceptionBase("ListAllClients");
            pErrorLog->logZException(wEB);
            return wZNetE.Status;
        }

        pErrorLog->createZException("ListAllClients",ZS_CORRUPTED,Severity_Error,"Message from server has been corrupted while reading ZNetException.");
        return ZS_CORRUPTED;
    }//  if (wZNetExcpReversed == *wZTypePtr)

    wSt=searchNextGivenCmd(ZCMD_listClients,wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt)) {
        pErrorLog->createZException("ListAllClients",ZS_MISS_KEYWORD,Severity_Error,"Cannot find leading header <ZCMD_listClients> in message.");
        return ZS_MISS_KEYWORD;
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

/**
 * message sent
 *  <ZCMD_ListUser><user hash (checkSum)>
 * server return
 *  <ZCMD_ListUser><user hash (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><UATTR 1><utf8VaryingString content> ...<ZCMD_EndOfData>
 *  or <ZNetException> in case of error
 */

ZStatus
ZConsoleClient::listUser(checkSum& pUserHash,ZUser& pUser,ZNetException &pZNetE,ZaiErrors* pErrorLog)
{
    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_ListUser);
    pUserHash._exportURF(wRecord);
    ZStatus wSt = zbasewrite(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    wSt = zbaseread(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    const uint8_t* wPtr= wRecord.Data;
    const uint8_t* wPtrEnd = wRecord.Data + wRecord.getByteSize();

    wSt=testZException("List User",wPtr,wPtrEnd,pZNetE,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;

    wSt=searchNextGivenCmd(ZCMD_ListUser,wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt)) {
        pErrorLog->createZException("List User",ZS_MISS_KEYWORD,Severity_Error,"Cannot find leading header <ZCMD_ListUser> in message.");
        return ZS_MISS_KEYWORD;
    }
    wPtr += sizeof(ZCMDBase);

    pUser._UserHash = pUserHash;
    pUser._UserName._importURF(wPtr);
    _importAtomic(pUser._UserPrivileges,wPtr);
    pUser._creationDate._importURF(wPtr);
    pUser._modificationDate._importURF(wPtr);

    ZCMDBase* wCmdPtr = (ZCMDBase*)wPtr;
    while ((ZCMD_EndOfData != *wCmdPtr) && (wPtr < wPtrEnd)) {
        ZUserAttribute wAttr;
        _importAtomic<UserAttributeBase>(wAttr._UATTR,wPtr);
        wAttr._Content._importURF(wPtr);
        pUser.newAttribute(wAttr._UATTR,wAttr._Content);
        wCmdPtr = (ZCMDBase*)wPtr;
    }
    if (ZCMD_EndOfData != *wCmdPtr) {
        pZNetE.setMessage(ZS_TRUNCATED,Severity_Error,"Missing <ZCMD_EndOfData> mark.");
        return ZS_TRUNCATED;
    }
    return ZS_SUCCESS;
} // ZConsoleClient::listUser

/**
 *  * message sent
 *  <ZCMD_ListAllUsers>
 * server return
 *  <ZCMD_ListAllUsers><user hash 1 (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><creation date><modification date><UATTR 1><utf8VaryingString content>[ ...]
 *                     [<user hash 2 (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><UATTR 1><utf8VaryingString content>[ ...]
 *                     [...]]
 *                     <ZCMD_EndOfData>
 *  or <ZNetException> in case of error
*/
ZStatus
ZConsoleClient::listAllUsers(ZArray<ZUser*>& pUserArray, ZNetException &pZNetE,ZaiErrors *pErrorLog)
{
    if (pUserArray.size()>0) {
        delete pUserArray.popR();
    }
    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_ListAllUsers);
    ZStatus wSt = zbasewrite(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    wSt = zbaseread(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    const uint8_t* wPtr= wRecord.Data;
    const uint8_t* wPtrEnd = wRecord.Data + wRecord.getByteSize();

    wSt=testZException("List All User",wPtr,wPtrEnd,pZNetE,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;

    wSt=searchNextGivenCmd(ZCMD_ListAllUsers,wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt)) {
        pErrorLog->createZException("ListAllClients",ZS_MISS_KEYWORD,Severity_Error,"Cannot find leading header <ZCMD_ListAllUsers> in message.");
        return ZS_MISS_KEYWORD;
    }
    wPtr += sizeof(ZCMDBase);

    ZTypeBase* wZTypePtr = (ZTypeBase*) wPtr;

    ZCMDBase* wCmdPtr = (ZCMDBase*)wPtr;
    while ((ZCMD_EndOfData != *wCmdPtr) && (wPtr < wPtrEnd) && (ZType_CheckSum == *wZTypePtr)) {
        ZUser* wUser=new ZUser;
        wSt=wUser->_UserHash._importURF(wPtr,wPtrEnd);
        wSt=wUser->_UserName._importURF(wPtr,wPtrEnd); /* user name is stored encoded B64 */
        if(_importAtomic<UserPrivilegeBase>(wUser->_UserPrivileges,wPtr,wPtrEnd)<0) {
            pErrorLog->createZException("ZConsoleClient::listAllUsers",ZS_OUTBOUND,Severity_Error,"Cannot import UserPrivileges");
            return ZS_OUTBOUND;
        }
        wSt=wUser->_creationDate._importURF(wPtr,wPtrEnd);
        wSt=wUser->_modificationDate._importURF(wPtr,wPtrEnd);

        wZTypePtr = (ZTypeBase*) wPtr;
        wCmdPtr = (ZCMDBase*)wPtr;
        while ((ZCMD_EndOfData != *wCmdPtr) && (wPtr < wPtrEnd) && (ZType_CheckSum != *wZTypePtr)) {

            ZUserAttribute wAttr;

            if(_importAtomic<UserAttributeBase>(wAttr._UATTR,wPtr,wPtrEnd)<0) {
                pErrorLog->createZException("ZConsoleClient::listAllUsers",ZS_OUTBOUND,Severity_Error,"Cannot import User attribute code (UATTR).");
                pZNetE.setMessage(ZS_OUTBOUND,Severity_Error,"Cannot import User attribute code (UATTR).");
                return ZS_OUTBOUND;
            }
            wSt=wAttr._Content._importURF(wPtr,wPtrEnd);
            if(wSt!=ZS_SUCCESS) {
                pErrorLog->createZException("ZConsoleClient::listAllUsers",wSt,Severity_Error,"Cannot import User attribute content.");
                pZNetE.setMessage(wSt,Severity_Error,"Cannot import User attribute content.");
                return wSt;
            }

            wUser->newAttribute(wAttr._UATTR,wAttr._Content);

            wCmdPtr = (ZCMDBase*)wPtr;
            wZTypePtr = (ZTypeBase*) wPtr;
        }
        pUserArray.push(wUser);
    }

    if (ZCMD_EndOfData != *wCmdPtr) {
        pZNetE.setMessage(ZS_TRUNCATED,Severity_Error,"Missing <ZCMD_EndOfData> mark.");
        return ZS_TRUNCATED;
    }
    return ZS_SUCCESS;
} // ZConsoleClient::listAllUsers

/**
 * message sent
 *  ZCMD_AddUser <utf8varyingstring user name B64 encoded><utf8varyingstring user password B64 encoded(mandatory but empty if no password yet defined)><UserPrivileges>
 * server return
 *  <ZNetException>
 */
ZStatus
ZConsoleClient::addUser(utf8VaryingString& pUserName,
                        utf8VaryingString& pPassword,
                        UserPrivilegeBase pPrivileges,
                        ZNetException &pZNetE,
                        ZaiErrors *pErrorLog )
{

    ZDataBuffer wRecord;
    wRecord.setReversedAtomic<ZCMDBase>(ZCMD_AddUser);
    pUserName._exportURF(wRecord);
    pPassword._exportURF(wRecord);
    wRecord.appendReversedAtomic<UserPrivilegeBase>(pPrivileges);
    wRecord.appendReversedAtomic<ZCMDBase>(ZCMD_EndOfData);

    ZStatus wSt = zbasewrite(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    wRecord.clear();
    wSt = zbaseread(wRecord,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    const uint8_t* wPtr = nullptr;
    wSt = pZNetE._importURF(wRecord,wPtr,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    return pZNetE.Status;

} // ZConsoleClient::addUser




/**
 * @brief testZException
 * @param wPtr                  input buffer pointer
 * @param wPtrEnd               end of input buffer data
 * @param pOutZNetException     returned ZNetException extracted from buffer if any or cleared if nothing
 * @param pErrorLog             Any cases are logged in given error log
 * @return  ZS_NOTHING  if wPtr does not point to a ZNetException structure. pOutZNetException is cleared.
 *          ZS_CORRUPTED if wPtr points to a ZNetException but information is truncated or corrupted.
 *          ZNetException::status : ZNetException has been validly extracted and its inner status is returned.
 */

ZStatus testZException(const char* pModuleName,const uint8_t* wPtr,const uint8_t* wPtrEnd,ZNetException& pOutZNetException,ZaiErrors* pErrorLog)
{
    ZTypeBase wZNetExcpReversed = reverseByteOrder_Conditional<ZTypeBase>( ZType_ZNETEXCEPT);
    ZTypeBase* wZTypePtr = (ZTypeBase*) wPtr;

    if (wZNetExcpReversed != *wZTypePtr) {
        pOutZNetException.clear();
        return ZS_NOTHING;
    }

    ZStatus wSt=pOutZNetException._importURF(wPtr,wPtrEnd,pErrorLog);
    if (wSt==ZS_SUCCESS) {
        ZExceptionBase wExceptionBase = pOutZNetException.toZExceptionBase(pModuleName);
        pErrorLog->logZException(wExceptionBase);
        return pOutZNetException.Status;
    }
    pOutZNetException.setMessage(ZS_CORRUPTED,Severity_Error,"Message from server has been corrupted while reading ZNetException (either truncated or corrupted).");
    ZExceptionBase wExceptionBase = pOutZNetException.toZExceptionBase(pModuleName);
    pErrorLog->logZException(wExceptionBase);
    return ZS_CORRUPTED;
}
