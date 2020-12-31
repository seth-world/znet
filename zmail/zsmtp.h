#ifndef ZSMTP_H
#define ZSMTP_H


#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include <ztoolset/zutfstrings.h>

#include <zmail/zmailcommon.h>

//#include <zbasenet/zsslabstract.h>
//#include <zbasenet/zclientsocket.h>

#include <zmail/zmailabstract.h>

/**
 * @brief The ZSmtp class  extends ZMailAbstract to specificities of smtp
 */
class ZSmtp : public ZMailAbstract
{
public:
  ZSmtp();
  ~ZSmtp();


    ZStatus smtpSSLAuthenticate(const utf8String &pUsername,
                                const utf8String &pPassword,
                                const SSLFileFormat_type pFormat=SFF_PEM);

    ZStatus sendSimpleMail(utf8String &pMailBody,
                        const utf8String &pSubject,
                        const utf8String &pFrom,
                        const utf8String &pTo);

    ZStatus sendMimeMail(const utf8String &pFrom,
                          const utf8String &pTo,
                          const utf8String &pSubject,
                          const utf8String &pMailBody,
                          const uriString *pAttachmentFile,
                          int pOptions);
    ZStatus sendMimeMailOld(const utf8String &pFrom,
                            const utf8String &pTo,
                            const utf8String &pSubject,
                            const utf8String &pMailBody,
                            const uriString &pAttachmentFile,
                            int pOptions);

    ZStatus sendMimeMailMulti(const utf8String &pFrom,
                              zbs::ZArray<utf8String> &pTos,
                              const utf8String &pSubject,
                              const utf8String &pMailBody,
                              zbs::ZArray<uriString> &pAttachments,
                              int     pOptions);
    ZStatus smtpSendAttachement(const uriString &pAttachmentFile);

//    ZStatus readFromSocket(char *wBuffer,size_t wBufSize);
//    ZStatus setup(const utf8String &pHostName, int pPort = 465, bool pNonBlocking=false, int pTimeout = 30000);

/*    ZStatus setup(const utf8String &pHostName,
                  int pZSMOP,
                  int pPort ,
                  const char* pLogFile=nullptr,
                  bool pNonBlocking=false,
                  int pTimeout = 30000);
*/
    void smtpQuit(void);
    char *getLastSmtpMessage (void);



    ZStatus smtpSendInstruction(const utf8String& pCommand, const int pExpected);
    ZStatus smtpSSLSendWithReply(const utf8String& pCommand, const int pExpected, int &pResponse);
    ZStatus smtpSSLReadResponse(const int pExpected, int &pResponse);

    void analyzeEHLO(utf8String &pResponse);

 /*   ZStatus smtpSSLSend(const utf8String& pCommand);
    ZStatus smtpSSLSendHugeByChunks(ZDataBuffer& pContent);
    ZStatus smtpSSLSendHuge(ZDataBuffer& pContent);


    ZStatus openLog(const char* pLogname);
    void log(const char* pMessage,...);
    void logServer(const char* pMessage);
    void logClient(const char* pMessage);
    void logError(const char* pMessage,...);

    uriString generateLogfilename();

    void setPerformanceTracking (bool pPerf);
*/
    /** @brief displayPerformanceReport displays current network performance data associated to socket */
//    void displayPerformanceReport(FILE*pOutput=stdout);


    void setAttachmentChunkSize(ssize_t pChunk) {ChunkSize=pChunk;}

//signals:
//    void status( const QString &);


    size_t TotalSize=0;
    size_t CurrentSize=0;

    ssize_t ChunkSize=-1;

    utf8String ServerResponse;
    size_t ServerMaxSize=65635;
    utf8String ServerAddress;
    bool  ServerUtf8Capable=false;


private:
    enum states{Tls, HandShake ,Auth,User,Pass,rcpt,Mail,Data,Init,Body,Quit,Close};
    int State;

    bool Authenticated = false;

    utf8String Command;
    int SmtpCode=0;
    utf8String SmtpMessage;

    bool        PerformanceTrack = false;
    int         ZSMOP = ZSMOP_Nothing;  // refer to ZSmtpOption
    FILE*       SmtpLog=nullptr;


    const char* MIMEBoundary ="kkKKmimeboundaryKKkk";

};




#endif // ZSMTP_H
