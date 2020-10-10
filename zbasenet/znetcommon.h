#ifndef ZNETCOMMON_H
#define ZNETCOMMON_H

#include <zconfig.h>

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


#include <stdint.h>
#include <ztoolset/zutfstrings.h>
#include <ztoolset/zerror.h>
#include <ztoolset/zexceptionmin.h>
#include<arpa/inet.h> //inet_addr

#include <zconfig_network.h>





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
    ZHAT &encode(utf8_t *pString) ;


    ZHAT& operator = (ZHostAddressType pType) {Type=(uint8_t)pType; return *this;}
    ZHAT& operator = (uint8_t pType) {Type=(uint8_t)pType; return *this;}

    bool operator == (ZHAT& pZHAT) {return (Type == pZHAT.Type) ;}
    bool operator & (ZHAT&pZHAT)   {return (Type & pZHAT.Type); }
    bool operator == (ZHostAddressType& pZHAT) {return (Type == pZHAT) ;}
    bool operator & (ZHostAddressType& pZHAT) {return (Type & pZHAT) ;}
    bool is(ZHostAddressType& pZHAT) {return ((Type & pZHAT)==pZHAT) ;}

#ifdef QT_CORE_LIB
    ZHAT &encode(QString &pString)
    {
        utfdescString wString;
        wString=(const utf8_t*)pString.toUtf8().data_ptr();
        wString.Trim();
        return encode(wString.toString());
    }
    ZHAT& operator = (QString &pString) {return encode(pString);}

#endif // QT_CORE_LIB

    bool is(ZHostAddressType pType) {return (Type&pType);}

    uint8_t toInt(void) {return Type;}
    friend
    uint8_t operator << (uint8_t pType,ZHAT pZHAT) {pType=pZHAT.Type; return pType;}

private:
    utfdescString  Buf ;
};

char * decode_ZJP (const ZProtocol_base pOperation);

struct ZProtocol
{
//public:
    ZProtocol_base Protocol;
    ZProtocol() {Protocol = (ZProtocol_base)ZP_Nothing;}
    const char *decode(void);
    ZProtocol &encode(const char *pString) ;

    ZProtocol& operator = (ZProtocol pProtocol) {Protocol=(ZProtocol_base)pProtocol.Protocol; return *this;}
    ZProtocol& operator = (const ZProtocol_base pProtocol) {Protocol=(ZProtocol_base)pProtocol; return *this;}

    bool is(ZProtocol_type pProtocol) {return (Protocol & pProtocol);}

    ZProtocol_base toInt(void) {return Protocol;}


private:
    utfdescString  Buf ;
};





/**
 * @brief ZAuthenticate_base authentication method for a server
 * @param pUsername user name B64 coded
 * @param pPassword password B64 coded
 * @return
 */
ZStatus
ZAuthenticate_system(ZDataBuffer &pUsername,ZDataBuffer &pPassword);
#ifdef __USE_LDAP__
ZStatus
ZAuthenticate_LDAP(ZDataBuffer &pUsername,ZDataBuffer &pPassword,const char* pLDAPHostName,const int pLDAPPort);
#endif // __USE_LDAP__

#endif // ZNETCOMMON_H

