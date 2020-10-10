#ifndef ZCONFIG_NETWORK_H
#define ZCONFIG_NETWORK_H

#include <zconfig.h>


#define __ZNETVERBOSE__  ZVerbose & ZVB_Net


static const char* IPV4LoopBack = "127.0.0.1";
static const char* IPV4Host = "199.1.1.100";
static const char* IPV6LoopBack = "::1";

static const char* ZFileServerPort = "36500";
static const char* ZFSConsolePort = "36501";
static const char* ZJournalPort =  "36510";

static const char* ZSSLFileServerPort = "36550";
static const char* ZSSLFSConsolePort = "36551";
static const char* ZSSLJournalPort =  "36560";


#ifdef __USE_LINUX__  // for compatibility with windows

#define SOCKET_ERROR -1

#endif


/**
  *  comment / uncomment to use / disgard OpenSSL
  *
  *  if __USE_SSL__ is defined, then link with OpenSSL library and -lcrypt
  */
#define __USE_SSL__     YES

/*  How to access network services :
 *
 *  Change #define __NET_ACCESS__          __NET_ACCESS_SOCKET__
 *  and choose the appropriate access mode
 *
 *
*/
#define __NET_ACCESS_SOCKET__       1
#define __NET_ACCESS_RPC__          2
#define __NET_ACCESS_CORBA__        3
#define __NET_ACCESS_WEBSERVICE__   4
#define __NET_ACCESS_DBUS__         5


/* -----------------------------Choose Access mode-----------*/
#define __NET_ACCESS__          __NET_ACCESS_SOCKET__


#if __NET_ACCESS__ == __NET_ACCESS_SOCKET__
/* default Authenticate function using sockets for getting authentication details */
#ifdef __USE_SELECT__
#define _AUTHENTICATE_ ZAuthenticate_baseS<ZSocketSelect>
//#define _AUTHENTICATE_SSL_ ZAuthenticate_baseSSSL_Select
#else
#define _AUTHENTICATE_ ZAuthenticate_baseS<ZSocket>
//#define _AUTHENTICATE_SSL_ ZAuthenticate_baseSSSL
#endif // __SOCKET_SELECT__
/*
 * default Timeout parameters for client & server socket in seconds (-1 means infinite wait)
 */


#define __CLIENTREADTIMEOUT_MILLISECONDS__   -1
#define __CLIENTWRITETIMEOUT_MILLISECONDS__  -1

#define __SERVERSELECTTIMEOUT_MILLISECONDS__ 500
#define __SERVERREADTIMEOUT_MILLISECONDS__   -1
#define __SERVERWRITETIMEOUT_MILLISECONDS__  -1


/* ------------LDAP Authentication thru socket (vs base authentication)------------
 */
//------ Uncomment the block if LDAP is to be used

/* <Block start>
#define __USE_LDAP__            TRUE
#define __LDAP_HOSTNAME__       "199.1.1.70"
#define __LDAP_DOMAIN__         "seth-world.com"
#define __LDAP_URL__            "ldap://199.1.1.70:389"
#define __LDAP_SSLURL__         "ldaps://199.1.1.70:636"
//#define _AUTHENTICATE_          ZAuthenticate_LDAPS
<Block end>*/
//-------------End LDAP Authentication-------------------

#endif // end __NET_ACCESS_SOCKET__

/*
 * ------------End Access to network services---------------
 */


#endif // ZCONFIG_NETWORK_H

