#ifndef ZNETAUTHENTICATE_H
#define ZNETAUTHENTICATE_H
/** @file znetauthenticate.h  contains default authentication routines (system or ldap according the case) <b>
 *                        the choice of authentication routine to use is defined by ZAuthMethod_type
 */
#include <zconfig_network.h>

#include <ztoolset/zexceptionmin.h>
#include <zbasenet/znetexception.h>
#include <ztoolset/zerror.h>
#include <zbasenet/zconsolecommand.h>



enum ZAuthMethod_type : uint8_t {
    ZAUT_Nothing   = 0,     //!< Not allowed
    ZAUT_Base      = 1,     //!< {username, password} checked locally with system user base
    ZAUT_LDAP      = 2,     //!< {username, password} checked using LDAP : Username is expressed as "uid=<username> , cn=[<domain name1>,cn=<domain name ext1>....,cn=<domain ext>"
    ZAUT_Specific  = 4,      //!< a non-standard application specific routine is used
    ZAUT_Noauthentication = 0x0F //!< No authentication is done
};


ZStatus   ZAuthenticate_system(ZDataBuffer &pUsername,ZDataBuffer &pPassword);

template <class _SocketType>
ZStatus ZAuthenticate_baseS (_SocketType* pSocket,utfdescString *pAuthObject);
#ifdef __USE_LDAP__
template <class _SocketType>
ZStatus ZAuthenticate_LDAPS (_SocketType* pSocket,utfdescString *pAuthObject);
#define ___LDAP_ERROR_TYPE__ int

#endif // __USE_LDAP__


/**
 * @brief ZAuthenticate_baseS Server base authentication via Socket. (called by ZAuthenticate_baseS)
 * Protocol :  uses ZBase protocol
 *
 *  read user name
 *  read password
 *
 *  call authenticate routine
 *
 *  write ZNetException with authentication result :
 *
 *  ZS_SUCCESS if successfull authentication
 *  appropriate status if not
 *
 * @param pSocket
 * @return
 */
template <class _SocketType>
ZStatus
ZAuthenticate_baseS(_SocketType* pSocket, utf8String *pAuthObject)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
ZDataBuffer wReturn;
ZStatus     wSt;
ZNetException wNetException;
size_t wSizeRead;

    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> starting Base linux authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

    wSt=pSocket->zbaseread(wUserName);
    if (wSt==ZS_SUCCESS)
            wUserName.addTermination();
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.DataChar);
        }
    pSocket->Username = wUserName.DataChar;

    wSt=pSocket->zbaseread(wPassword);
    if (wSt==ZS_SUCCESS)
            wPassword.addTermination();
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.DataChar);
        }

    wSt=ZAuthenticate_system(wUserName,wPassword);
    if (wSt!=ZS_SUCCESS)
        {
        wNetException.setFromZException(ZException.last()) ;
        }
    else
        {
        wNetException.clear();
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Information,
                                 "User <%s>> successful authentication",
                                 wUserName.DataChar);
        wNetException.Status = ZS_SUCCESS;
        if (pAuthObject!=nullptr)  // return authentication object
            {
            pAuthObject->strnset((utf8_t*)wUserName.DataChar,wUserName.Size);
            }
        }// else
    wReturn.setData(&wNetException,sizeof(wNetException));
    wSt=pSocket->zbasewrite(wReturn);
    if (wSt==ZS_SUCCESS)
                wSt=wNetException.Status;
    return wSt;
} // ZAuthenticate_baseS

#ifdef __USE_LDAP__


#include <ldap.h>
#include<ztoolset/ztokenizer.h>
/*
 *  see zconfig.h for ldap parameters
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
ZAuthenticate_LDAPS (_SocketType* pSocket,utf8String* pAuthObject)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
//ZDataBuffer wDomain;
ZDataBuffer wReturn;
___LDAP_ERROR_TYPE__ wRet;
ZStatus     wSt;
utf8String wAuthObject;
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
                wUserName.DataChar);
        }
 /*   if (!wUserName.contains("uid=")) // error
            {
            wNetException.clear();
            wNetException.setMessage(ZS_INVVALUE,
                                     Severity_Error,
                                     "<%s> is an invalid LDAP authentication object."
                                     "Ldap authentication format is supposed to be <uid=<username>,cn=xxx,cn=xxx>...",
                                     wUserName.DataChar);

            if (__ZNETVERBOSE__)
                {
                fprintf(stdout,
                        "%s>> <%s> is an invalid LDAP authentication object.\n"
                        "Ldap authentication format is supposed to be <uid=xxxx,cn=xxx,cn=xxx>...",
                        _GET_FUNCTION_NAME_,
                        wUserName.DataChar);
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
                wPassword.DataChar);
        }

    struct berval wCredentials;
    wCredentials.bv_val=wPassword.DataChar;
    wCredentials.bv_len=wPassword.Size-1; // eliminate termination '\0'

    wLDAPHostUrl = (char*)__LDAP_URL__ ;
//    if (wLDAPHostUrl==nullptr)
//                wLDAPHostName =(char*) __LDAP_URL__;
    if (__LDAP_PORT__<0)
            wLDAPPort=LDAP_PORT;

    wRet=ldap_sasl_bind_s(ldapctrl,wUserName.DataChar,nullptr,&wCredentials,nullptr,nullptr,nullptr);
    wNetException.clear();
    if (wRet!=LDAP_SUCCESS)
        {
        LDAP_State=false;
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_AUTHREJECTED,
                              Severity_Error,
                              "ldap identification for authorization object <%s> has been rejected by ldap server.",
                              wUserName.DataChar);
        setLdap_Message_Complement(ldapctrl);
/*        strcpy(wNetException.Complement,ldap_err2string(wRet));
        wNetException.setMessage(ZS_AUTHREJECTED,
                                 Severity_Error,
                                 "ldap identification for authorization object <%s> has been rejected by ldap server.",
                                 wUserName.DataChar);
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
                             wUserName.DataChar);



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
   wRet= ldap_str2dn( wUserName.DataChar, &wDn, wFlags );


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
                      wUserName.DataChar,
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
                             wUserName.DataChar);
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

