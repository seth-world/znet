#ifndef ZSSL_FUNCTIONS_CPP
#define ZSSL_FUNCTIONS_CPP
#include <zbasenet/znetexception.h>
#include <zbasenet/zsslfunctions.h>
#include <openssl/x509.h>
#include <ztoolset/utfvaryingstring.h>

#ifdef __USE_SSL__

/**
  * @defgroup SSL certificates and keys
  *
  *  - <CertPath> : contains certificates
  *  - <CertKey> : contains key
  *
  *
  *
  *
  *  Server keys
  *
  *
  */

//#include <assert.h>


int
ZSSL_EVP_PKEY_get_type(EVP_PKEY *pkey)
{
    if (!pkey)
        return EVP_PKEY_NONE;
    return EVP_PKEY_type(EVP_PKEY_base_id(pkey));
//    return EVP_PKEY_type(pkey->type); // deprecated : EVP_PKEY is now opaque. Must use functions in place
}

const char*
decode_SFF(const SSLFileFormat_type pFormat)
{
    switch (pFormat)
    {
    case SFF_PEM :
        return "SFF_PEM";
    case SFF_ASN1 :
        return "SFF_ASN1";
#if OPENSSL_VERSION_NUMBER >= 0x10100000
    case SFF_NETSCAPE :
        return "SFF_NETSCAPE";
    case SFF_HTTP :
        return "SFF_HTTP";
#endif
    default:
        return "Unknown SSL cert file format type";
    }
}

void
ZSSL_init(void)
{

    if (SSLLibraries_initialized)
            {
            return;
            }
    SSLMtx.lock();
int wRet;
     SSL_load_error_strings();

#if OPENSSL_VERSION_NUMBER < 0x10100000L
//    wRet=OpenSSL_add_ssl_algorithms();
    wRet=SSL_library_init();
#else
    wRet=OPENSSL_init_ssl(0, NULL);
#endif
/*     wRet=OpenSSL_add_ssl_algorithms();*/ // equivalent to SSL_library_init
     OpenSSL_add_all_ciphers();
     OpenSSL_add_all_digests();
     if (wRet<=0)
         {
         ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                ZS_SSLINIT,
                                Severity_Fatal,
                                "Cannot initialize SSL libraries ");
//         zshutdown();
         SSLMtx.unlock();
         ZException.exit_abort();
         }

     SSLLibraries_initialized = true;
     SSLMtx.unlock();
     return;
}//init



void
ZSSL_printCertificate (X509 *pCertificate,FILE* pOutput)
{
char *line;

    if (pCertificate==nullptr)
        {
            fprintf(pOutput,"%s>>*** No certificate mentionned ***\n",_GET_FUNCTION_NAME_);
            return;
        }
    fprintf(pOutput,"Server certificates:\n");
    line = X509_NAME_oneline(X509_get_subject_name(pCertificate), 0, 0);
    printf("Subject: %s\n", line);
    free(line);							/* free the malloc'ed string */
    line = X509_NAME_oneline(X509_get_issuer_name(pCertificate), 0, 0);
    fprintf(pOutput,"Issuer: %s\n", line);
    free(line);							/* free the malloc'ed string */
    return;
}
utf8VaryingString ZSSL_displayCertificate(X509 *pCertificate)
{
  char *line;

  if (pCertificate==nullptr)
  {
    return ("*** No certificate mentionned ***");
  }
  utf8VaryingString wReturn;

  line = X509_NAME_oneline(X509_get_subject_name(pCertificate), 0, 0);

  wReturn.sprintf("Server certificates:\n"
                  "Subject %s\n",line);
  free(line);							/* free the malloc'ed string */
  line = X509_NAME_oneline(X509_get_issuer_name(pCertificate), 0, 0);

  wReturn.addsprintf("Issuer: %s\n", line);
  free(line);							/* free the malloc'ed string */
  return wReturn;
}

void* ZSSL_loadCertStore( const char* wFile, const char *wCertPath )
{
  X509_STORE* wCert_store=X509_STORE_new();
//  X509_STORE_set_default_paths(wCert_store);

  if(	X509_STORE_load_locations (wCert_store,wFile, wCertPath)!=1)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLCERT,
                               Severity_Severe,
                               " SSL X509 - cannot load Certificate locations file <%s> path <%s>",
                               wFile,
                               wCertPath);
        X509_STORE_free( wCert_store );
        return nullptr;
        }

  return wCert_store;

  X509_LOOKUP *lookup=X509_STORE_add_lookup(wCert_store,X509_LOOKUP_file());
  if(lookup == NULL) goto err;
  /* Add code to Verify the signature on the file here this should not depend
  on the certs inside the file or the user can just replace the file and
  insert his own cert. You can replace this builtin function with your own
  function to load a signed pkcs7 file containing the certificates instead
  of a text pem file. */
  if( X509_LOOKUP_load_file(lookup,wFile,X509_FILETYPE_PEM) != 1)
    goto err;
  return wCert_store;
err:
  ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                         ZS_SSLCERT,
                         Severity_Severe,
                         " SSL X509 - cannot load Certificate locations file <%s> path <%s>",
                         wFile,
                         wCertPath);
  X509_STORE_free( wCert_store );
  return nullptr;
}

#ifdef __COMMENT__

ZStatus
ZSSLBase::verifyCertPublicKey(X509 *pCertificate, const char* pCertFile,const char*pCertDir)
{
ZStatus wSt;
uriString wCertDir;
uriString wCertFile;

    RSA *PeerCertPubKey = X509_get_pubkey(pCertificate)->pkey.rsa ;

    if (pCertDir==nullptr)
            wCertDir = X509_get_default_cert_dir();
        else
            wCertDir = pCertDir;

    if (pCertFile==nullptr)
                wCertFile = X509_get_default_cert_file() ;
            else
                wCertFile=pCertFile;
    if (wCertFile.getDirectoryPath().isEmpty())
                wCertFile = wCertDir.toString();
    wCertFile += pCertFile;

    PKCS7_verify();
    X509_LOOKUP *wLookup;
    int wRet=X509_LOOKUP_init(wLookup);
    wRet=X509_load_cert_file(wLookup,wCertFile.toString(),X509_FILETYPE_PEM);

    X509_get

    PEM_read()

    X509_check_private_key
    return ZS_SUCCESS;

    //---------Certificates store creation----------------------------

    X509_STORE* m_store = X509_STORE_new();
    X509_LOOKUP* m_lookup = X509_STORE_add_lookup(m_store,X509_LOOKUP_file());
    X509_STORE_load_locations(m_store, "CAFile.pem", NULL);
    X509_STORE_set_default_paths(m_store);
    X509_LOOKUP_load_file(m_lookup,"CAFile.pem",X509_FILETYPE_PEM);
    // alternative lookup by hashdir
    // X509_LOOKUP* m_lookup=X509_STORE_add_lookup(m_store,X509_LOOKUP_hash_dir());

    //---------Verification-----------------------------------------

    X509_STORE_CTX *storeCtx = X509_STORE_CTX_new();
    X509_STORE_CTX_init(storeCtx,m_store,cert,NULL);
    X509_STORE_CTX_set_flags(storeCtx, X509_V_FLAG_CB_ISSUER_CHECK);
    if (X509_verify_cert(storeCtx) == 1)
    {
      printf("success");
    }
    else
    {
      printf("Verificatione rror: %s",X509_verify_cert_error_string(X509_STORE_CTX_get_error(storeCtx)));
    }
    X509_STORE_CTX_free(storeCtx);

    //-------------Clean up store-------------------------------------
    if(m_store != NULL)
    {
       X509_STORE_free(m_store);
       m_store = NULL;
    }

}

ZStatus
ZSSLBase::verifyCert2(X509 *pCertificate, const char* pCertFile,const char*pCertDir)
{
    X509_STORE* m_store = NULL;

    X509_LOOKUP *m_lookup = NULL;
    X509_STORE_CTX *storeCtx = NULL;
    m_store = X509_STORE_new();
    if(NULL == m_store) goto exit;
    m_lookup = X509_STORE_add_lookup(m_store, X509_LOOKUP_file());
    if(NULL == m_lookup) goto exit;
    X509_STORE_load_locations(m_store, CA_CERT_PATH, NULL);
    X509_STORE_set_default_paths(m_store);
    X509_LOOKUP_load_file(m_lookup,CA_CERT_PATH, X509_FILETYPE_ASN1);
    m_lookup = X509_STORE_add_lookup(m_store, X509_LOOKUP_hash_dir());
    if(NULL == m_lookup) goto exit;
    storeCtx = X509_STORE_CTX_new();
    if(NULL == storeCtx) goto exit;
    X509_STORE_CTX_init(storeCtx,m_store,cer_x509,NULL);
    X509_STORE_CTX_set_flags(storeCtx, /*X509_V_FLAG_CHECK_SS_SIGNATURE*/0x4000);
    if (X509_verify_cert(storeCtx) == 1)
    {
    printf("success\n");
    }
    else
    {
    printf("Verification error: %s\n",X509_verify_cert_error_string(storeCtx->error));
    }
    exit:
        if(NULL != storeCtx) X509_STORE_CTX_free(storeCtx);
        if(m_store != NULL)
        {
            X509_STORE_free(m_store);
            m_store = NULL;
        }

}
#endif // __COMMENT__

/*
 *  verify a certificate
 *
 *  ref. https://stackoverflow.com/questions/3412032/how-do-you-verify-a-public-key-was-issued-by-your-private-ca
 *
 *  ref. /openssl/apps/app.c
 *
 *
 */

//------------verify section--------------------------------

/**
 * @brief ZSSLverifyFromMem_X509 Verifies a given certificate in memory (X509 *) with the given one in pCAFilename
 * @param pCertificate a pointer to a X509 data structure. After the call to this routine, certificate structure is freed and pointer is set to nullptr (NULL)
 * @param pCAFilename
 * @param pFormat a SSLFileFormat_type describing the format of the certificat. Defaulted to SFF_PEM
 * @return a ZStatus with
 * - ZS_SUCCESS if certificate matches
 * - ZS_SSLCERTREJECTED if certificate does not match
 * - ZS_BIOERR with corresponding BIO - SSL error message in ZException
 */
ZStatus
ZSSL_verifyFromMem_X509(X509* &pCertificate, const char* pCAFilename,const SSLFileFormat_type pFormat)
{
ZStatus wSt=ZS_SUCCESS;
int wRet=0;
long wType = X509_FILETYPE_PEM;

    X509_STORE *cert_ctx=NULL;
    X509_LOOKUP *lookup=NULL;

    cert_ctx=X509_STORE_new();
    if (cert_ctx == NULL)  // need to add ZException message here
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Severe,
                                   "Cannot initialize X509_STORE (X509_STORE_new)");
            wSt=ZS_BIOERR;
            goto verifyFromMem_X509_end;
            }

    OpenSSL_add_all_algorithms();

    lookup=X509_STORE_add_lookup(cert_ctx,X509_LOOKUP_file());
    if (lookup == NULL)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Error,
                                   "Cannot add lookup to X509_STORE (X509_STORE_add_lookup)");
            wSt=ZS_BIOERR;
            goto verifyFromMem_X509_end;
            }
    switch (pFormat)
    {
    case SFF_PEM:
        {

        wType=X509_FILETYPE_PEM;
        break;
        }

    case SFF_ASN1:
        {
        wType=X509_FILETYPE_ASN1;
        break;
        }
    default:
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_INVTYPE,
                               Severity_Error,
                               "Invalid type <%s> for CA file <%s>. Type admitted are SFF_PEM or SFF_ASN1",
                               pCAFilename);
        wSt=ZS_INVTYPE;
        goto verifyFromMem_X509_end;
        }
    }// switch

    wRet=X509_LOOKUP_load_file(lookup,pCAFilename,wType);
    if(!wRet)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "Cannot load CA file <%s> (X509_LOOKUP_load_file)",
                               pCAFilename);
        wSt=ZS_BIOERR;
        goto verifyFromMem_X509_end;
        }
    lookup=X509_STORE_add_lookup(cert_ctx,X509_LOOKUP_hash_dir());
    if (lookup == NULL)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "Cannot add CA file <%s> (X509_STORE_add_lookup)",
                               pCAFilename);
        wSt=ZS_BIOERR;
        goto verifyFromMem_X509_end;
        }

    wRet=X509_LOOKUP_add_dir(lookup,NULL,X509_FILETYPE_DEFAULT);
    if(!wRet)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "Cannot add dir for CA file <%s> (X509_LOOKUP_add_dir)",
                               pCAFilename);
        wSt=ZS_BIOERR;
        goto verifyFromMem_X509_end;
        }

    wRet = ZSSL_checkCertFromMem(cert_ctx, pCertificate);

    wSt=ZS_SSLCERTREJECTED;
    if (wRet)
        wSt=ZS_SUCCESS;

verifyFromMem_X509_end:
    if (cert_ctx != NULL) X509_STORE_free(cert_ctx);
    X509_free(pCertificate);
    pCertificate=nullptr;
    return wSt;
}// verifyFromMem_X509


ZStatus
ZSSL_verifyFromFile(const char* pCertFilename, const char* pCAFilename, const SSLFileFormat_type pFormat)
{
ZStatus wSt;

    X509 *wCertificate=nullptr;
    wCertificate= ZSSL_load_certificate_to_X509(pCertFilename,pFormat);
    if (wCertificate==nullptr)
            return (ZException.getLastStatus());
    wSt=ZSSL_verifyFromMem_X509(wCertificate,pCAFilename,pFormat);
    if (wCertificate!=nullptr)
                    X509_free(wCertificate);
    return wSt;

} //verifyFromFile



#define __NETSCAPE_CERT_HDR__   "certificate"


/**
 * @brief load_certificate_to_X509
 *
 *  Nota Bene : X509 certificate must be freed using
 * @param pCertFileName
 * @param pFormat
 * @return
 */
X509 *
ZSSL_load_certificate_to_X509(const char *pCertFileName,const  SSLFileFormat_type pFormat)
{
ZStatus wSt;
    X509 *wCertMem=NULL;
    BIO *wCertBio;

    if (__ZNETVERBOSE__)
            if (wCertMem==nullptr)
                    fprintf (stderr,"%s>> loading certificate file <%s>",_GET_FUNCTION_NAME_, pCertFileName);


    if ((wCertBio=BIO_new(BIO_s_file())) == NULL)
    {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Severe,
                               "cannot initialize BIO (BIO_new)");
        wSt = ZS_BIOERR;
        goto end;
    }
    if (BIO_read_filename(wCertBio,pCertFileName) <= 0)
    {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "cannot open certificate <%s> (BIO_read_filename)",
                               pCertFileName);
        wSt = ZS_BIOERR;
        goto end;
    }

    switch (pFormat)
    {
    case SFF_PEM :
        {
        wCertMem=PEM_read_bio_X509_AUX(wCertBio,NULL, NULL, NULL);
        if (wCertMem==nullptr)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Error,
                                   "cannot read PEM certificate <%s> (PEM_read_bio_X509_AUX)",pCertFileName);
            wSt = ZS_BIOERR;
            goto end;
            }
        wSt=ZS_SUCCESS;
        break;
        } // SFF_PEM

    case SFF_ASN1 :
        {
        wCertMem = d2i_X509_bio(wCertBio, NULL);
//        wCertMem=PEM_read_bio_X509_AUX(wCertBio,NULL, NULL, NULL);
        if (wCertMem==nullptr)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Error,
                                   "cannot read ASN1 certificate <%s> (d2i_X509_bio)",pCertFileName);
            wSt = ZS_BIOERR;
            goto end;
            }
        wSt=ZS_SUCCESS;
        break;
        } // SFF_ASN1

#if ( OPENSSL_VERSION_NUMBER >= 0x10100000L ) && (OPENSSL_VERSION_NUMBER < 0x1010007fL )
    case SFF_NETSCAPE :
        {
        NETSCAPE_X509 *nx;
        nx =(NETSCAPE_X509 *) ASN1_item_d2i_bio(ASN1_ITEM_rptr(NETSCAPE_X509), wCertBio, NULL);
        if (nx == NULL)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Error,
                                   "cannot read NETSCAPE certificate <%s> (ASN1_item_d2i_bio)",pCertFileName);
            wSt = ZS_BIOERR;
            goto end;
            }

            if ((strncmp(__NETSCAPE_CERT_HDR__, (char *)nx->header->data,
                         nx->header->length) != 0))
                {
                NETSCAPE_X509_free(nx);
                ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                       ZS_BIOERR,
                                       Severity_Error,
                                       "Error reading NETSCAPE header on certificate <%s> : expecting <%s> while found <%s>",
                                       pCertFileName,
                                       __NETSCAPE_CERT_HDR__,
                                       (char *)nx->header->data);
                wSt = ZS_BIOERR;
                goto end;
                }


        wCertMem = nx->cert;
        nx->cert = NULL;
        NETSCAPE_X509_free(nx);

        wSt=ZS_SUCCESS;
        break;
        } // SFF_NETSCAPE
#endif // ( OPENSSL_VERSION_NUMBER >= 0x10100000L ) && (OPENSSL_VERSION_NUMBER < 0x1010007fL )

    default:
        {
        fprintf(stderr,"%s>> Certificate format is not supported for this version (SFF_NETCAPE SFF_HTTP) or unknown for file <%s>",
                _GET_FUNCTION_NAME_,pCertFileName);
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "Certificate format is not supported  (SFF_HTTP) or unknown for file <%s>",
                               pCertFileName);

        wSt=ZS_INVTYPE;
        break;
        } // SFF_HTTP

    } // switch

end:
    if (__ZNETVERBOSE__)
            if (wCertMem==nullptr)
                    fprintf (stderr,"%s>> unable to load certificate <%s>",_GET_FUNCTION_NAME_,pCertFileName);
    if (wCertBio != NULL) BIO_free(wCertBio);
    return(wCertMem);
}// load_certificate_PEM

#ifdef __COMMENT__
// original code
X509 *load_cert(BIO *err, const char *file, int format,
                 const char *cert_descrip)
{
    X509 *x = NULL;
    BIO *cert;

    if (format == FORMAT_HTTP) {
        load_cert_crl_http(file, err, &x, NULL);
        return x;
    }

    if ((cert = BIO_new(BIO_s_file())) == NULL) {
        ERR_print_errors(err);
        goto end;
    }

    if (file == NULL) {
#ifdef _IONBF
# ifndef OPENSSL_NO_SETVBUF_IONBF
        setvbuf(stdin, NULL, _IONBF, 0);
# endif                         /* ndef OPENSSL_NO_SETVBUF_IONBF */
#endif
        BIO_set_fp(cert, stdin, BIO_NOCLOSE);
    } else {
        if (BIO_read_filename(cert, file) <= 0) {
            BIO_printf(err, "Error opening %s %s\n", cert_descrip, file);
            ERR_print_errors(err);
            goto end;
        }
    }

    if (format == FORMAT_ASN1)
        x = d2i_X509_bio(cert, NULL);
    else if (format == FORMAT_NETSCAPE) {
        NETSCAPE_X509 *nx;
        nx = ASN1_item_d2i_bio(ASN1_ITEM_rptr(NETSCAPE_X509), cert, NULL);
        if (nx == NULL)
            goto end;

        if ((strncmp(NETSCAPE_CERT_HDR, (char *)nx->header->data,
                     nx->header->length) != 0)) {
            NETSCAPE_X509_free(nx);
            BIO_printf(err, "Error reading header on certificate\n");
            goto end;
        }
        x = nx->cert;
        nx->cert = NULL;
        NETSCAPE_X509_free(nx);
    } else if (format == FORMAT_PEM)
        x = PEM_read_bio_X509_AUX(cert, NULL,
                                  (pem_password_cb *)password_callback, NULL);
    else if (format == FORMAT_PKCS12) {
        if (!load_pkcs12(err, cert, cert_descrip, NULL, NULL, NULL, &x, NULL))
            goto end;
    } else {
        BIO_printf(err, "bad input format specified for %s\n", cert_descrip);
        goto end;
    }
 end:
    if (x == NULL) {
        BIO_printf(err, "unable to load certificate\n");
        ERR_print_errors(err);
    }
    if (cert != NULL)
        BIO_free(cert);
    return (x);
}


static int checkFromFile_PEM(X509_STORE *ctx, const char *file,const  SSLFileFormat_type pFormat)
{
    X509 *wCertToVerify=NULL;
    int i=0,ret=0;
    X509_STORE_CTX *csc;

    wCertToVerify = load_cert(file);
    if (wCertToVerify == NULL)
        goto end;

    csc = X509_STORE_CTX_new();
    if (csc == NULL)
        goto end;
    X509_STORE_set_flags(ctx, 0);
    if(!X509_STORE_CTX_init(csc,ctx,wCertToVerify,0))
        goto end;
    i=X509_verify_cert(csc);
    X509_STORE_CTX_free(csc);

    ret=0;
end:
    ret = (i > 0);
    if (x != NULL)
        X509_free(wCertToVerify);

    return(ret);
}
#endif //  __COMMENT__
/**
 * @brief checkCertFromMem checks a X509 certificate object loaded in memory (pointer to) with a X509_STORE already loaded
 * WARNING after the check and in anycases, the X509 certificate is freed using X509_free
 *
 * @param ctx
 * @param pCertToVerify
 * @return
 */
bool ZSSL_checkCertFromMem(X509_STORE *ctx, X509 *pCertToVerify)
{
ZStatus wSt=ZS_SUCCESS;
int i=0;
X509_STORE_CTX *csc=nullptr;

 /*   pCertToVerify = load_cert(file);
    if (x == NULL)
        goto end;
*/
    csc = X509_STORE_CTX_new();
    if (csc == nullptr)
            {
            ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_BIOERR,
                                   Severity_Severe,
                                   "Cannot load create X509_STORE");
            wSt= ZS_BIOERR;
            goto checkCertFromMem_end;
            }
    X509_STORE_set_flags(ctx, 0);
    if(X509_STORE_CTX_init(csc,ctx,pCertToVerify,nullptr)==0)
        {
        ZNetException::getSSLError(_GET_FUNCTION_NAME_,
                               ZS_BIOERR,
                               Severity_Error,
                               "Cannot load certificate to verify into X509_STORE");
        wSt= ZS_BIOERR;
        goto checkCertFromMem_end;
        }
    i=X509_verify_cert(csc);
    X509_STORE_CTX_free(csc);

    if (i > 0)
        wSt=ZS_SUCCESS;
    else
        wSt=ZS_SSLCERTREJECTED;

checkCertFromMem_end:
    X509_free(pCertToVerify);
    return(wSt);
}// ZSSLcheckCertFromMem
//------------------end verify section-------------------------------


#endif // __USE_SSL__

#endif // ZSSL_FUNCTIONS_CPP
