#ifndef ZNETEXCEPTION_H
#define ZNETEXCEPTION_H

#include <memory.h>
#include <ztoolset/zerror.h>
#include <ztoolset/zutfstrings.h>
#include <ztoolset/zexceptionmin.h>


//class ZExceptionBase;

class ZNetExceptionMin: ZExceptionMin
{
//#ifdef __USE_SSL__
    void getSSLError (const char *pModule,
                      const ZStatus pStatus,
                      const Severity_type pSeverity,
                      const char* pFormat,...);
//#endif // __USE_SSL__
};

/**
 * @brief The ZNetException struct  exception content sent over a net connection (TCP, RPC, etc..)
 */
class ZNetException {
public:
    ZStatus         Status;
    Severity_type   Severity;
    long            Error;
    char            Message[cst_messagelen];
    char            Complement[cst_messagelen];
    void clear(void) {memset(this,0,sizeof(ZNetException));}
    void setMessage(ZStatus pStatus, Severity_type pSeverity, const char *pFormat,...);
    void setFromZException (ZExceptionBase &pZException);


/* static function : gets a ZException base from SSL error description if any */


    void setZException(const char *pModule);


    static void getSSLError(const char *pModule,
                               const ZStatus pStatus,
                               const Severity_type pSeverity,
                               const char*pFormat,...);


    static ZExceptionBase*  _getSSLError (const char *pModule,
                                 const ZStatus pStatus,
                                 const Severity_type pSeverity,
                                 const char* pFormat,
                                 va_list arglist);

//    ZNetException& operator= (ZExceptionBase &pException) {setFromZException(pException); return *this;}
};


#endif // ZNETEXCEPTION_H
