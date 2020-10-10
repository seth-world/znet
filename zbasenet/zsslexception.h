#ifndef ZSSLEXCEPTION_H
#define ZSSLEXCEPTION_H

#include <ztoolset/zexceptionmin.h>


ZExceptionBase *getZExceptionBaseSSLError(const char *pModule,
                                         const ZStatus pStatus,
                                         const Severity_type pSeverity,
                                         const char* pFormat,
                                         va_list arglist);


void getSSLError(const char *pModule,
                 const ZStatus pStatus,
                 const Severity_type pSeverity,
                 const char *pFormat,
                 ...);

#endif // ZSSLEXCEPTION_H
