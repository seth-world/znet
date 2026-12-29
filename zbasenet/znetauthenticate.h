#ifndef ZNETAUTHENTICATE_H
#define ZNETAUTHENTICATE_H
/** @file znetauthenticate.h  contains default base authentication routines (system or ldap according the case) <b>
 *                        the choice of authentication routine to use is defined by ZAuthMethod_type
 *
 *                        When successfull authentication returns an Authentication identifier made of a 64 bits value :
 *
 *                        user hash (32 bits) object hash (32 bits)
 *
 *  User hash :
 *      validated username
 *  Object hash :
 *      session : time stamp hash
 */
#include "config/zconfig_network.h"
#include "zbasenet/znetcommon.h"

//#include "znetdefinitions.h"


#include "ztoolset/zexceptionmin.h"
#include "ztoolset/zaierrors.h"

#include "zbasenet/znetexception.h"
#include "ztoolset/zerror.h"
#include "zbasenet/zconsolecommand.h"

#include "zbasenet/zclientsocket.h"


#include <stdint.h>

//#include "zbasenet/zsslclientsocket.h"

#include "zbasenet/zauthorizations.h"
#include "zbasenet/authid.h"

#include "ztypenet.h"       /* ZType for net domain */


//#include "zcontent/zindexedfile/zdataconversion.h"

#include "zcontent/zcontentcommon/urffield.h"


void  URFexportUint8Blockptr(uint8_t *&pOutPtr, const uint8_t *pInValue, size_t pSize);
void  URFimportUint8Blockptr(uint8_t* pOutPtr, const uint8_t*& pInValue, size_t pSize);

/* migrated to znetcommon.h
 *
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
*/



/** @brief ZAuthenticate_Functor When AuthMethod_type equals ZAUT_Specific, this static function hold the authentication process.
 *  NB: Authentication is depending on ZAuthMethod_type.
 *  It could be system (ZAUT_Base), LDAP (ZAUT_Base) , or specific, and in this latter case, ZAuthenticate_Functor must be mentionned and points to a valid authentication function.
 *
 *
 *
 *  This function must return ZS_SUCCESS when authentication is successfull or another status when not.
 *
 */
typedef ZStatus (*ZAuthenticate_Functor) (ZBaseSocket*,ZNetException&,ZArgList*, ZaiErrors* );

/** @brief ZApplicationClient_Functor For a basic server (no ssl) this static function holds net exchanges on server side due to specific application matters. */
typedef ZStatus (*ZApplicationClient_Functor)(ZBaseSocket*,ZArgList* );

/** @brief ZSSLAuthenticate_Functor @see ZAuthenticate_Functor */
//typedef ZStatus (*ZSSLAuthenticate_Functor) (ZSSLClientSocket*,utf8VaryingString*,ZArgList* );

/** @brief ZSSLApplicationClient_Functor For a SSL server, this static function holds net exchanges on server side due to specific application matters. */
//typedef ZStatus (*ZSSLApplicationClient_Functor)(ZSSLClientSocket*,ZArgList* );

typedef ZStatus (*ZRunThread) (ZArgList*);

typedef ZStatus   (*clientCancelCallback) (zbs::ZArgList*);
typedef ZStatus   (*serverCancelCallback) (void);




//#ifndef __ZCLIENTARGUMENT__
//#define __ZCLIENTARGUMENT__
struct ZClientArgument{
    ZClientArgument(ZBaseClientSocket* pSocket,ZApplicationClient_Functor pFunction, ZAuthenticate_Functor pAuthenticate,const ZAuthMethod_type pAuthType=ZAUT_BaseSystem)
    {
        AuthType= pAuthType;
        Socket=pSocket;
        ClientFunction=pFunction,
            Authenticate=pAuthenticate;  // must be nullptr unless a Specific authentication routine (ZAUT_Specific)
    }
    ZAuthMethod_type    AuthType;       //!< Authentication type
    ZBaseClientSocket*  Socket;         //!< Client socket
    ZAuthenticate_Functor       Authenticate;   //!< Authentication function : will be replaced by ZAuthentication_type
    ZApplicationClient_Functor     ClientFunction; //!< Client processing function
    ZStatus             Status;         //!< returned status from Authenticate and Function
}; // ZClientArgument

//#endif // __ZCLIENTARGUMENT__


int64_t  getUniqueAuthNumber();




template <class _SocketType>
ZStatus ZAuthenticate_baseS (_SocketType* pSocket,utf8VaryingString *pAuthObject);
#ifdef __USE_LDAP__
template <class _SocketType>
ZStatus ZAuthenticate_LDAPS (_SocketType* pSocket,utf8VaryingString *pAuthObject);
#define ___LDAP_ERROR_TYPE__ int

#endif // __USE_LDAP__

template <typename _ClientSocketType>
ZStatus ZAuthenticate_Builtin(_ClientSocketType* pSocket, bool pConsole, ZNetException &pOutZNE, ZaiErrors*   pErrorLog);

ZStatus ZAuthenticate_System(ZDataBuffer& pReadBuffer,ZNetException& pNetException, ZaiErrors*   pErrorLog);
ZStatus ZAuthenticate_Linux(utf8VaryingString &pUsername, utf8VaryingString &pPassword);

//====================Generic main authentication template function routine=======================================
/**
 * @brief Authenticate_main acquires username and password or domain, username and password if LDAP then calls appropriate routine
 *
 *      One read over network : all necessary fields must be packed in URF format (username, password [,domain] B64 encoded.
 *
 * @param pSocket           either SSL or Normal ZBaseSocket
 * @param pAuthType         Authentication process either system, LDAP or specific
 * @param pAuthObject
 * @return
 */
template <class _ClientSocketType>
ZStatus
Authenticate_main(_ClientSocketType*pSocket,
                  ZAuthMethod_type pAuthType,
                  ZStatus (*pAuthenticate) (_ClientSocketType*,ZNetException&,ZArgList*,ZaiErrors*),
                  ZArgList* pArgList,
                  ZaiErrors* pErrorLog)
{

    ZDataBuffer wBuf;
    ZNetException wNetException;

    pErrorLog->setContext("Authentication base system");


    ZStatus wSt=pSocket->zbaseread(wBuf,pErrorLog);
    if (wSt!=ZS_SUCCESS) {
        pErrorLog->logZStatus(ZAIES_Error,wSt,"Error while reading socket.");

        return wSt;
    }


    switch (pAuthType)
    {
    case ZAUT_BaseSystem:
    {
        wSt= ZAuthenticate_System(wBuf,wNetException,pErrorLog);
        break;
    }
    case ZAUT_Builtin:
    {
        wSt= ZAuthenticate_Builtin(pSocket,false,wNetException,pErrorLog);
        break;
    }
    case ZAUT_Console:
    {
        wSt= ZAuthenticate_Builtin(pSocket,true,wNetException,pErrorLog);
        break;
    }
    case ZAUT_LDAP:
    {
#ifdef __USE_LDAP__
        wSt= ZAuthenticate_LDAPS<_ClientSocketType>(pSocket,wNetException,pErrorLog);
#else
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_INVOP,
                              Severity_Fatal,
                              " ZAUT_LDAP authentication method is requested while LDAP is not available on this platform");
        pErrorLog->logZExceptionLast();
        ZException.exit_abort();
#endif
        break;
    }
    case ZAUT_Specific:
    {
        wSt= (*pAuthenticate) (pSocket,wNetException,pArgList,pErrorLog);
        break;
    }
    case ZAUT_Noauthentication:
    {
        if (__ZNETVERBOSE__)
            fprintf(stdout,
                    "%s>> no authentication requested : connection accepted\n",_GET_FUNCTION_NAME_);
        wSt= ZS_SUCCESS;
        break;
    }
    default:
    {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_INVTYPE,
                              Severity_Severe,
                              "Invalid Authentication type");
        wSt=ZS_INVTYPE;
        ZException.exit_abort();
    }
    }// switch
/*
    if (wSt!=ZS_SUCCESS) {
        wNetException.fromZException(ZException.last()) ;
    } else {
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Information,
                                 "User <%s>> successful authentication",
                                 wB64Name.decodeB64().toCChar());
        wNetException.Status = ZS_SUCCESS;
    }// else
*/


    wBuf.clear();
    wNetException._exportURF(wBuf);
    wSt=pSocket->zbasewrite(wBuf,pErrorLog);

    return wSt;
}//Authenticate_main






/**
 * @brief ZAuthenticate_base authentication method for a server
 * @param pUsername user name B64 coded
 * @param pPassword password B64 coded
 * @return
 */
ZStatus
ZAuthenticate_Linux(ZDataBuffer &pUsername,ZDataBuffer &pPassword);
#ifdef __USE_LDAP__
ZStatus
ZAuthenticate_LDAP(ZDataBuffer &pUsername,ZDataBuffer &pPassword,const char* pLDAPHostName,const int pLDAPPort);
#endif // __USE_LDAP__







ZStatus
getOneURFField(ZDataBuffer& pReadContent,utf8VaryingString& pFieldContent ,const uint8_t* &pPtr, ZaiErrors* pErrorLog);


template <typename _ClientSocketType>
ZStatus
ZAuthenticate_Builtin( _ClientSocketType* pSocket , bool pConsole , ZNetException& pOutZNE , ZaiErrors*   pErrorLog)
{
    ZDataBuffer wBuf;
    ZStatus wSt=pSocket->zbaseread(wBuf,pErrorLog);
    if (wSt!=ZS_SUCCESS) {
        pErrorLog->logZStatus(ZAIES_Error,wSt,"Error while reading socket.");

        return wSt;
    }

    const uint8_t* wPtr=wBuf.getData();
    utf8VaryingString wB64Name , wB64Pass;
    wSt=getOneURFField(wBuf,wB64Name,wPtr,pErrorLog);
    if (wSt!=ZS_SUCCESS) {
        pOutZNE.setMessage(ZS_BADUSERNAME,Severity_Error,"Invalid username <%s>",wB64Name.decodeB64());
        return wSt;
    }
    wSt=getOneURFField(wBuf,wB64Pass,wPtr,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;
    ZUser* _UserData=nullptr;
    wSt = UserArray.sessionLogin(_UserData,wB64Name,wB64Pass,pErrorLog);
    if (wSt!=ZS_SUCCESS) {
        pOutZNE.setMessage(ZS_BADPASSWORD,Severity_Error,"Invalid password.");
        return wSt;
    }
    if (!pConsole) {
        pOutZNE.setMessage(wSt,Severity_Nothing,"User <%s> has successfully been logged in.",wB64Name.decodeB64().toCChar());
        wBuf.clear();
        pOutZNE._exportURF(wBuf);
        _UserData->_exportURF(wBuf);
        pSocket->zbasewrite(wBuf);

        return wSt;
    }

    if ((_UserData->_UserPrivileges & UPRIV_Administrator ) == UPRIV_Administrator) {

    }

    if (wSt==ZS_SUCCESS) {
        pOutZNE.setMessage(wSt,Severity_Nothing,"User <%s> has successfully been logged in.",wB64Name.decodeB64().toCChar());
    }
    return wSt;
}

ZStatus ZAuthenticate_System(ZDataBuffer& pReadBuffer,ZNetException& pNetException, ZaiErrors*   pErrorLog);





/**
 * @brief ZAuthenticate_baseS Server base authentication via Socket. (called by ZAuthenticate_baseS)
 * Protocol :  uses ZBase protocol
 *
 *  One Read get user name AND  password
 *
 *  exchanged data must be URF format of utf8VaryingString, B64 encoded
 *
 *  call authenticate routine using B64 encoded values
 *
 * BEHAVIOR :
 *
 *  socket error
 *      connection is cancelled
 *      server log mentions error
 *  input format is invalid : not URF, not appropriate data structure (utf8Varying string or ZDataBuffer expected )
 *      connection is cancelled
 *      server log mentions error
 *
 *  user name invalid :
 *      write back
 *          Autorization object set to invalid (URF format)
 *          ZNetException                      (URF format)
 *      connection is cancelled
 *      server log mentions ZNetException
 *  password invalid :
 *      write back ZNetException
 *          Autorization object set to invalid (URF format)
 *          ZNetException                      (URF format)
 *      connection is cancelled
 *      server log mentions ZNetException
 *
 * @param pSocket (of type template class)
 * @return
 *  ZS_SUCCESS if successfull authentication
 *  appropriate status if not successfull
 *
 *  Linux returned error status
 *      ZS_ACCESSRIGHTS : no access rights to system shadow database
 *      ZS_AUTHREJECTED : Authentication is rejected : either user name does not exist, or password is invalid
 *      ZS_FILEERROR : an error occurred on authorization file(s)
 *
 */
template <class _SocketType>
ZStatus
ZAuthenticate_baseS(_SocketType* pSocket, ZaiErrors*   pErrorLog=nullptr)
{
utf8VaryingString wUserName;
utf8VaryingString wPassword;
ZDataBuffer wReturn;
ZStatus     wSt;
ZNetException wNetException;

ZDataBuffer wReadBuf;
URFField    wURFField;

ZDataBuffer         wDataZdb;

    if (pErrorLog==nullptr) {
        fprintf(stdout,"ZAuthenticate_baseS-F-NULLPTR ErrorLog cannot be nullptr.\n");
        abort();
    }


    if (__ZNETVERBOSE__)
        {
        pErrorLog->textLog("starting Base linux authentication protocol sequence using socket connection");
//          fprintf(stdout,"%s>> starting Base linux authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

    wSt=pSocket->zbaseread(wReadBuf);
    if (wSt!=ZS_SUCCESS) {
        pErrorLog->logZStatus(ZAIES_Error,wSt,"Error while reading socket.");
        return wSt;
    }
    const uint8_t* wPtr =(const uint8_t*) wReadBuf.getData();
    wSt=wURFField.setFromPtr(wReadBuf,wPtr,pErrorLog);
    if ((wSt!=ZS_SUCCESS)&&(wSt!=ZS_FOUND)) { /* read data is not URF formatted */
        pErrorLog->logZStatus(ZAIES_Error,wSt,"User name data is not URF formatted. URF header not found.");
        return wSt;
    }
    switch (wURFField.ZType)
    {
    case ZType_Utf8VaryingString:
        wUserName._importURF(wPtr);          /* URF import for utf8VaryingString */
//        wUserName = wDataStr.decodeB64();   /* No B64 decoding Keep encoded  */
        break;
    case ZType_Blob:
        wDataZdb._importURF(wPtr);          /* URF import for ZDataBuffer */
        wUserName.strnset(wDataZdb.Data,wDataZdb.Size); /* assuming content is utf8_t B64 encoded */
//        wUserName = wDataZdb.uncryptB64();  /* No B64 decoding Keep encoded  */
        break;
    default:
        pErrorLog->logZStatus(ZAIES_Error,ZS_INVTYPE,"Invalid user name URF format. ZType %s not supported for this function.",decode_ZType(wURFField.ZType));
        return ZS_INVTYPE;
    }


    /* password */

    wSt=wURFField.setFromPtr(wReadBuf,wPtr,pErrorLog);
    if ((wSt!=ZS_SUCCESS)&&(wSt!=ZS_FOUND)) { /* read data is not URF formatted or end of data */
        pErrorLog->logZStatus(ZAIES_Error,wSt,"Password data is not URF formatted. URF header not found.");
        return wSt;
    }
    switch (wURFField.ZType)
    {
    case ZType_Utf8VaryingString:
        wPassword._importURF(wPtr);   /* URF import for utf8VaryingString. content is still B64 encoded */
 //       wPassword = wDataStr.decodeB64();   //* No B64 decoding Keep encoded */
        break;
    case ZType_Blob:
        wDataZdb._importURF(wPtr);     /* URF import for ZDataBuffer. content is still B64 encoded  */
        wPassword.strnset(wDataZdb.Data,wDataZdb.Size); /* assuming content is utf8_t B64 encoded */
 //       wPassword = wDataZdb.uncryptB64();  /* No B64 decoding Keep encoded */
        break;
    default:
        pErrorLog->logZStatus(ZAIES_Error,ZS_INVTYPE,"Invalid password URF format. ZType %s not supported for this function.",decode_ZType(wURFField.ZType));
        return ZS_INVTYPE;
    }



    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.toCChar());
        }



//    pSocket->Username = wUserName.Data;
/*
    wSt=pSocket->zbaseread(wPassword);
    if (wSt==ZS_SUCCESS)
            wPassword.addTermination();
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.Data);
        }
*/
    wSt=ZAuthenticate_Linux(wUserName,wPassword);
    if (wSt!=ZS_SUCCESS) {
        wNetException.fromZException(ZException.last()) ;
    } else {
        wNetException.clear();
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Information,
                                 "User <%s>> successful authentication",
                                 wUserName.Data);
        wNetException.Status = ZS_SUCCESS;
        /*
        if (pAuthObject!=nullptr)  // return authentication object
            {
            pAuthObject->strnset((utf8_t*)wUserName.Data,wUserName.strlen());
            }
        */
        }// else
    wReturn.setData(&wNetException,sizeof(wNetException));
    wSt=pSocket->zbasewrite(wReturn);
    if (wSt==ZS_SUCCESS)
                wSt=wNetException.Status;
    return wSt;
} // ZAuthenticate_baseS



ZStatus
ZAuthenticate_baseZSocket(zbs::ZBaseClientSocket* pSocket, utf8VaryingString *pAuthObject, ZaiErrors *pErrorLog);

void URFsetUint8Blockptr(uint8_t *pOutPtr, const uint8_t *&pInValue, size_t pSize);


#ifdef __USE_LDAP__


#include <ldap.h>
#include<ztoolset/ztokenizer.h>
/*
 *  see config/zconfig_network.h for ldap parameters
 */
#ifndef __LDAP_PORT__
#define __LDAP_PORT__       LDAP_PORT
#endif
#ifndef __LDAP_HOSTNAME__
#define __LDAP_HOSTNAME__  "127.1.1.1"
#endif
#ifndef __LDAP_URL__
#define __LDAP_URL__  "127.1.1.1:2387"
#endif

void setLdap_Message_Complement (LDAP *pLdapCtrl);




static LDAP *ldapctrl;
static bool LDAP_State=false;

/**
 * @brief ZAuthenticate_LDAPS gets information from given socket to authenticate from LDAP (standard routine ZAuthenticate_LDAP)
 *
 * Protocol
 *  read Domain
 *  read user name
 *  read password
 *
 *  write authentication resulting status
 *
 *
 * @param pSocket socket to get information from
 * @return a ZStatus set to ZS_SUCCESS if successfull authentication
 */
template <class _SocketType>
ZStatus
ZAuthenticate_LDAPS (_SocketType* pSocket,utf8VaryingString* pAuthObject)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
//ZDataBuffer wDomain;
ZDataBuffer wReturn;
___LDAP_ERROR_TYPE__ wRet;
ZStatus     wSt;
utf8VaryingString wAuthObject;
ZTokenizer wTokenizer;
ZConsoleCommand_type wZCMD;
ZNetException wNetException;
char wUserMail[50];
int wLDAPPort = __LDAP_PORT__;
char* wLDAPHostUrl=nullptr;
LDAPURLDesc wDesc;

    memset(wUserMail,0,50);

    memset(&wDesc,0,sizeof(wDesc));
    wDesc.lud_scheme="ldap";
    wDesc.lud_scope=LDAP_SCOPE_BASE;
    wDesc.lud_host = __LDAP_HOSTNAME__;
    wDesc.lud_port = __LDAP_PORT__;

if (!LDAP_State)
    {
    int wLdapStatus=0;
    int wProtocol=LDAP_VERSION3;
    wLDAPHostUrl=__LDAP_URL__;

    wLDAPHostUrl=ldap_url_desc2str(&wDesc);

    fprintf(stdout,"%s>> initializing connection with LDAP server <%s>\n",
            _GET_FUNCTION_NAME_,
            wLDAPHostUrl);
    if ( (wLdapStatus = ldap_initialize(&ldapctrl,wLDAPHostUrl)) !=LDAP_SUCCESS )
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_LDAPFAIL,
                              Severity_Fatal,
                              "Ldap failed to initialize");
        setLdap_Message_Complement(ldapctrl);

        ZException.exit_abort();
        }
        if((wRet =ldap_set_option(ldapctrl, LDAP_OPT_PROTOCOL_VERSION, &wProtocol) )!= LDAP_OPT_SUCCESS)
            {
            ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_LDAPFAIL,
                                  Severity_Fatal,
                                  "Can not set LDAP_OPT_PROTOCOL_VERSION %d\n", wProtocol);
            setLdap_Message_Complement(ldapctrl);
            wRet=ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
            ZException.exit_abort();
            }
    LDAP_State=true;
    } // !LDAP_State


    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> starting LDAP authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

    if ((wSt=pSocket->zread(wUserName))!=ZS_SUCCESS)
                                            return wSt;
    wUserName.decodeB64();
    wUserName.addTermination();

    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got user identification <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.Data);
        }
 /*   if (!wUserName.contains("uid=")) // error
            {
            wNetException.clear();
            wNetException.setMessage(ZS_INVVALUE,
                                     Severity_Error,
                                     "<%s> is an invalid LDAP authentication object."
                                     "Ldap authentication format is supposed to be <uid=<username>,cn=xxx,cn=xxx>...",
                                     wUserName.Data);

            if (__ZNETVERBOSE__)
                {
                fprintf(stdout,
                        "%s>> <%s> is an invalid LDAP authentication object.\n"
                        "Ldap authentication format is supposed to be <uid=xxxx,cn=xxx,cn=xxx>...",
                        _GET_FUNCTION_NAME_,
                        wUserName.Data);
                }
            return ZS_AUTHREJECTED;
            }
*/

    if ((wSt=pSocket->zread(wPassword))!=ZS_SUCCESS)
                    return wSt;

    wPassword.decodeB64();
    wPassword.addConditionalTermination();
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.Data);
        }

    struct berval wCredentials;
    wCredentials.bv_val=wPassword.Data;
    wCredentials.bv_len=wPassword.Size-1; // eliminate termination '\0'

    wLDAPHostUrl = (char*)__LDAP_URL__ ;
//    if (wLDAPHostUrl==nullptr)
//                wLDAPHostName =(char*) __LDAP_URL__;
    if (__LDAP_PORT__<0)
            wLDAPPort=LDAP_PORT;

    wRet=ldap_sasl_bind_s(ldapctrl,wUserName.Data,nullptr,&wCredentials,nullptr,nullptr,nullptr);
    wNetException.clear();
    if (wRet!=LDAP_SUCCESS)
        {
        LDAP_State=false;
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_AUTHREJECTED,
                              Severity_Error,
                              "ldap identification for authorization object <%s> has been rejected by ldap server.",
                              wUserName.Data);
        setLdap_Message_Complement(ldapctrl);
/*        strcpy(wNetException.Complement,ldap_err2string(wRet));
        wNetException.setMessage(ZS_AUTHREJECTED,
                                 Severity_Error,
                                 "ldap identification for authorization object <%s> has been rejected by ldap server.",
                                 wUserName.Data);
*/
        wNetException.setFromZException(ZException.last());

        ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);

        wReturn.setData(&wNetException,sizeof(wNetException));
        pSocket->zwrite(wReturn);
        return ZS_AUTHREJECTED;
        }
    wNetException.clear();
    wNetException.setMessage(ZS_SUCCESS,
                             Severity_Information,
                             "ldap identification for authorization object <%s> has been accepted by ldap server.",
                             wUserName.Data);



/*
typedef struct ldap_ava {
char *la_attr;
struct berval *la_value;
unsigned la_flags;
} LDAPAVA;

typedef LDAPAVA** LDAPRDN;
typedef LDAPRDN* LDAPDN;
*/
    wTokenizer=wUserName;
    wTokenizer.tokenize(" .=\r\n");
    for (long wi=0;wi<wTokenizer.Tokens.size();wi++)
                        if (!strcmp(wTokenizer.Tokens[wi],"uid"))
                                    {
                                    wAuthObject = wTokenizer.Tokens[wi+1];
                                    pAuthObject->strset(wTokenizer.Tokens[wi+1]);
                                    break;
                                    }


    unsigned wFlags =  	LDAP_DN_FORMAT_LDAPV3 | LDAP_AVA_STRING;
    LDAPDN wDn;
   wRet= ldap_str2dn( wUserName.Data, &wDn, wFlags );


   ldap_dnfree( wDn );

/* search for attribute : uid & email  */

   LDAPMessage* wLapdMsg=nullptr;
   BerElement* wBer=nullptr;
   BerElement** wBerPtr=&wBer;
   int wi=0;

   berval** wAttrValues=nullptr;

   LDAPMessage* wSearchResult=nullptr;
   const char*wFilter="(objectClass=*)";

   char* wAttrName=nullptr;
//   const char* wFilter =  "(&(objectclass=person)(cn=&s))(&(objectclass=person)(uid=*))";
   const char* wAttributes[4];

       wAttributes[0] = "cn";
       wAttributes[1] = "mail";
       wAttributes[2] = "uid";
       wAttributes[3] = NULL;

struct timeval wLdapTimeout;
    wLdapTimeout.tv_sec = 10;
    wLdapTimeout.tv_usec = 0;

   wRet=
   ldap_search_ext_s (ldapctrl,
                      wUserName.Data,
                      LDAP_SCOPE_BASE,// search only the object level to get its attributes
                      wFilter,
                      (char **)wAttributes,
                      0,                // get both attributes and values
                      nullptr,          // no serverctrls
                      nullptr,          // no clientctrls
                      &wLdapTimeout,    // timeout
                      0,                // no limit for entry number
                      &wSearchResult);
/*
       LDAP			*ld,
       LDAP_CONST char	*base,
       int				scope,
       LDAP_CONST char	*filter,
       char			**attrs,
       int				attrsonly,
       LDAPControl		**serverctrls,
       LDAPControl		**clientctrls,
       struct timeval	*timeout,
       int				sizelimit,
       LDAPMessage		**res ));
*/

   if (wRet!=LDAP_SUCCESS)
       {
       ZException.setMessage(_GET_FUNCTION_NAME_,
                             ZS_LDAPFAIL,
                             Severity_Error,
                             "search for ldap user's attribute failed.",
                             wUserName.Data);
       setLdap_Message_Complement(ldapctrl);
       ZException.printLastUserMessage(stderr);
       }

   wAttrName=ldap_first_attribute(ldapctrl,
                             wSearchResult,
                             wBerPtr);
   if (wAttrName==nullptr)
                goto ZAuthenticate_LDAPS_end;

   wAuthObject="Authenticated";
   while((wAttrName!=nullptr)&&(wi<2))
    {
    wAttrValues=ldap_get_values_len(ldapctrl,wSearchResult,wAttrName);
    if (!strncasecmp(wAttrName,"uid",5))
                        {
                        memmove(wAuthObject.content,wAttrValues[0]->bv_val,wAttrValues[0]->bv_len);
                        wAuthObject.content[wAttrValues[0]->bv_len]='\0';
                        pAuthObject->strset(wTokenizer.Tokens[wi+1]);
                        ldap_memfree((*wAttrValues)->bv_val);
                        wi++;
                        }
    else
    if (!strncasecmp(wAttrName,"mail",6))
                {
                size_t wLen = (*wAttrValues)->bv_len;
                if (wLen>49)
                        wLen=49;
                memmove(wUserMail,(*wAttrValues)->bv_val,wLen);
                wAttrName=ldap_next_attribute(ldapctrl,
                                          wSearchResult,
                                          wBer);
                wUserMail[wLen]='\0';
                ldap_memfree((*wAttrValues)->bv_val);
                wi++;
                }

    }

   fprintf (stdout,"%s> found user attributes : uid=<%s> mail=<%s>\n",
            _GET_FUNCTION_NAME_,
            wAuthObject.toString(),
            wUserMail);
ZAuthenticate_LDAPS_end:
    if (wSearchResult!=nullptr)
                ldap_memfree(wSearchResult);
    if (wBer!=nullptr)
                ldap_memfree(wBer);
   wReturn.setData(& wNetException,sizeof(wNetException));
   wSt=pSocket->zwrite(wReturn);

   ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
   LDAP_State=false;
   return wSt;
} // ZAuthenticate_LDAPS

/* Deprecated : uses socket access while it is done in callee routine */
template <class _SocketType>
ZStatus
ZAuthenticate_LDAPS_OLD (_SocketType* pSocket,utf8VaryingString* pAuthObject)
{
    ZDataBuffer wUserName;
    ZDataBuffer wPassword;
    //ZDataBuffer wDomain;
    ZDataBuffer wReturn;
    ___LDAP_ERROR_TYPE__ wRet;
    ZStatus     wSt;
    utf8VaryingString wAuthObject;
    ZTokenizer wTokenizer;
    ZConsoleCommand_type wZCMD;
    ZNetException wNetException;
    char wUserMail[50];
    int wLDAPPort = __LDAP_PORT__;
    char* wLDAPHostUrl=nullptr;
    LDAPURLDesc wDesc;

    memset(wUserMail,0,50);

    memset(&wDesc,0,sizeof(wDesc));
    wDesc.lud_scheme="ldap";
    wDesc.lud_scope=LDAP_SCOPE_BASE;
    wDesc.lud_host = __LDAP_HOSTNAME__;
    wDesc.lud_port = __LDAP_PORT__;

    if (!LDAP_State)
    {
        int wLdapStatus=0;
        int wProtocol=LDAP_VERSION3;
        wLDAPHostUrl=__LDAP_URL__;

        wLDAPHostUrl=ldap_url_desc2str(&wDesc);

        fprintf(stdout,"%s>> initializing connection with LDAP server <%s>\n",
                _GET_FUNCTION_NAME_,
                wLDAPHostUrl);
        if ( (wLdapStatus = ldap_initialize(&ldapctrl,wLDAPHostUrl)) !=LDAP_SUCCESS )
        {
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_LDAPFAIL,
                                  Severity_Fatal,
                                  "Ldap failed to initialize");
            setLdap_Message_Complement(ldapctrl);

            ZException.exit_abort();
        }
        if((wRet =ldap_set_option(ldapctrl, LDAP_OPT_PROTOCOL_VERSION, &wProtocol) )!= LDAP_OPT_SUCCESS)
        {
            ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
            ZException.setMessage(_GET_FUNCTION_NAME_,
                                  ZS_LDAPFAIL,
                                  Severity_Fatal,
                                  "Can not set LDAP_OPT_PROTOCOL_VERSION %d\n", wProtocol);
            setLdap_Message_Complement(ldapctrl);
            wRet=ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
            ZException.exit_abort();
        }
        LDAP_State=true;
    } // !LDAP_State


    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,"%s>> starting LDAP authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
    }

    if ((wSt=pSocket->zread(wUserName))!=ZS_SUCCESS)
        return wSt;
    wUserName.decodeB64();
    wUserName.addTermination();

    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> got user identification <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.Data);
    }
    /*   if (!wUserName.contains("uid=")) // error
            {
            wNetException.clear();
            wNetException.setMessage(ZS_INVVALUE,
                                     Severity_Error,
                                     "<%s> is an invalid LDAP authentication object."
                                     "Ldap authentication format is supposed to be <uid=<username>,cn=xxx,cn=xxx>...",
                                     wUserName.Data);

            if (__ZNETVERBOSE__)
                {
                fprintf(stdout,
                        "%s>> <%s> is an invalid LDAP authentication object.\n"
                        "Ldap authentication format is supposed to be <uid=xxxx,cn=xxx,cn=xxx>...",
                        _GET_FUNCTION_NAME_,
                        wUserName.Data);
                }
            return ZS_AUTHREJECTED;
            }
*/

    if ((wSt=pSocket->zread(wPassword))!=ZS_SUCCESS)
        return wSt;

    wPassword.decodeB64();
    wPassword.addConditionalTermination();
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.Data);
    }

    struct berval wCredentials;
    wCredentials.bv_val=wPassword.Data;
    wCredentials.bv_len=wPassword.Size-1; // eliminate termination '\0'

    wLDAPHostUrl = (char*)__LDAP_URL__ ;
    //    if (wLDAPHostUrl==nullptr)
    //                wLDAPHostName =(char*) __LDAP_URL__;
    if (__LDAP_PORT__<0)
        wLDAPPort=LDAP_PORT;

    wRet=ldap_sasl_bind_s(ldapctrl,wUserName.Data,nullptr,&wCredentials,nullptr,nullptr,nullptr);
    wNetException.clear();
    if (wRet!=LDAP_SUCCESS)
    {
        LDAP_State=false;
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_AUTHREJECTED,
                              Severity_Error,
                              "ldap identification for authorization object <%s> has been rejected by ldap server.",
                              wUserName.Data);
        setLdap_Message_Complement(ldapctrl);
        /*        strcpy(wNetException.Complement,ldap_err2string(wRet));
        wNetException.setMessage(ZS_AUTHREJECTED,
                                 Severity_Error,
                                 "ldap identification for authorization object <%s> has been rejected by ldap server.",
                                 wUserName.Data);
*/
        wNetException.setFromZException(ZException.last());

        ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);

        wReturn.setData(&wNetException,sizeof(wNetException));
        pSocket->zwrite(wReturn);
        return ZS_AUTHREJECTED;
    }
    wNetException.clear();
    wNetException.setMessage(ZS_SUCCESS,
                             Severity_Information,
                             "ldap identification for authorization object <%s> has been accepted by ldap server.",
                             wUserName.Data);



    /*
typedef struct ldap_ava {
char *la_attr;
struct berval *la_value;
unsigned la_flags;
} LDAPAVA;

typedef LDAPAVA** LDAPRDN;
typedef LDAPRDN* LDAPDN;
*/
    wTokenizer=wUserName;
    wTokenizer.tokenize(" .=\r\n");
    for (long wi=0;wi<wTokenizer.Tokens.size();wi++)
        if (!strcmp(wTokenizer.Tokens[wi],"uid"))
        {
            wAuthObject = wTokenizer.Tokens[wi+1];
            pAuthObject->strset(wTokenizer.Tokens[wi+1]);
            break;
        }


    unsigned wFlags =  	LDAP_DN_FORMAT_LDAPV3 | LDAP_AVA_STRING;
    LDAPDN wDn;
    wRet= ldap_str2dn( wUserName.Data, &wDn, wFlags );


    ldap_dnfree( wDn );

    /* search for attribute : uid & email  */

    LDAPMessage* wLapdMsg=nullptr;
    BerElement* wBer=nullptr;
    BerElement** wBerPtr=&wBer;
    int wi=0;

    berval** wAttrValues=nullptr;

    LDAPMessage* wSearchResult=nullptr;
    const char*wFilter="(objectClass=*)";

    char* wAttrName=nullptr;
    //   const char* wFilter =  "(&(objectclass=person)(cn=&s))(&(objectclass=person)(uid=*))";
    const char* wAttributes[4];

    wAttributes[0] = "cn";
    wAttributes[1] = "mail";
    wAttributes[2] = "uid";
    wAttributes[3] = NULL;

    struct timeval wLdapTimeout;
    wLdapTimeout.tv_sec = 10;
    wLdapTimeout.tv_usec = 0;

    wRet=
        ldap_search_ext_s (ldapctrl,
                          wUserName.Data,
                          LDAP_SCOPE_BASE,// search only the object level to get its attributes
                          wFilter,
                          (char **)wAttributes,
                          0,                // get both attributes and values
                          nullptr,          // no serverctrls
                          nullptr,          // no clientctrls
                          &wLdapTimeout,    // timeout
                          0,                // no limit for entry number
                          &wSearchResult);
    /*
       LDAP			*ld,
       LDAP_CONST char	*base,
       int				scope,
       LDAP_CONST char	*filter,
       char			**attrs,
       int				attrsonly,
       LDAPControl		**serverctrls,
       LDAPControl		**clientctrls,
       struct timeval	*timeout,
       int				sizelimit,
       LDAPMessage		**res ));
*/

    if (wRet!=LDAP_SUCCESS)
    {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_LDAPFAIL,
                              Severity_Error,
                              "search for ldap user's attribute failed.",
                              wUserName.Data);
        setLdap_Message_Complement(ldapctrl);
        ZException.printLastUserMessage(stderr);
    }

    wAttrName=ldap_first_attribute(ldapctrl,
                                     wSearchResult,
                                     wBerPtr);
    if (wAttrName==nullptr)
        goto ZAuthenticate_LDAPS_end;

    wAuthObject="Authenticated";
    while((wAttrName!=nullptr)&&(wi<2))
    {
        wAttrValues=ldap_get_values_len(ldapctrl,wSearchResult,wAttrName);
        if (!strncasecmp(wAttrName,"uid",5))
        {
            memmove(wAuthObject.content,wAttrValues[0]->bv_val,wAttrValues[0]->bv_len);
            wAuthObject.content[wAttrValues[0]->bv_len]='\0';
            pAuthObject->strset(wTokenizer.Tokens[wi+1]);
            ldap_memfree((*wAttrValues)->bv_val);
            wi++;
        }
        else
            if (!strncasecmp(wAttrName,"mail",6))
            {
                size_t wLen = (*wAttrValues)->bv_len;
                if (wLen>49)
                    wLen=49;
                memmove(wUserMail,(*wAttrValues)->bv_val,wLen);
                wAttrName=ldap_next_attribute(ldapctrl,
                                                wSearchResult,
                                                wBer);
                wUserMail[wLen]='\0';
                ldap_memfree((*wAttrValues)->bv_val);
                wi++;
            }

    }

    fprintf (stdout,"%s> found user attributes : uid=<%s> mail=<%s>\n",
            _GET_FUNCTION_NAME_,
            wAuthObject.toString(),
            wUserMail);
ZAuthenticate_LDAPS_end:
    if (wSearchResult!=nullptr)
        ldap_memfree(wSearchResult);
    if (wBer!=nullptr)
        ldap_memfree(wBer);
    wReturn.setData(& wNetException,sizeof(wNetException));
    wSt=pSocket->zwrite(wReturn);

    ldap_unbind_ext_s(ldapctrl,nullptr,nullptr);
    LDAP_State=false;
    return wSt;
} // ZAuthenticate_LDAPS


#endif //__USE_LDAP__

#endif // ZNETAUTHENTICATE_H

