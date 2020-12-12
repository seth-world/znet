#ifndef ZNETEXCEPTION_CPP
#define ZNETEXCEPTION_CPP

#include <cstdio>
#include <stdarg.h>
#include <zbasenet/znetexception.h>
#include <ztoolset/zexceptionmin.h>
//#ifdef __USE_SSL__
#include <openssl/ssl.h>
#include <openssl/err.h>

static bool SSLErrorMessages = false;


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
ssize_t wRemain = cst_exceptionlen;
ssize_t wOffset = 0;
utfdescString wMsg;
     while (wException->Error!=0)
     {
     ERR_error_string_n(wException->Error,(char*)wMsg.content,wRemain);
     wRemain = wRemain- wMsg.size() ;
     wOffset = wOffset+ wMsg.size();
     wException->Complement += wMsg.toCString_Strait();

     wException->Error = (int) ERR_get_error();
     if (wException->Error!=0)
            wException->Complement += "\n";
     }
     wException->Message.vsprintf_char (pFormat, arglist);
    if (wException->Complement.isEmpty())
        {
        wException->Complement="<no BIO error>";
        }
    if (wException->Error==0x1408A0C1)
                wException->Complement.add((const utf8_t*)"\n Probably a problem with certificate files or private key files");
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
ZNetException::setFromZException (ZExceptionBase &pZException)
{
    Status=pZException.Status;
    Severity= pZException.Severity;
    Error = pZException.Error;
    sprintf(Message,"%s>> %s",pZException.Module.toString(),pZException.Message.toString());
    strcpy(Complement,(const char*)pZException.Complement.toString());
    return ;
}

void
ZNetException::setMessage (ZStatus pStatus, Severity_type pSeverity, const char *pFormat,...)
{
    Status=pStatus;
    Severity=pSeverity;
va_list args;
va_start (args, pFormat);
        vsprintf (Message ,pFormat, args);
        va_end(args);
return;
}


void
ZNetException::setZException(const char* Module)
{
 ZExceptionBase *wExceptionBase = new ZExceptionBase;

 wExceptionBase->Module =Module;
 wExceptionBase->Error =Error;
 wExceptionBase->Status =Status;
 wExceptionBase->Severity =Severity;
 wExceptionBase->Message =Message;
 wExceptionBase->Complement =Complement;
 ZException.toStack(wExceptionBase);
}


#endif // ZNETEXCEPTION_CPP
