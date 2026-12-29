#ifndef ZNETEXCEPTION_CPP
#define ZNETEXCEPTION_CPP

#include <cstdio>
#include <stdarg.h>
#include <zbasenet/znetexception.h>
#include <ztoolset/zexceptionmin.h>
//#ifdef __USE_SSL__
#include <openssl/ssl.h>
#include <openssl/err.h>

#include "ztypenet.h"

#include "zcontent/zcontentcommon/urffield.h"

static bool SSLErrorMessages = false;

ZNetException& ZNetException::copyFrom(const ZNetException& pIn)
{

    Status = pIn.Status;
    Severity = pIn.Severity;
    Error = pIn.Error;
    Message= pIn.Message;
    Complement = pIn.Complement;
}

ZExceptionBase*  ZNetException::_getSSLError (const char *pModule,
                             const ZStatus pStatus,
                             const Severity_type pSeverity,
                             const char* pFormat,
                             va_list arglist)
{

    if (!SSLErrorMessages)
        {
        SSL_load_error_strings();
        SSLErrorMessages=true;
        }

/*#if __USE_ZTHREAD__
        _Mtx->lock();
#endif
*/
ZExceptionBase* wException=new ZExceptionBase;
     wException->Module=pModule;
     wException->Status = pStatus;
     wException->Severity=pSeverity;
     wException->Complement.clear();

     wException->Error =  ERR_get_error();
//ssize_t wRemain = cst_exceptionlen;
ssize_t wOffset = 0;
utf8VaryingString wMsg;
     while (wException->Error!=0)
     {
     wMsg.allocateUnitsBZero(201);
     ERR_error_string_n(wException->Error,(char*)wMsg.Data,200);
     wException->Complement += wMsg ;

     wException->Error = (int) ERR_get_error();
     if (wException->Error!=0)
            wException->Complement += "\n";
     }
     wException->Message.vsnprintf (cst_messagelen, pFormat, arglist);
    if (wException->Complement.isEmpty())
        {
        wException->Complement="<no BIO error>";
        }
    if (wException->Error==0x1408A0C1)
                wException->Complement.add("\n Probably a problem with certificate files or private key files");
/*#if __USE_ZTHREAD__
     _Mtx->unlock();
#endif*/
    return wException;
}//ZExceptionBase::getSSLError

void
ZNetException::getSSLError(const char *pModule,
                           const ZStatus pStatus,
                           const Severity_type pSeverity,
                           const char*pFormat,...)
{
ZExceptionBase *wExceptionBase = new ZExceptionBase;
 va_list args;
 va_start (args, pFormat);

 // No mutex lock unlock in this module as it uses functions that themselves use mutex

    wExceptionBase= _getSSLError(pModule,pStatus,pSeverity,pFormat,args);
    va_end(args);
    ZException.toStack(wExceptionBase);

     return;
}// getSSLError

//#endif // __USE_SSL__


void
ZNetException::fromZException (ZExceptionBase &pZException)
{
    Status=pZException.Status;
    Severity= pZException.Severity;
    Error = pZException.Error;
    Message.sprintf("%s>> %s",pZException.Module.toCChar(),pZException.Message.toCChar());
    Complement = pZException.Complement;
//    snprintf(Message,cst_messagelen,"%s>> %s",pZException.Module.toCChar(),pZException.Message.toCChar());
//    strncpy(Complement,(const char*)pZException.Complement.toCChar(),cst_messagelen);
    return ;
}

void
ZNetException::setMessage (ZStatus pStatus, Severity_type pSeverity, const char *pFormat,...)
{
    Status=pStatus;
    Severity=pSeverity;
    va_list args;
    va_start (args, pFormat);
    Message.vsnprintf(cst_messagelen,pFormat,args);
//        vsprintf (Message ,pFormat, args);
    va_end(args);
return;
}


ZExceptionBase*
ZNetException::toZException(const char* Module)
{
 ZExceptionBase *wExceptionBase = new ZExceptionBase;

 wExceptionBase->Module = Module;
 wExceptionBase->Error =Error;
 wExceptionBase->Status =Status;
 wExceptionBase->Severity =Severity;
 wExceptionBase->Message =Message;
 wExceptionBase->Complement =Complement;
 ZException.toStack(wExceptionBase);
 return wExceptionBase;
}

ZExceptionBase
ZNetException::toZExceptionBase(const char* Module)
{
    ZExceptionBase wExceptionBase ;

    wExceptionBase.Module = Module;
    wExceptionBase.Error =Error;
    wExceptionBase.Status =Status;
    wExceptionBase.Severity =Severity;
    wExceptionBase.Message =Message;
    wExceptionBase.Complement = Complement;
    return wExceptionBase;
}
size_t ZNetException::_exportURF(ZDataBuffer& pReturn) const
{
    size_t wSize = getURFSize();
    uint8_t* wPtrOut=pReturn.extendBZero(wSize);
    uint8_t* wPtrEnd = wPtrOut + wSize;
    return _exportURF_Ptr(wPtrOut,wPtrEnd);
}

size_t ZNetException::_exportURF_Ptr(uint8_t* &pURF, uint8_t* pURFPtrEnd) const
{
    _exportAtomicPtr<ZTypeBase>(ZType_ZNETEXCEPT, pURF); /* class ZNetException */

    URFexportSpecificAtomic_Ptr<ZStatusBase>(Status,ZType_S64,pURF,pURFPtrEnd);
    URFexportSpecificAtomic_Ptr<SeverityBase>(Severity,ZType_U8,pURF,pURFPtrEnd);
    URFexportSpecificAtomic_Ptr<int64_t>(Error,ZType_S64,pURF,pURFPtrEnd);

    Message._exportURF_Ptr(pURF);
    Complement._exportURF_Ptr(pURF);
    return getURFSize();
}
inline size_t ZNetException::getURFSize() const
{
    return sizeof(ZTypeBase)+           // class ZNetException

           sizeof(ZTypeBase)+           // ZStatus : signed int64_t
           sizeof(ZStatusBase)+ 1 +

           sizeof(ZTypeBase)+           // Severity unsigned uint8_t
           sizeof(Severity_type) +

           sizeof(ZTypeBase) +          // Error : signed int64_t
           sizeof(int64_t) + 1 +

           Message.getURFSize()+
           Complement.getURFSize();
}

ZStatus
ZNetException::_importURF(ZDataBuffer &pURFData, const uint8_t *&pURFOffset,  ZaiErrors* pErrorLog)
{
    if (pURFOffset==nullptr)
        pURFOffset = pURFData.Data;
    const uint8_t* pURFEnd = pURFOffset + pURFData.Size;

    return  _importURF(pURFOffset,pURFEnd,pErrorLog);
}

ZStatus
ZNetException::_importURF(const uint8_t* &pURF,const uint8_t* pURFEnd,ZaiErrors* pErrorLog)
{
    ZStatus wSt=URFsearchNextZType_Ptr(pURF,pURFEnd, ZType_ZNETEXCEPT,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    ZTypeBase wZType;
    _importAtomic<ZTypeBase>(wZType,pURF); // ZType_ZNETEXCEPT

    URFimportSpecificAtomic<ZStatusBase>((ZStatusBase&)Status,ZType_S64,pURF,pURFEnd,pErrorLog);
    URFimportSpecificAtomic<SeverityBase>((SeverityBase&)Severity,ZType_U8,pURF,pURFEnd,pErrorLog);
    URFimportSpecificAtomic<int64_t>(Error,ZType_S64,pURF,pURFEnd,pErrorLog);

    Message._importURF(pURF);
    Complement._importURF(pURF);

    return ZS_SUCCESS;
}

#endif // ZNETEXCEPTION_CPP
