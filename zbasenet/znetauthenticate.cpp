#ifndef ZAUTHENTICATE_CPP
#define ZAUTHENTICATE_CPP

#include <zbasenet/znetauthenticate.h>
#ifdef __USE_LDAP__

#endif // __USE_LDAP__

//------------Standard authentication routines---------------------------------------

#ifdef __USE_LINUX__

#include <pwd.h>
#include <unistd.h>
#include <shadow.h>
#include <set>


std::set<uint64_t> AuthNumberList;


/**
 * @brief ZAuthenticate_Linux Linux authentication method for a server using base linux authentication methods
 *
 *  Nota Bene : if no password has been defined for this user, then it is assumed that access is free for this user.
 *
 *  Authentication si made using standard base linux authentication environment :
 * - user base <pwd>
 * - shadow user base <shadow>
 *
 * It uses crypt() standard function in order to encode given password to appropriate format.
 * Reminder: password is stored using $<x>$<coded password>
 * where <x> is a number representing the coding method.
 *
 * As shadow is protected and only accessible by root users, it may induce an access right violation if it is not accessed from the appropriate user/group.
 *
 *
 * @param[in] pUsername user name B64 coded
 * @param[in] pPassword password B64 coded
 * @return a ZStatus with the following values :
 * ZS_SUCCESS : Authentication is successful
 * ZS_ACCESSRIGHTS : no access rights to system shadow database
 * ZS_AUTHREJECTED : Authentication is rejected : either user name does not exist, or password is invalid
 * ZS_FILEERROR : an error occurred on authorization file(s)
 */
ZStatus
ZAuthenticate_Linux(utf8VaryingString &pUsername,utf8VaryingString &pPassword)
{

struct passwd  wUsercontent;
struct passwd*  wUsercontent_ptr=nullptr;
struct spwd    wSUsercontent;
struct spwd*   wSUsercontent_ptr;
int wRet=0;
char wBuffer[500];

char *          wPasswordUserBase;
char *          wPassword;


    pUsername.decodeB64();
    pPassword.decodeB64();

    errno=0;
    int werrno=0;
    while (true)
    {
        wRet=getspnam_r((const char*)pUsername.toCChar(), &wSUsercontent, wBuffer, 500,&wSUsercontent_ptr);
//    wSUsercontent=getspnam(pUsername.Data);
    if (wRet==0) // function call has been OK
        {
        werrno=errno;
        if (wSUsercontent_ptr!=nullptr) {    // user name has been found

            if (__ZNETVERBOSE__) {
                    fprintf (stdout,"%s>>getspnam got user spwd structure for user <%s>\n",
                             _GET_FUNCTION_NAME_,
                             wSUsercontent.sp_namp);
            }

            wPasswordUserBase = wSUsercontent.sp_pwdp ;
            break;
        }
        if (errno==EACCES)  { // LINUX : if return is nullptr and noaccess : access right problem
            ZException.getErrno (-1,
                            _GET_FUNCTION_NAME_,
                            ZS_ACCESSRIGHTS,
                            Severity_Fatal,
                            "Not enough access rights to access system shadow user base");
            if (__ZNETVERBOSE__)
                    fprintf (stderr,"%s>> No access rights for getting spwd structure for user <%s>\n",_GET_FUNCTION_NAME_,pUsername.toCChar());

            return ZS_ACCESSRIGHTS;
        }
// up to here call to getspnam_r is correct (spwd is in use) but wSUsercontent_ptr is nullptr : means user not found is base

        ZException.getErrno(errno,
                       _GET_FUNCTION_NAME_,
                       ZS_AUTHREJECTED,
                       Severity_Error,
                       "Invalid username <%s>. Not found in system users base",pUsername.toString());
        if (__ZNETVERBOSE__)
                fprintf (stderr,"%s>> Invalid username <%s>. Not found in system users base\n",
                         _GET_FUNCTION_NAME_,
                         pUsername.toString());

        return ZS_AUTHREJECTED;
        }// if successfull call (wRet==0)

    // try to getpwnam

//       wUsercontent = getpwnam(pUsername.Data);
       wRet = getpwnam_r((const char*)pUsername.toCChar(),&wUsercontent,wBuffer,500,&wUsercontent_ptr);
       if (wRet!=0) {
           ZException.getErrno(wRet,        // wRet is set to errno  in getpwnam_r
                          _GET_FUNCTION_NAME_,
                          ZS_FILEERROR,
                          Severity_Fatal,
                          "Error while accessing user management files.Neither getspnam_r nor getpwnam_r are working. Aborting.");

            ZException.exit_abort();
       }
       if (wUsercontent_ptr==nullptr)  {
           ZException.getErrno(errno,
                          _GET_FUNCTION_NAME_,
                          ZS_AUTHREJECTED,
                          Severity_Error,
                          "Invalid username <%s>. Not found in system users base",pUsername.toString());
           if (__ZNETVERBOSE__)
                   fprintf (stderr,"%s>> Invalid username <%s>. Not found in system users base\n",
                            _GET_FUNCTION_NAME_,
                            pUsername.toString());
           return ZS_AUTHREJECTED;
       } // nullptr
       wPasswordUserBase = wUsercontent.pw_passwd;
       break;
    }// while true

    if (__ZNETVERBOSE__)
             fprintf(stdout,"%s>> crypting passord\n",_GET_FUNCTION_NAME_);
    wPassword = crypt((const char*)pPassword.toCChar(), wPasswordUserBase);
    pPassword.clear(); // ASAP clear password in text format
    if (__ZNETVERBOSE__)
             fprintf(stdout,"%s>> comparing passords\n",_GET_FUNCTION_NAME_);
    if (strcmp(wPasswordUserBase,wPassword)==0) {
        if (__ZNETVERBOSE__) {
            fprintf (stdout,"%s>> User authentication successfull\n",_GET_FUNCTION_NAME_);
        }
        return ZS_SUCCESS;
    }

    ZException.setMessage(_GET_FUNCTION_NAME_,
                          ZS_AUTHREJECTED,
                          Severity_Error,
                          "User <%s> authentication rejected",pUsername.toCChar());

    if (__ZNETVERBOSE__) {
        fprintf (stdout,"%s>> User <%s> authentication rejected\n",_GET_FUNCTION_NAME_,pUsername.toCChar());
    }
    return ZS_AUTHREJECTED ;
} // ZAuthenticate_base



ZStatus
ZAuthenticate_system_old(ZDataBuffer &pUsername,ZDataBuffer &pPassword)
{

    struct passwd  wUsercontent;
    struct passwd*  wUsercontent_ptr=nullptr;
    struct spwd    wSUsercontent;
    struct spwd*   wSUsercontent_ptr;
    int wRet=0;
    char wBuffer[500];

    char *          wPasswordUserBase;
    char *          wPassword;


    pUsername.uncryptB64();
    pPassword.uncryptB64();

    errno=0;
    int werrno=0;
    while (true)
    {
        wRet=getspnam_r((const char*)pUsername.Data, &wSUsercontent, wBuffer, 500,&wSUsercontent_ptr);
        //    wSUsercontent=getspnam(pUsername.Data);
        if (wRet==0) // function call has been OK
        {
            werrno=errno;
            if (wSUsercontent_ptr!=nullptr) // user name has been found
            {
                if (__ZNETVERBOSE__)

                fprintf (stdout,"%s>>getspnam got user spwd structure for user <%s>\n",
                        _GET_FUNCTION_NAME_,
                        wSUsercontent.sp_namp);
                wPasswordUserBase = wSUsercontent.sp_pwdp ;
                break;
            }
            if (errno==EACCES)  // if return is nullptr and noaccess : access right problem
            {

                ZException.getErrno (-1,
                                    _GET_FUNCTION_NAME_,
                                    ZS_ACCESSRIGHTS,
                                    Severity_Fatal,
                                    "Not enough access rights to access system shadow user base");
                if (__ZNETVERBOSE__)
                    fprintf (stderr,"%s>> No access rights for getting spwd structure for user <%s>\n",_GET_FUNCTION_NAME_,pUsername.toString());

                return ZS_ACCESSRIGHTS;
            }
            // up to here call to getspnam_r is correct (spwd is in use) but wSUsercontent_ptr is nullptr : means user not found is base

            ZException.getErrno(errno,
                                _GET_FUNCTION_NAME_,
                                ZS_AUTHREJECTED,
                                Severity_Error,
                                "Invalid username <%s>. Not found in system users base",pUsername.toString());
            if (__ZNETVERBOSE__)
                fprintf (stderr,"%s>> Invalid username <%s>. Not found in system users base\n",
                        _GET_FUNCTION_NAME_,
                        pUsername.toString());

            return ZS_AUTHREJECTED;
        }// if successfull call (wRet==0)

        // try to getpwnam

        //       wUsercontent = getpwnam(pUsername.Data);
        wRet = getpwnam_r((const char*)pUsername.Data,&wUsercontent,wBuffer,500,&wUsercontent_ptr);
        if (wRet!=0)
        {
            ZException.getErrno(wRet,        // wRet is set to errno  in getpwnam_r
                                _GET_FUNCTION_NAME_,
                                ZS_FILEERROR,
                                Severity_Fatal,
                                "Error while accessing user management files.Neither getspnam_r nor getpwnam_r are working. Aborting.");

            ZException.exit_abort();
        }
        if (wUsercontent_ptr==nullptr)
        {
            ZException.getErrno(errno,
                                _GET_FUNCTION_NAME_,
                                ZS_AUTHREJECTED,
                                Severity_Error,
                                "Invalid username <%s>. Not found in system users base",pUsername.toString());
            if (__ZNETVERBOSE__)
                fprintf (stderr,"%s>> Invalid username <%s>. Not found in system users base\n",
                        _GET_FUNCTION_NAME_,
                        pUsername.toString());
            return ZS_AUTHREJECTED;
        } // nullptr
        wPasswordUserBase = wUsercontent.pw_passwd;
        break;
    }// while true

    if (__ZNETVERBOSE__)
        fprintf(stdout,"%s>> crypting passord\n",_GET_FUNCTION_NAME_);
    wPassword = crypt((const char*)pPassword.Data, wPasswordUserBase);
    pPassword.clear(); // ASAP clear password in text format
    if (__ZNETVERBOSE__)
        fprintf(stdout,"%s>> comparing passords\n",_GET_FUNCTION_NAME_);
    if (strcmp(wPasswordUserBase,wPassword)==0)
    {
        if (__ZNETVERBOSE__)
        {
            fprintf (stdout,"%s>> User authentication successfull\n",_GET_FUNCTION_NAME_);
        }
        return ZS_SUCCESS;
    }

    ZException.setMessage(_GET_FUNCTION_NAME_,
                          ZS_AUTHREJECTED,
                          Severity_Error,
                          "User <%s> authentication rejected",pUsername.toString());

    if (__ZNETVERBOSE__)
    {
        fprintf (stdout,"%s>> User <%s> authentication rejected\n",_GET_FUNCTION_NAME_,pUsername.toString());
    }
    return ZS_AUTHREJECTED ;
} // ZAuthenticate_base

#endif // linux

#ifdef __USE_WINDOWS
#include <windows.h>
/* here is to be defined windows access to user name and password*/


#endif

#ifdef __USE_LDAP__
#include <stdio.h>
#include <ldap.h>


ZStatus
ZAuthenticate_LDAP(ZDataBuffer& pDomain,ZDataBuffer &pUsername,ZDataBuffer &pPassword,const char* pLDAPHostName,const int pLDAPPort)
{
ZStatus wSt;


char * wPassword;

    pDomain.decodeB64();
    pUsername.decodeB64();
    pPassword.decodeB64();


LDAP *wLDAP;

int wRet;
int wLDAP_Version;
struct berval wCredential;
struct berval *wServerCredential;
char *wLDAP_Mechanism = "";
LDAPControl *wClientControl;
LDAPControl *wServerControl;
identityString wIdentification;
utf8VaryingString wDomain;
uriString wLDAPUrl ;
utf8VaryingString wPort;

    if (pLDAPPort>0)
            wPort.fromInt (pLDAPPort);
        else
            wPort.fromInt(LDAP_PORT);

    wLDAPUrl = pLDAPHostName ;
    wLDAPUrl += ":";
    wLDAPUrl += wPort.toString();

    wDomain=pDomain.toString();


/* Get a handle to an LDAP connection. */

    if ( (wRet = ldap_initialize( &wLDAP, wLDAPUrl.toString() )) != LDAP_SUCCESS ) {
    ZException.getLDAP(wRet,
                       _GET_FUNCTION_NAME_,
                       ZS_LDAPFAIL,
                       Severity_Severe,
                       " Cannot initialize LDAP context");
    return( ZS_LDAPFAIL );
    }

    wLDAP_Version = LDAP_VERSION3;
    if ( (wRet=ldap_set_option( wLDAP, LDAP_OPT_PROTOCOL_VERSION, &wLDAP_Version ))!= LDAP_SUCCESS ) {
        ZException.getLDAP(wRet,
                           _GET_FUNCTION_NAME_,
                           ZS_LDAPFAIL,
                           Severity_Severe,
                           " Cannot set option to LDAP context");
        return( ZS_LDAPFAIL );
    }

    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>> LDAP context initialized and version set to LDAP_VERSION3\n",_GET_FUNCTION_NAME_);
        }

/* Print out an informational message. */
    if (__ZNETVERBOSE__)
        fprintf(stdout, "Binding to LDAP server/port <%s> dn <%s> \n", wLDAPUrl, pDomain.toString());


/* Bind to the LDAP server. */

    wCredential.bv_val = pPassword.toString() ;
    wCredential.bv_len = strlen(pPassword.Data);

    wIdentification.sprintf("uid=%s,ou=people,dc=%s,dc=%s",
                            pUsername.toString(),
                            wDomain.Left(wDomain.locate(".")),
                            wDomain.Right(wDomain.size()-wDomain.locate("."))

                            );

    if ((wRet=ldap_sasl_bind_s(wLDAP,
                               wIdentification.toString(),
                               LDAP_SASL_SIMPLE,
                               &wCredential,
                               &wServerControl,
                               &wClientControl,
                               &wServerCredential))!= LDAP_SUCCESS );
/*    if ((wRet=ldap_sasl_bind_s(wLDAP,
                               wIdentification.toString(),
                               LDAP_SASL_SIMPLE,
                               &wCredential,
                               nullptr,
                               &wClientControl,
                               nullptr))!= LDAP_SUCCESS );
*/
    if ( wRet != LDAP_SUCCESS )
            {
            ZException.getLDAP(wRet,
                               _GET_FUNCTION_NAME_,
                               ZS_LDAPFAIL,
                               Severity_Severe,
                               " Cannot set option to LDAP context");
            wSt=ZS_LDAPFAIL;
            return wSt;
            }

    if (__ZNETVERBOSE__)
            fprintf( stdout,"%s>> LDAP bind operation successful.\n",_GET_FUNCTION_NAME_ );

    wSt= ZS_SUCCESS;
    if ( (wRet=ldap_unbind_ext(wLDAP,&wServerControl,&wClientControl))!= LDAP_SUCCESS ) {
//    if ( (wRet=ldap_unbind_ext(wLDAP,nullptr,&wClientControl))!= LDAP_SUCCESS ) {
        ZException.getLDAP(wRet,
                           _GET_FUNCTION_NAME_,
                           ZS_LDAPFAIL,
                           Severity_Severe,
                           " Cannot set option to LDAP context");
        return( ZS_LDAPFAIL );
    }

ZAuthenticate_LDAP_Exit:

    return(wSt);
} // ZAuthenticate_LDAP



void setLdap_Message_Complement (LDAP *pLdapCtrl)
{
___LDAP_ERROR_TYPE__ error;

    ___LDAP_ERROR_TYPE__ wRet=ldap_get_option( pLdapCtrl, LDAP_OPT_ERROR_NUMBER, &error);
    if (wRet!=LDAP_OPT_SUCCESS)
                        return;
    ZException.setComplement(ldap_err2string(error));
    char* wDiagMessage;
    wRet=ldap_get_option(pLdapCtrl,LDAP_OPT_DIAGNOSTIC_MESSAGE,&wDiagMessage);
    if ((wRet!=LDAP_OPT_SUCCESS)||(wDiagMessage==nullptr))
                        return;
    ZException.getLastComplement().add("\nLdapDiag:%s",wDiagMessage);
    ldap_memfree(wDiagMessage);
    return;
}


#endif // __USE_LDAP__



ZStatus
ZAuthenticate_baseZSocket(zbs::ZBaseClientSocket* pSocket, utf8VaryingString *pAuthObject,ZaiErrors* pErrorLog)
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

    wSt=pSocket->zbaseread(wUserName,pErrorLog);
    if (wSt==ZS_SUCCESS)
        wUserName.addTermination();
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.Data);
    }
    //   pSocket->Username = wUserName.Data;

    wSt=pSocket->zbaseread(wPassword,pErrorLog);
    if (wSt==ZS_SUCCESS)
        wPassword.addTermination();
    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.Data);
    }

    wSt=ZAuthenticate_Linux(wUserName,wPassword);
    if (wSt!=ZS_SUCCESS) {
        wNetException.fromZException(ZException.last()) ;
    }
    else
    {
        wNetException.clear();
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Information,
                                 "User <%s>> successful authentication",
                                 wUserName.Data);
        wNetException.Status = ZS_SUCCESS;
        if (pAuthObject!=nullptr)  // return authentication object
        {
            pAuthObject->strnset((utf8_t*)wUserName.Data,wUserName.Size);
        }
    }// else
//    wReturn.setData(&wNetException,sizeof(wNetException));
    wReturn.clear();
    wNetException._exportURF(wReturn);
    wSt=pSocket->zbasewrite(wReturn,pErrorLog);
    if (wSt==ZS_SUCCESS)
        wSt=wNetException.Status;
    return wSt;
} // ZAuthenticate_baseS





void
AuthNumberC::removeAuthNumber()
{
    AuthNumberList.erase(_Num);
    _Num=0;
}

AuthNumberC
AuthNumberC::getUniqueAuthNumber()
{
    _Num = ::getUniqueAuthNumber();
    return *this;
}

int64_t getUniqueAuthNumber()
{
    std::srand(std::time(0));
    int64_t wNb = std::rand();
    auto wR = AuthNumberList.insert(wNb);  // return is std::pair<iterator,bool>
    while (!wR.second) {
        wNb = std::rand();
        wR = AuthNumberList.insert(wNb);
    }
    return wNb;
}



ZStatus
getOneURFField(ZDataBuffer& pReadContent,utf8VaryingString& pFieldContent ,const uint8_t* &pPtr, ZaiErrors* pErrorLog)
{
    ZDataBuffer wReadBuf;
    URFField    wURFField;

    if (pPtr==nullptr)
        pPtr =(const uint8_t*) pReadContent.getData();
    const uint8_t* wPtr= pPtr;


    //    ZStatus wSt=wURFField.setFromPtr(wReadBuf,wPtr,pErrorLog);


    ZStatus wSt = URFsearchNextZType(wReadBuf,wPtr,ZType_Utf8VaryingString, pErrorLog);  /* wPtr will be positionned to first valid ZType */
    if ((wSt!=ZS_SUCCESS)&&(wSt!=ZS_FOUND)) { /* read data is not URF formatted */
        pErrorLog->logZStatus(ZAIES_Error,wSt,"Field data is not URF formatted. URF header not found.");
        return wSt;
    }
    if (pFieldContent._importURF(pPtr) < 0) {         /* URF import for utf8VaryingString */
        return ZS_ERROR;
    }
    return ZS_SUCCESS;
}


ZStatus
ZAuthenticate_System(ZDataBuffer& pReadBuffer,ZNetException& pNetException, ZaiErrors*   pErrorLog)
{
    assert(pErrorLog!=nullptr);

    if (__ZNETVERBOSE__) {
        pErrorLog->textLog("starting Base linux authentication protocol sequence using socket connection");
        //          fprintf(stdout,"%s>> starting Base linux authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
    }

    const uint8_t* wPtr=pReadBuffer.getData();
    utf8VaryingString wB64Name , wB64Pass;
    ZStatus wSt=getOneURFField(pReadBuffer,wB64Name,wPtr,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;
    wSt=getOneURFField(pReadBuffer,wB64Pass,wPtr,pErrorLog);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> got username\n",
                _GET_FUNCTION_NAME_);
    }


    wSt=ZAuthenticate_Linux(wB64Name,wB64Pass);
    if (wSt!=ZS_SUCCESS) {
        pNetException.fromZException(ZException.last()) ;
    } else {
        pNetException.clear();
        pNetException.setMessage(ZS_SUCCESS,
                                 Severity_Information,
                                 "User <%s> successful authentication",
                                 wB64Name.decodeB64().toCChar());
        pNetException.Status = ZS_SUCCESS;
    }// else
    return wSt;
} // ZAuthenticate_System


namespace zbs {

} // namespace zbs


#endif //ZAUTHENTICATE_CPP
