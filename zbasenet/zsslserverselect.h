#ifndef ZSSLSERVERSELECT_H
#define ZSSLSERVERSELECT_H

#include <zconfig.h>

#include <znet/zbasenet/zserverselectabstract.h>
#include <znet/zbasenet/zsslfunctions.h>
#include <znet/zbasenet/zsslsocketselect.h>
#include <znet/zbasenet/zsslserversocket.h>
#include <zthread/zthread.h>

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

    ZStatus SSLserverSetup(const char *pCertFilename,
                        const char *pKeyFilename,
                        const char* pCertPath,
                        const char*pKeyPath,
                        int pPort,
                        int pFamily,
                        ZAuthMethod_type pAuthType,
                        ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>::ZClient_Functor pFunction,
                           userClientCancelRoutine pClientCancelRoutine,
                        ZServerSelectAbstract<ZSSLSocketSelect,ZSSLServerSocket>::ZAuth_Functor pAuthenticate,
                        const int pMaxConnections=-1,
                        const int pSelectTimeout=__SERVERSELECTTIMEOUT_MILLISECONDS__,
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
    STACK_OF(X509_NAME) Certificates;
//    SSL* SSLObject=nullptr;
//    ZArray<ZSSLClientArgument*>     SSLClientArguments;
//    ZSSLClient_Functor              SSLFunction;
//    ZSSLAuth_Functor                SSLAuthenticate;
    ZClient_Functor                 SSLFunction;
    ZAuth_Functor                   SSLAuthenticate;

};



#endif // ZSSLSERVERSELECT_H
