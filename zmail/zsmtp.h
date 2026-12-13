#ifndef ZSMTP_H
#define ZSMTP_H


#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include <ztoolset/utfvaryingstring.h>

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


    ZStatus smtpSSLAuthenticate(const utf8VaryingString &pUsername,
                                const utf8VaryingString &pPassword,
                                const SSLFileFormat_type pFormat=SFF_PEM);

    ZStatus sendSimpleMail(utf8VaryingString &pMailBody,
                        const utf8VaryingString &pSubject,
                        const utf8VaryingString &pFrom,
                        const utf8VaryingString &pTo);

    ZStatus sendMimeMail(const utf8VaryingString &pFrom,
                          const utf8VaryingString &pTo,
                          const utf8VaryingString &pSubject,
                          const utf8VaryingString &pMailBody,
                          const uriString *pAttachmentFile,
                          int pOptions);
    ZStatus sendMimeMailOld(const utf8VaryingString &pFrom,
                            const utf8VaryingString &pTo,
                            const utf8VaryingString &pSubject,
                            const utf8VaryingString &pMailBody,
                            const uriString &pAttachmentFile,
                            int pOptions);

    ZStatus sendMimeMailMulti(const utf8VaryingString &pFrom,
                              zbs::ZArray<utf8VaryingString> &pTos,
                              const utf8VaryingString &pSubject,
                              const utf8VaryingString &pMailBody,
                              zbs::ZArray<uriString> &pAttachments,
                              int     pOptions);
    ZStatus smtpSendAttachement(const uriString &pAttachmentFile);

//    ZStatus readFromSocket(char *wBuffer,size_t wBufSize);
//    ZStatus setup(const utf8VaryingString &pHostName, int pPort = 465, bool pNonBlocking=false, int pTimeout = 30000);

/*    ZStatus setup(const utf8VaryingString &pHostName,
                  int pZSMOP,
                  int pPort ,
                  const char* pLogFile=nullptr,
                  bool pNonBlocking=false,
                  int pTimeout = 30000);
*/
    void smtpQuit(void);
    char *getLastSmtpMessage (void);



    ZStatus smtpSendInstruction(const utf8VaryingString& pCommand, const int pExpected);
    ZStatus smtpSSLSendWithReply(const utf8VaryingString& pCommand, const int pExpected, int &pResponse);
    ZStatus smtpSSLReadResponse(const int pExpected, int &pResponse);

    void analyzeEHLO(utf8VaryingString &pResponse);

 /*   ZStatus smtpSSLSend(const utf8VaryingString& pCommand);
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

    utf8VaryingString ServerResponse;
    size_t ServerMaxSize=65635;
    utf8VaryingString ServerAddress;
    bool  ServerUtf8Capable=false;


private:
    enum states{Tls, HandShake ,Auth,User,Pass,rcpt,Mail,Data,Init,Body,Quit,Close};
    int State;

    bool Authenticated = false;

    utf8VaryingString Command;
    int SmtpCode=0;
    utf8VaryingString SmtpMessage;

    bool        PerformanceTrack = false;
    int         ZSMOP = ZSMOP_Nothing;  // refer to ZSmtpOption
    FILE*       SmtpLog=nullptr;


    const char* MIMEBoundary ="kkKKmimeboundaryKKkk";

};




#endif // ZSMTP_H
