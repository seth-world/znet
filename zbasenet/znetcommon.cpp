#ifndef ZNETCOMMON_CPP
#define ZNETCOMMON_CPP

#include <zbasenet/znetcommon.h>

#include <ztoolset/zerror.h>
#include <ztoolset/zexceptionmin.h>
#include <errno.h>
#include <zbasenet/zsocket.h>

using namespace zbs;

#if ! defined(__sun)
 #define _BSD_SOURCE     /* Get getpass() declaration from <unistd.h> */
#ifndef _XOPEN_SOURCE
 #define _XOPEN_SOURCE   /* Get crypt() declaration from <unistd.h> */
#endif
#endif


#include <openssl/md5.h>

#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <shadow.h>
//#include "tlpi_hdr.h"



#endif // ZNETCOMMON_CPP
