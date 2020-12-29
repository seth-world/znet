#ifndef ZSMTP_H
#define ZSMTP_H



#include <QObject>
//#include <QtNetwork/QAbstractSocket>
//#include <QtNetwork/QSslSocket>
/*
#include <QString>
#include <QTextStream>
#include <QDebug>
#include <QtWidgets/QMessageBox>
#include <QByteArray>
*/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include <ztoolset/zutfstrings.h>

#include <zmail/zmailcommon.h>

#include <zbasenet/zsslabstract.h>
#include <zbasenet/zclientsocket.h>

//#include <zbasenet/zsslclientsocket.h>


class ZSmtp : public ZSSLAbstract, protected ZSocket
{


public:
  ZSmtp();
    ~ZSmtp();


    ZStatus smtpSSLAuthenticate(const utf8String &pUsername,
                                const utf8String &pPassword,
                                const SSLFileFormat_type pFormat=SFF_PEM);

    ZStatus sendMail(const utf8String &pMailBody,
                        const utf8String &pSubject,
                        const utf8String &pFrom,
                        const utf8String &pTo);

//    ZStatus readFromSocket(char *wBuffer,size_t wBufSize);
    ZStatus setup(const utf8String &pHostName, int pPort = 465, bool pNonBlocking=false, int pTimeout = 30000);

    void smtpQuit(void);
    char *getLastSmtpMessage (void);


    ZStatus smtpSendInstruction(const utf8String& pCommand, const int pExpected);
    ZStatus smtpSSLSendInstruction(const utf8String& pCommand, const int pExpected);
    ZStatus smtpSSLReadResponse(utf8String& pResponse, const int pExpected);

//signals:
//    void status( const QString &);

private slots:
  /*
    void stateChanged(QAbstractSocket::SocketState socketState);
    void errorReceived(QAbstractSocket::SocketError Error);
    void disconnected();
    void connected();
    void readyRead();
*/
private:
    enum states{Tls, HandShake ,Auth,User,Pass,rcpt,Mail,Data,Init,Body,Quit,Close};
    int State;

    bool Authenticated = false;

    utf8String Command;
    int SmtpCode=0;
    utf8String SmtpMessage;

};




#endif // ZSMTP_H
