#ifndef ZSSLBASE_CPP
#define ZSSLBASE_CPP

#include <zbasenet/znetexception.h>
#include <zbasenet/zsslbase.h>
#include <zbasenet/zsslclientsocket.h>


void
ZSSLBase::cleanup_openssl(void)
{
    EVP_cleanup();
    if (SSLObject!=nullptr)
                SSL_free(SSLObject);
    SSLObject=nullptr;
    if (Context!=nullptr)
                SSL_CTX_free(Context);
    Context=nullptr;
    SSLLibraries_initialized=false;
}

ZStatus
ZSSLBase::createServerContext()
{
/*    const SSL_METHOD *method;
    SSL_CTX *wContext;
*/
    SSL_init();

    ERR_clear_error();
    Method = SSLv23_server_method();
    Context = SSL_CTX_new(Method);
    if (Context==nullptr)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLINIT,
                               Severity_Fatal,
                               "Cannot initialize SSL context for SSL server socket");
 //       zshutdown();
        return ZS_SSLINIT;
        }

    return ZS_SUCCESS;
}

ZStatus
ZSSLBase::createClientContext(void)
{
    ERR_clear_error();
    SSL_init();

    if (Context!=nullptr)
                    return ZS_SUCCESS;  // already created

    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> creating SSL client context \n");
        }
    Method = SSLv23_client_method();

    Context = SSL_CTX_new(Method);
    if (Context==nullptr)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLINIT,
                               Severity_Fatal,
                               "Cannot initialize SSL context for SSL client socket");
//        zshutdown();
        return ZS_SSLINIT;
        }
    return ZS_SUCCESS;
}

#include <openssl/opensslv.h>
void
ZSSLBase::SSL_init(void)
{
    ZSSL_init();

}//init

//static ZSSL_Password_set = false;
void
ZSSLBase::ZSSL_set_password(const char* pPassword)
{
    if (Context==nullptr)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_SSLINIT,
                              Severity_Fatal,
                              "SSL socket context must first be initialized before setting certificates default path and name");
        ZException.exit_abort();
        }
    SSL_CTX_set_default_passwd_cb_userdata(Context, (void *)pPassword);
    return;
}

int
ZSSLBase::ZSSL_password_callback(char *buf,int size,
                            int rwflag,void *pPassword)
{
char *wPassword = (char *) pPassword;


    if (__ZNETVERBOSE__)
        {
        fprintf (stdout,"%s>> password requested\n",_GET_FUNCTION_NAME_);
        }

    if ((strlen(wPassword)+1)>(size_t)size )
        fprintf (stderr,"%s>> given password size is too big for buffer.\n",_GET_FUNCTION_NAME_);

    strncpy(buf, wPassword, size);
    buf[size - 1] = '\0';
    return(strlen(buf));
}

ZStatus
ZSSLBase::setDefaultCertificatePath(const char*pCertname,const char *pCertPath)
{
uriString wCertname;
    if (Context==nullptr)
        {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_SSLINIT,
                              Severity_Fatal,
                              "SSL socket context must first be initialized before setting certificates default path and name");
        ZException.exit_abort();
        }
    CertPath = (const utf8_t*)pCertPath;
    if (!CertPath.isDirectory())
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set default path <%s> for SSL Certificates",
                               pCertPath);
//        zshutdown();
        return ZS_SSLCERT;
        }

/*    wCertname = pCertname;
    if (!wCertname.isRegularFile() )
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set default certificate name <%s> for SSL Certificates",
                               pCertname);
//        zshutdown();
        return ZS_SSLCERT;
        }*/
    CertPath = (const utf8_t*)pCertPath;
    if (SSL_CTX_set_default_verify_paths(Context) != 1)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set default path <%s> for SSL Certificates",
                               pCertPath);
//        zshutdown();
        return ZS_SSLCERT;
        }
/* Set default location for trusted certificates */
    if (SSL_CTX_load_verify_locations(Context, pCertname, pCertPath) != 1)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set SSL certificates path <%s> and file name <%s>",
                               pCertPath, pCertname);
//        zshutdown();
        return ZS_SSLCERT;
        }

#ifdef __COMMENT__
    if (pKeyPath==nullptr)  // pKeyPath is omitted then take CertPath as KeyPath
        {
        KeyPath=CertPath;
        return ZS_SUCCESS;
        }
    KeyPath = pKeyPath;
    if (!KeyPath.isDirectory())
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set default path <%s> for SSL Keys",
                               pKeyPath);
//        zshutdown();
        return ZS_SSLCERT;
        }
    if (SSL_CTX_set_default_verify_paths(Context) != 1)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Fatal,
                               "Cannot set default path or SSL Certificates");
//        zshutdown();
        return ZS_SSLCERT;
        }
#endif // __COMMENT__

    return ZS_SUCCESS;
} // setCAPath

ZStatus
ZSSLBase::printSSLServerInformation(FILE*wOutput)
{
ZStatus wSt;
X509* wCertificate;
    fprintf(wOutput,
           "-------- SSL server certificate-------------\n");
    if ((wSt=getPeerCertificate(wCertificate))!=ZS_SUCCESS)
                                                        return wSt;
    printCertificate(wCertificate,wOutput);
    fprintf(wOutput,
           "--------SSL Connection----------------------\n"
           "Encryption type <%s>\n"
           "--------------------------------------------\n",
            SSL_get_cipher(SSLObject));
    return wSt;
}



ZStatus
ZSSLBase::getPeerCertificate(X509* &X509_Certificate)
{
//X509 *wCertificate;
//char *line;

    X509_Certificate = SSL_get_peer_certificate(SSLObject);	/* get the server's certificate */
    if (X509_Certificate==nullptr)
    {
        ZException.setMessage(_GET_FUNCTION_NAME_,
                              ZS_SSLCERT,
                              Severity_Error,
                              " no certificate from peer or connection with peer is not established");
        return ZS_SSLCERT;
    }


    return ZS_SUCCESS;
} // getPeerCertificate

ZStatus
ZSSLBase::verifyPeerCertificate(const char* pCertificatePath,const SSLFileFormat_type pFormat)
{
ZStatus wSt=ZS_SUCCESS;
X509 *X509_Certificate=nullptr;

    wSt=getPeerCertificate(X509_Certificate);
    if (wSt!=ZS_SUCCESS)
                goto verifyPeerCertificate_end;

    wSt=ZSSL_verifyFromMem_X509(X509_Certificate,pCertificatePath,pFormat);

verifyPeerCertificate_end:
    if (X509_Certificate!=nullptr)
            X509_free(X509_Certificate);
 return wSt;
} // verifyPeerCertificate




/**
 * @brief ZSSLBase::initHandShake initiates the SSL handshake
 * IMPORTANT : socket must be connected prior to call this routine and a valid socket fd must be given as parameter
 * @param pSocketId
 * @return
 */
ZStatus
ZSSLBase::initHandShake(const int pSocketId)
{
//----------initiating SSL handshaking ---------------------------

    SSLObject=SSL_new(Context);
    if (SSLObject==nullptr)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_SSLINIT,
                                   Severity_Error,
                                   " cannot initialise SSL context (SSL_new)");
            cleanup_openssl();
            return ZS_SSLINIT;
            }
    int wRet=SSL_set_fd(SSLObject,pSocketId);

    if (wRet==0)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLINIT,
                               Severity_Error,
                               " cannot set SSL to socket (SSL_set_fd)");
        cleanup_openssl();
        return ZS_SSLINIT;
        }

    if ( SSL_connect(SSLObject) <= 0 )			/* perform the connection */
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLINIT,
                               Severity_Error,
                               " cannot set SSL to socket (SSL_connect)");
        cleanup_openssl();
        return ZS_SSLINIT;
        }
    if (__ZNETVERBOSE__)
            printSSLServerInformation();


//---------Here enter sequence for certificate validation---------------

    return ZS_SUCCESS;

} // initHandShake



ZSSLBase::ZSSLBase()
{
//    if (!SSLLibraries_initialized)
//                                init();
}


//-------------Read and write operations-----------------------------------
/*
 *  Any read or write operation is prefixed with the size of the data to be read or being writtem (a long int)
 *
 */

ZStatus
ZSSLBase::_SSLread (void *pBuf,const ssize_t pSizeToRead,ssize_t &pSizeRead)
{
ZStatus wSt;
    if (__ZNETPERFORMANCE__)
            {
            SSLSocketPMS.Timer.start();
            }
    errno=0;
    pSizeRead= SSL_read(SSLObject,pBuf,pSizeToRead);
    if (pSizeRead==0)
        {
        wSt= ZS_EOF;
        goto ZSSLSocket_read_end;
        }
    if (pSizeRead<0)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                ZS_READERROR,
                                Severity_Error,
                                " Error while reading SSL socket");
            if (__ZNETVERBOSE__)
                {
                    fprintf(stdout,
                            "%s>>error reading SSL socket <%s>\n",
                            _GET_FUNCTION_NAME_,
                            ZException.getLastComplement().toString());
                }
            pSizeRead=0;
            wSt= ZS_READERROR;
            }
            else
                wSt= ZS_SUCCESS;
ZSSLSocket_read_end:
    if (__ZNETPERFORMANCE__)
            {
            SSLSocketPMS.Timer.end();
            SSLSocketPMS.ReadTime = SSLSocketPMS.Timer.getDeltaTime();
            SSLSocketPMS.Read ++;
            SSLSocketPMS.ReadSize += pSizeRead;
            }
    return wSt;
}// _SSLread
/**
 * @brief ZSocket::zread reads the socket and returns a ZDataBuffer containing the read content.
 * NB: each socket read or write is prefixed with a ssize_t with the length of the data content.
 * @param[out] pBuffer data read
 * @return a ZStatus set to ZS_SUCCESS if OK or ZS_READERROR in case of IO error (ZException is positionned)
 */
ZStatus
ZSSLBase::zread (ZDataBuffer &pBuffer)
{
ssize_t wBufferSize=0, wSizeRead=0;
ZStatus wSt;
    wSt=_SSLread(&wBufferSize,sizeof(wBufferSize), wSizeRead);
    if (wSt!=ZS_SUCCESS)
            return wSt;
    if (wSt==ZS_EOF)
            {
            if (__ZNETVERBOSE__)
                {
                 fprintf(stdout,
                         "%s>> EOF found while reading from SSL socket\n",_GET_FUNCTION_NAME_);
                }
            return ZS_EOF;
            }

    pBuffer.allocate(wBufferSize);

/*    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> reading <%ld> bytes from SSL socket\n",_GET_FUNCTION_NAME_, pBuffer.Size);
    }*/
    return _SSLread(pBuffer.Data,pBuffer.Size,wSizeRead);

}// ZSSLread



ZStatus
ZSSLBase::_SSLwrite (const void *pBuf, const ssize_t pSizeToWrite, ssize_t &pSizeWritten)
{
    ZStatus wSt;
        if (__ZNETPERFORMANCE__)
                {
                SSLSocketPMS.Timer.start();
                }
    pSizeWritten=0;
    errno=0;

    pSizeWritten=SSL_write(SSLObject,pBuf,pSizeToWrite);
    if (pSizeWritten<pSizeToWrite)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                ZS_WRITEERROR,
                                Severity_Error,
                                " Error while writing to SSL socket");
            if (__ZNETVERBOSE__ )
                {
                    fprintf(stdout,
                            "%s>>error writing to SSL socket <%s>\n",
                            _GET_FUNCTION_NAME_,
                            ZException.getLastComplement().toString());
                }

            wSt= ZS_WRITEERROR;
//            goto ZSocket_write_end;
            }
        else
            wSt= ZS_SUCCESS;
    if (__ZNETPERFORMANCE__)
            {
            SSLSocketPMS.Timer.end();
            SSLSocketPMS.WriteTime = SSLSocketPMS.Timer.getDeltaTime();
            SSLSocketPMS.Write ++;
            if (pSizeWritten>0)
                    SSLSocketPMS.WriteSize += pSizeWritten;
            }
    return wSt;
}// _SSLwrite

/**
 * @brief ZSSLSocket::ZSSLwrite writes a ZDataBuffer content to a socket
 * first the size is sent  (ssize_t)
 * then ZDataBuffer full content
 * Data is always prefixed with size of following data
 * @param pBuffer
 * @return  a ZStatus set to ZS_SUCCESS if OK or ZS_WRITEERROR in case of IO error or if size written does not match size to write
 */
ZStatus
ZSSLBase::zwrite (ZDataBuffer &pBuffer)
{
ssize_t wSizeWritten;
ZStatus wSt;

/*    if (__ZNETVERBOSE__)
    {
        fprintf(stdout,
                "%s>> writing <%ld> bytes to SSL socket\n",_GET_FUNCTION_NAME_,pBuffer.Size);
    }
*/
    wSt=_SSLwrite(&pBuffer.Size,sizeof(pBuffer.Size),wSizeWritten);
    if (wSt!=ZS_SUCCESS)
            return wSt;
    return _SSLwrite(pBuffer.Data,pBuffer.Size,wSizeWritten);

}//ZSSLwrite



//----------Authentication routines---------------------------

/**
 * @brief ZAuthenticate_baseSSL Server base authentication via an SSL client Socket.
 *
 * Protocol :
 *
 *  read user name
 *  read password
 *
 *  call authenticate routine
 *
 *  write ZNetException with authentication result :
 *
 *  ZS_SUCCESS if successfull
 *
 *
 * @param pSocket
 * @return
 */
template<class _ClientSocketType>
ZStatus
ZAuthenticate_baseSSL(_ClientSocketType *pSocket)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
ZDataBuffer wReturn;
ZStatus     wSt;
ZNetException wNetException;


    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> starting Base linux authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

    wSt=pSocket->zread(wUserName);
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.DataChar);
        }

/*    wNetException.clear();
    wNetException.Status = ZS_SUCCESS;
    wReturn.setData(&wNetException,sizeof(wNetException));

    wSt=pSocket->ZSSLwrite(wReturn);
    if (wSt!=ZS_SUCCESS)
        {
        return wSt;
        }
*/
    wSt=pSocket->zread(wPassword);
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.DataChar);
        }
/*    wNetException.clear();
    wNetException.Status = ZS_SUCCESS;
    wReturn.setData(&wNetException,sizeof(wNetException));
    wSt=pSocket->ZSSLwrite(wReturn);
    if (wSt!=ZS_SUCCESS)
        {
        return wSt;
        }
*/
    wSt=ZAuthenticate_system(wUserName,wPassword);
    if (wSt!=ZS_SUCCESS)
        {
        wNetException.setFromZException(ZException.last() );
        }
    else
    {
        wNetException.clear();
        wNetException.setMessage(ZS_SUCCESS,
                                 Severity_Error,
                                 "User <%s>> successful authentication",
                                 wUserName.DataChar);
        wNetException.Status = ZS_SUCCESS;
    }
    wReturn.setData(&wNetException,sizeof(wNetException));
    wSt=pSocket->ZSSLwrite(wReturn);
    if (wSt==ZS_SUCCESS)
                wSt=wNetException.Status;
    return wSt;
} // ZAuthenticate_baseS

#ifdef __USE_LDAP__
#include <ldap.h>
/*
 *  see zconfig.h for ldap parameters
 */
#ifndef __LDAP_PORT__
#define __LDAP_PORT__       LDAP_PORT
#endif
#ifndef __LDAP_HOSTNAME__
#define __LDAP_HOSTNAME__  "127.1.1.1"
#endif
/**
 * @brief ZAuthenticate_LDAPSSL gets information from given SSL socket to authenticate from LDAP (standard routine ZAuthenticate_LDAP)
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
template<class _ClientSocketType>
ZStatus
ZAuthenticate_LDAPSSL(_ClientSocketType *pSocket)
{
ZDataBuffer wUserName;
ZDataBuffer wPassword;
ZDataBuffer wDomain;
ZDataBuffer wRet;
ZStatus     wSt;



int wLDAPPort = __LDAP_PORT__;
char* wLDAPHostName=nullptr;

    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,"%s>> starting LDAP authentication protocol sequence using socket connection\n",_GET_FUNCTION_NAME_);
        }

    if ((wSt=pSocket->zread(wDomain))!=ZS_SUCCESS)
                    return wSt;
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got domain <%s>\n",
                _GET_FUNCTION_NAME_,
                wDomain.DataChar);
        }

    if ((wSt=pSocket->ZSSLread(wUserName))!=ZS_SUCCESS)
                    return wSt;
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got username <%s>\n",
                _GET_FUNCTION_NAME_,
                wUserName.DataChar);
        }
    if ((wSt=pSocket->ZSSLread(wPassword))!=ZS_SUCCESS)
                    return wSt;
    if (__ZNETVERBOSE__)
        {
        fprintf(stdout,
                "%s>> got password <%s>\n",
                _GET_FUNCTION_NAME_,
                wPassword.DataChar);
        }

    wLDAPHostName = (char*)__LDAP_HOSTNAME__ ;
    if (wLDAPHostName==nullptr)
                wLDAPHostName =(char*) __LDAP_HOSTNAME__;
    if (__LDAP_PORT__<0)
            wLDAPPort=LDAP_PORT;

    wSt=ZAuthenticate_LDAP(wUserName,wPassword,wLDAPHostName,wLDAPPort);

    wRet.setData(&wSt,sizeof(ZStatus));
    wSt=pSocket->ZSSLwrite(wRet);
    return wSt;
} // ZAuthenticate_LDAPSSL
#endif //__USE_LDAP__




#endif // ZSSLBASE_CPP
