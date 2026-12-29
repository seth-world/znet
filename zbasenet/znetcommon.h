#ifndef ZNETCOMMON_H
#define ZNETCOMMON_H

#include "config/zconfig_network.h"
#include <openssl/sha.h>
/**
  * This file contains the network common content and authentication.
  *
  *  - Authentication (used all access methods)
  *         - base authentication for windows                                                       __USE_WINDOWS__
  *         - base authentication for linux                                                         __USE_LINUX__
  *         - LDAP authentication                           requires OpenLDAP                       __USE_LDAP__
  *         - LDAP authentication for Active Directory      requires MicroSoft Active Directory     __USE_LDAP__ and __USE_WINDOWS__
  *
  *
  *  - Network access detailed definitions
  *         - base access
  *                 . thru base sockets  (zremote/zbasenet/zsocket.h)
  *                 . thru sslv5 sockets (zremote/zbasenet/zsslsocket.h)    requires OpenSSL (must be installed by default)
  *         - RPC access                (zremote/zrpc/zrpc.h)
  *         - CORBA access
  *         - WebService access (XML-RPC and not SOAP)
  *
  */

#include <config/zconfig_network.h>

#include <stdint.h>
#include <ztoolset/utfvaryingstring.h>
#include <ztoolset/zerror.h>
#include <ztoolset/zexceptionmin.h>
#include<arpa/inet.h> //inet_addr

using namespace zbs ;

typedef uint16_t ZProtocol_base;

enum ZProtocol_type : ZProtocol_base
{
    ZP_Nothing     = 0,
    ZP_Base        = 0x0001,
    ZP_RPC         = 0x0002,
    ZP_Corba       = 0x0004,
    ZP_DBus        = 0x0008,
    ZP_XMLRPC      = 0x0010,
    ZP_SSLV5       = 0x0100,    //!< to be ORed with access
    ZP_B64         = 0x0200     //!< this is defaulted for any communication of authentication elements over the net
};
enum ZHostAddressType : uint8_t
{
    ZHAT_Nothing        = 0,
    ZHAT_IPV4           = AF_INET,
    ZHAT_IPV6           = AF_INET6,
    ZHAT_Default        = ZHAT_IPV4
};
struct ZHAT
{
//public:
    uint8_t Type;
    ZHAT() {Type = (uint8_t)ZHAT_Nothing;}
    const char *decode(void);
    ZHAT &encode(const utf8_t *pString) ;


    ZHAT& operator = (ZHostAddressType pType) {Type=(uint8_t)pType; return *this;}
    ZHAT& operator = (uint8_t pType) {Type=(uint8_t)pType; return *this;}

    bool operator == (ZHAT& pZHAT) {return (Type == pZHAT.Type) ;}
    bool operator & (ZHAT&pZHAT)   {return (Type & pZHAT.Type); }
    bool operator == (ZHostAddressType& pZHAT) {return (Type == pZHAT) ;}
    bool operator & (ZHostAddressType& pZHAT) {return (Type & pZHAT) ;}
    bool is(ZHostAddressType& pZHAT) {return ((Type & pZHAT)==pZHAT) ;}
/*
#ifdef QT_CORE_LIB
    ZHAT &encode(QString &pString)
    {
        utf8VaryingString wString;
        wString=pString.toUtf8().data();
        wString.Trim();
        return encode(wString.toString());
    }
    ZHAT& operator = (QString &pString) {return encode(pString);}

#endif // QT_CORE_LIB
*/
    bool is(ZHostAddressType pType) {return (Type&pType);}

    uint8_t toInt(void) {return Type;}
    friend
    uint8_t operator << (uint8_t pType,ZHAT pZHAT) {pType=pZHAT.Type; return pType;}

private:
    utf8VaryingString  Buf ;
};

char * decode_ZJP (const ZProtocol_base pOperation);

struct ZProtocol
{
//public:
    ZProtocol_base Protocol;
    ZProtocol() {Protocol = (ZProtocol_base)ZP_Nothing;}
    utf8VaryingString decode(void);
    ZProtocol encode (const utf8VaryingString& pString);

    ZProtocol& operator = (ZProtocol pProtocol) {Protocol=(ZProtocol_base)pProtocol.Protocol; return *this;}
    ZProtocol& operator = (const ZProtocol_base pProtocol) {Protocol=(ZProtocol_base)pProtocol; return *this;}

    bool is(ZProtocol_type pProtocol) {return (Protocol & pProtocol);}

    ZProtocol_base toInt(void) {return Protocol;}


};


#ifndef __AUTH_METHOD__
#define __AUTH_METHOD__
typedef uint8_t     ZAUTBase;
enum ZAuthMethod_type : ZAUTBase
{
    ZAUT_Nothing    =   0x00,        //!< Not allowed
    ZAUT_BaseSystem =   0x01,        //!< {username, password} checked locally with system user base (linux)
    ZAUT_LDAP       =   0x02,        //!< {username, password} checked using LDAP : Username is expressed as "uid=<username> , cn=[<domain name1>,cn=<domain name ext1>....,cn=<domain ext>"
    ZAUT_Builtin    =   0x04,        //!< Authentication system provided with this package : it includes user information management, object access, user privileges.
    ZAUT_Specific   =   0x08,        //!< a non-standard application specific routine is used

    ZAUT_Console    =   0x10,        //!< mask for console login authentication in addition ot primary ZAUT option

    ZAUT_Noauthentication = 0x0F //!< No authentication is done - Access is free. Not implemented nor tested.
};
#endif // __AUTH_METHOD__

#endif // ZNETCOMMON_H

