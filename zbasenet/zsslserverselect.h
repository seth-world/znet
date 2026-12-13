#ifndef ZSSLSERVERSELECT_H
#define ZSSLSERVERSELECT_H

#include <openssl/x509.h>

#include "config/zconfig_network.h"

#include "zbasenet/zserverselectabstract.h"
#include "zbasenet/zsslfunctions.h"
#include "zbasenet/zsslsocketselect.h"
#include "zbasenet/zsslserversocket.h"

#include "zbasenet/znetcommon.h"

#include "zthread/zthread.h"

#include "znetauthenticate.h"

/**
 * @brief authenticationCallback static routine prototype that will be called by zbase server
 * when application specific authentication is requested.
 * routine arguments:
 *  - [in]  pointer to client socket (incoming connection)
 *  - [out] pointer to an utf8VaryingString thant must contain an text id for server to identify created thread. This must be a string of maximum 10 characters given by authentication routine back to zbase server.
 *  - [in-out] point to a ZArglist containing pointers to :
 *      - Socket
 *      - clientCallback static function
 *      - ZAuthMethod_type : type of authentication to perform
 *      - authenticationCallback static function when application specific authentication is requested
 *      - application specific argument1
 *      - ...
 *
 *  pArglist is the exchange facility between zbase server, authenticationCallback routine and clientCallback.
 *
 *  NB: Any additional pointer to adhoc data created by new ... must be further deleted.
 */
//typedef ZSSLAuth_Functor   authenticationCallback;
/**
 * @brief clientCallback static routine prototype that will be called by zbase server
 * within thread loop to process socket access for application.
 * This routine is called once authentication (if any) has been performed and validated.
 *
 */
typedef ZSSLApplicationClient_Functor clientCallback;

using namespace zbs;
/**
 * @brief The ZSSLServerSelect class
 */
class ZSSLServerSelect :public ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>
{
friend class ZSSLClientSocket ;
typedef ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket> _Base;

public:
    ZSSLServerSelect(void) {CertFile.clear();KeyFile.clear();}
    ZSSLServerSelect(const char* pCertPath,const char*pKeyPath=nullptr)
    {
        CertFile.clear();
        KeyFile.clear();
        ZSSLServerSocket::createServerContext();
        ZSSLServerSocket::setDefaultCertificatePath(pCertPath,pKeyPath);
    }

    ~ZSSLServerSelect(void) {   }
  /**
   * @brief ZSSLServerSelect::SSLserverSetup
   *
   *  pClientFunction and pAuthenticate are undifferentiated function that may manage either base connection or SSL connections
   * within its base object _ClientSocketType zread() zwrite() and zclose()
   *
   * @param pCertFilename Certificate file name
   * @param pKeyFilename  Key file name
   * @param pCertPath     path to certificate file
   * @param pKeyPath      path to key file
   * @param pPort       Listening port
   * @param pFamily     Type of socket : AF_ANY, AF_INET, AF_INET6
   * @param pAuthType   defines authentication process type:
   *                    could be system standard (ZAUT_Base), LDAP (ZAUT_LDAP) -> pAuthenticate is nullptr and disguarded
   *                    Application specific (ZAUT_Specific) -> in this case, pAuthenticate routine must exist
   *                    No authentication (ZAUT_Noauthentication) -> pAuthenticate is nullptr and disguarded
   * @param pUserFunction Mandatory static routine address that will manage application part of client connection.
   * @param pClientCancel Optional static routine (callback) that will be invoked when client connection needs to be cancelled,
   *                      By example : server shutdown requested.
   *                      this routine has one argument a pointer to ZArgList with one element : pointer to client socket.
   * @param pAuthenticate Application specific authentication static routine (callback).<b>
   *                      Must be nullptr is authentication is standard (either system ; ZAUT_Base or LDAP : ZAUT_LDAP)
   *                      or if there is no authentication (ZAUT_Noauthentication)
   *                      and must exist if authentication is managed by application (ZAUT_Specific)
   * @param pMaxConnections Maximum number of allowed connections.
   *                        If set to -1, then will be set to default system value : SOMAXCONN
   * @param pSelectTimeout mandatory Timeout in seconds for select to wait for sockets to be ready for input operation.
   *                       When this timeout is exhausted, server thread will process its event queue.
   *                       Defaulted to (see zconfig_network.h)__SERVERSELECTTIMEOUT_MILLISECONDS__. It cannot be set to -1.
   * @param pNonBlocking   NonBlocking flag for created client socket.
   *                                  - true : created client sockets will be non blocking.
   *                                  - false : created client sockets will be blocking (default).
   * @param pReadTimeout   Timeout for reading client socket in milliseconds. Defaulted to (see zconfig_network.h)__SERVERREADTIMEOUT_MILLISECONDS__. -1 means infinite wait.
   * @param pWriteTimeout  Timeout for writing client socket in milliseconds. Defaulted to (see zconfig_network.h)__SERVERWRITETIMEOUT_MILLISECONDS__. -1 means infinite wait.
   * @return
   */
    ZStatus SSLserverSetup(const char *pCertFilename,
                        const char *pKeyFilename,
                        const char* pCertPath,
                        const char*pKeyPath,
                        int pPort,
                        int pFamily,
                        ZAuthMethod_type            pAuthType,
                        clientCallback              pUserFunction,
                        clientCancelCallback        pClientCancel,
                        ZSSLAuthenticate_Functor    pAuthenticate,
                        const int pMaxConnections=-1,
                        const int pSelectTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__,
                        bool      pNonBlocking=false,
                        const int pReadTimeout=__SERVERREADTIMEOUT_MILLISECONDS__,
                        const int pWriteTimeout= __SERVERWRITETIMEOUT_MILLISECONDS__);

    ZStatus SSLSetup(const char *pCertFilename, const char *pKeyFilename,const char* pCertPath,const char*pKeyPath=nullptr);


    ZStatus loadCertificates(const char *pCertFilename, const SSLFileFormat_type pFormat=SFF_PEM);
    ZStatus loadPrivateKey( const char*pKeyFilename, const SSLFileFormat_type pFormat=SFF_PEM);
    ZStatus zstartServer(void);
    static ZStatus runServerThread(ZArgList*pArglist);
    static ZStatus runCore(ZSSLServerSelect*wServer);
    ZStatus run_mainProcess(void);
//    ZStatus SSLrun(const int pMaxConnections);
//    static void* SSLrunThread(void *pSSLClientArgument);
//    ZStatus handleNewConnection(void);

    /*
     * zserverShutdown to be done
     *
     *  shudown each connection
     *  terminate each thread
     *  free ssl server resources
     *  shudown server socket
    */
    ZStatus zserverClose(void);
    ZStatus zserverShutdown(void);

    uriString getCertFile(void) {return CertFile;}
    uriString getKeyFile(void) {return KeyFile;}
    uriString getCertPath(void) {return CertPath;}
    uriString getKeyPath(void) {return KeyPath;}

private:
    uriString CertFile;
    SSLFileFormat_type CertFileType=SFF_Nothing;
    uriString KeyFile;
    SSLFileFormat_type KeyFileType=SFF_Nothing;
    const char *wSignature = nullptr;
    STACK_OF(X509_NAME)* wCertificates=nullptr;
//    SSL* SSLObject=nullptr;
//    ZArray<ZSSLClientArgument*>     SSLClientArguments;
//    ZSSLClient_Functor              SSLFunction;
//    ZSSLAuth_Functor                SSLAuthenticate;
    ZSSLApplicationClient_Functor     SSLFunction;
    ZSSLAuthenticate_Functor          SSLAuthenticate;

};



#endif // ZSSLSERVERSELECT_H
