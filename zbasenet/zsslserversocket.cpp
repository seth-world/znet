#ifndef ZSSLSERVERSOCKET_CPP
#define ZSSLSERVERSOCKET_CPP


#include <zbasenet/zsslserversocket.h>
#include <zbasenet/zsslexception.h>

ZSSLSocketSelect*
ZSSLServerSocket::zaccept(void)
{
    ZSSLSocketSelect*wSSLClientSocket =ZServerSocket::zacceptTemplate<ZSSLSocketSelect>();
    if (wSSLClientSocket==nullptr)
                         return nullptr;

    wSSLClientSocket->Context = ZSSLAbstract::Context; // points context to SSL server context

    // Initiate SSL handshaking

      wSSLClientSocket->SSLObject = SSL_new(wSSLClientSocket->Context); // from the SSL server context copied
      if (SSL_set_fd(wSSLClientSocket->SSLObject, wSSLClientSocket->Fd )<=0)
              {
              getSSLError(_GET_FUNCTION_NAME_,
                                     ZS_SSLACCEPT,
                                     Severity_Error,
                                     "Cannot initiate SSL handshaking with client (SSL_set_fd)");
              wSSLClientSocket->zshutdown();
              if (BaseParameters->VerboseNet())
                      ZException.printLastUserMessage();
              return nullptr;
//                ZException.Thread_exit_abort();
               }

        if (SSL_accept(wSSLClientSocket->SSLObject) <= 0) {
            getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_SSLACCEPT,
                                   Severity_Error,
                                   "Cannot initiate SSL handshaking with client (SSL_accept)");
            wSSLClientSocket->zshutdown();
            if (BaseParameters->VerboseNet())
                    ZException.printLastUserMessage();
            return nullptr;
//                ZException.Thread_exit_abort();
                }

        if (BaseParameters->VerboseNet())
                fprintf(stdout,"%s>> SSL Thread successfully negociated SSL handshaking\n"
                        "Authenticating..\n",_GET_FUNCTION_NAME_);

    return wSSLClientSocket;
}// ZSSLServerSocket::zaccept

#ifdef __COMMENT__
ZSSLSocketSelect* zSSLaccept (void)
{
    ZSSLSocketSelect*wSSLClientSocket =
    wSSLClientSocket->Context = this->Context;// from the SSL server context copied

    wSSLClientSocket->SSLObject = SSL_new(wSSLClientSocket->Context); // from the SSL server context copied
    if (SSL_set_fd(wSSLClientSocket->SSLObject, wSSLClientSocket->Fd )<=0)
            {
            ZException.getSSLError(_GET_FUNCTION_NAME_,
                                   ZS_SSLACCEPT,
                                   Severity_Error,
                                   "Cannot initiate SSL handshaking with client (SSL_set_fd)");
            wSSLClientSocket->zshutdown();
            ZException.Thread_exit_abort();
             }

    if (SSL_accept(wSSLClientSocket->SSLObject) <= 0) {
        ZException.getSSLError(_GET_FUNCTION_NAME_,
                               ZS_SSLACCEPT,
                               Severity_Error,
                               "Cannot initiate SSL handshaking with client (SSL_accept)");
        wSSLClientSocket->zshutdown();
        ZException.Thread_exit_abort();
            }

}
#endif // __COMMENT__


#endif // ZSSLSERVERSOCKET_CPP
