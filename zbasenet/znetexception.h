#ifndef ZNETEXCEPTION_H
#define ZNETEXCEPTION_H

#include <memory.h>
#include <ztoolset/zerror.h>
#include <ztoolset/utfvaryingstring.h>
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
    ZNetException() {}
    ZNetException(const ZNetException& pIn) { copyFrom(pIn);}
    ZNetException& copyFrom(const ZNetException& pIn);

    ZNetException& operator = (const ZNetException& pIn) { return copyFrom(pIn); }

    void clear(void)
    {
        Error = 0;
        Status = ZS_NOTHING;
        Severity = Severity_Nothing;
        Message.clear();
        Complement.clear();
    }

    void setMessage(ZStatus pStatus, Severity_type pSeverity, const char *pFormat,...);
    void fromZException (ZExceptionBase &pZException);


/* static function : gets a ZException base from SSL error description if any */


    ZExceptionBase *toZException(const char *pModule);

    ZExceptionBase toZExceptionBase(const char *pModule);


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

    /* Full URF export import facilities */

    size_t         _exportURF(ZDataBuffer &pReturn) const;
    size_t         _exportURF_Ptr(uint8_t* &pURF, uint8_t *pURFPtrEnd) const;
    size_t          getURFSize() const ;

    ZStatus         _importURF(ZDataBuffer &pURFData,const uint8_t* &pURFOffset,  ZaiErrors* pErrorLog) ;
    ZStatus         _importURF(const uint8_t *&pURF, const uint8_t *pURFEnd, ZaiErrors* pErrorLog) ;


    ZStatus             Status;
    Severity_type       Severity;
    int64_t             Error;
    utf8VaryingString   Message;
    utf8VaryingString   Complement;


};


#endif // ZNETEXCEPTION_H
