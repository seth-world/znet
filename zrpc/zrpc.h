#ifndef ZRPC_H
#define ZRPC_H
#include <ztoolset/zerror.h>
#include <ztoolset/zdatabuffer.h>
#include <ztoolset/utfvaryingstring.h>



#include <zbasenet/znetauthenticate.h>


#ifdef __COMMENT__
struct ZAuthentication
{
//public:
    ZAuthMethod_type Authenticate;
    ZAuthentication() {Authenticate = (ZAuthenticate_system)ZAUT_Nothing;}
    char *decode(void);
    ZAuthentication &encode(const char *pString) ;

    ZAuthentication& operator = (ZAuthentication pAuthenticate) {Authenticate=(ZAuthenticate_system)pAuthenticate.Authenticate; return *this;}
    ZAuthentication& operator = (const ZAuthenticate_system pAuthenticate) {Authenticate=(ZAuthenticate_system)pAuthenticate; return *this;}

    bool is(const ZAuthenticate_system pAuthenticate) {return ((pAuthenticate & Authenticate)==pAuthenticate);}

    ZAuthenticate_system toInt(void) {return Authenticate;}


private:
    utf8VaryingString  Buf ;
};
#endif // __COMMENT__
class ZCredentials
{
    utf8VaryingString username;
    utf8VaryingString password;
};

class zrpc
{
public:
    zrpc();

    ZStatus setup();
    ZStatus connect();
    ZStatus Authenticate(ZAuthMethod_type& pAuthenticate );
    
    ZStatus send(ZDataBuffer &pBuffer);
    
    ZStatus serverProcess();
    
    ZStatus fileServerProcess(void);
    ZStatus journalServerProcess(void);
    
};

#endif // ZRPC_H
