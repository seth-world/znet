#include "zclientinfo.h"

#include "ztypenet.h"

#include "zcontent/zcontentcommon/urffield.h"



void
ZClientDescription::URFexport(ZDataBuffer& pURFData)
{
    size_t wSize = URFgetsize();
    uint8_t* wURFPtr=pURFData.extendBZero(wSize);
    uint8_t* wPtrEnd = wURFPtr + wSize;
}

size_t
ZClientDescription::URFgetsize()
{
/* This will be correct for universal format
    size_t wSize = sizeof(ZTypeBase);
    wSize += sizeof(ZThread_Native_Handle_type) + (std::is_signed<ZThread_Native_Handle_type>()?1:0);
    wSize += sizeof(pid_t) + (std::is_signed<pid_t>()?1:0);
    wSize += sizeof(ZThread_Priority) + (std::is_signed<ZThread_Priority>()?1:0);
    wSize += sizeof(ZThread_type) + (std::is_signed<ZThread_type>()?1:0);
    wSize += sizeof(ZThreadStateBase) + (std::is_signed<ZThreadStateBase>()?1:0);
*/
    /* But we do not use universal format */
    size_t wSize = sizeof(ZTypeBase);
    wSize += sizeof(ZThread_Native_Handle_type) ;
    wSize += sizeof(pid_t);
    wSize += sizeof(ZThread_Priority);
    wSize += sizeof(ZThread_type);
    wSize += sizeof(ZThreadStateBase) ;
}

void
ZClientDescription::URFexport_Ptr(uint8_t*& pURFPtr)
{
    _exportAtomicPtr<ZTypeBase>(ZType_CClientDesc,pURFPtr);

    _exportAtomicPtr<ZThread_Native_Handle_type>(_ThreadId.get_Native_Handle(),pURFPtr);
    _exportAtomicPtr<pid_t>(_ProcessId,pURFPtr);
    _exportAtomicPtr<ZThread_Priority>(_Priority,pURFPtr);
    _exportAtomicPtr<ZThreadTypeBase>(_Type,pURFPtr);
    _exportAtomicPtr<ZThreadStateBase>(_State,pURFPtr);
}

ZStatus
ZClientDescription::URFimport(const uint8_t* &pURFPtr,const uint8_t* pURFPtrEnd, ZaiErrors* pErrorLog)
{
    ZStatus wSt=URFsearchNextZType_Ptr(pURFPtr,pURFPtrEnd, ZType_CClientDesc,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    ZTypeBase wZType;
    _importAtomic<ZTypeBase>(wZType,pURFPtr);
    if (wZType!=ZType_CClientDesc) {
        pErrorLog->errorLog("Found invalid ZType %X-%s while expecting %X-ZType_CCLiendDesc",wZType,_decode_ZType(wZType),ZType_CClientDesc);
        return ZS_INVTYPE;
    }

    ZThread_Native_Handle_type wId;
    _importAtomic<ZThread_Native_Handle_type>(wId,pURFPtr);
    _ThreadId.setNativeHandle(wId);

    _importAtomic<pid_t>(_ProcessId,pURFPtr);
    _importAtomic<ZThread_Priority>(_Priority,pURFPtr);
    _importAtomic<ZThreadTypeBase>(_Type,pURFPtr);
    _importAtomic<ZThreadStateBase>(_State,pURFPtr);
    return ZS_SUCCESS;
}



