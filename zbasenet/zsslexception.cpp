#ifndef ZSSLEXCEPTION_CPP
#define ZSSLEXCEPTION_CPP

#include "zsslexception.h"

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <ztoolset/utfvaryingstring.h>

static bool SSLErrorMessages = false;


ZExceptionBase* getZExceptionBaseSSLError(const char *pModule,
                                         const ZStatus pStatus,
                                         const Severity_type pSeverity,
                                         const char *pFormat,
                                         va_list arglist)
{
    ZExceptionBase* wEB=new ZExceptionBase;
    if (!SSLErrorMessages)
    {
        SSL_load_error_strings();
        SSLErrorMessages=true;
    }


    wEB->Module=pModule;
    wEB->Status = pStatus;
    wEB->Severity=pSeverity;
    wEB->Complement.clear();

    wEB->Error =  ERR_get_error();
//    ssize_t wRemain = cst_exceptionlen;
    ssize_t wOffset = 0;
    utf8VaryingString wMsg;
    while (wEB->Error!=0)
    {
        wMsg.allocateUnitsBZero(201);
        ERR_error_string_n(wEB->Error,(char*)wMsg.Data,200);
        wEB->Complement += wMsg ;

        wEB->Error =  ERR_get_error();
        if (wEB->Error!=0)
            wEB->Complement += "\n";
    }
    wEB->Message.vsnprintf (cst_messagelen, pFormat, arglist);
    if (wEB->Complement.isEmpty())
    {
        wEB->Complement="<no BIO error>";
    }
    if (wEB->Error==0x1408A0C1)
        wEB->Complement.add("\n Probably a problem with certificate files or private key files");
    return wEB;
}//getZExceptionBaseSSLError

void getSSLError(const char *pModule,
                 const ZStatus pStatus,
                 const Severity_type pSeverity,
                 const char*pFormat,...)
{
    va_list args;
    va_start (args, pFormat);
    ZException.toStack(getZExceptionBaseSSLError(pModule,pStatus,pSeverity,pFormat,args));
    // No mutex lock unlock in this module as it uses functions that themselves use mutex
    va_end(args);
    return;
}// getSSLError

#endif //ZSSLEXCEPTION_CPP
