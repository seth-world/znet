#ifndef ZMAILABSTRACT_H
#define ZMAILABSTRACT_H

#include <ztoolset/utfvaryingstring.h>

#include <zmail/zmailcommon.h>

#include <zbasenet/zsslabstract.h>
#include <zbasenet/zsocket.h>

enum ZSmtpOption
{
  ZSMOP_Nothing = 0,

  ZSMOP_LOG         = 0x000001,    /* set log on (default is off) */

  /* client characteristics */
  ZSMOP_TLS         = 0x000002,
  ZSMOP_STARTTLS    = 0x000006, /* depends on port */
  ZSMOP_DIRECTTLS   = 0x00000A, /* depends on port */

  ZSMOP_PERFORMANCE = 0x000010, /* performance tracking on (default is off) */

  /* mail format and characteristics */
  /* options below have to be adjusted with smtp server capabilities given after EHLO message */

  /* if none of below option is specified encoding is set to US-ASCII             */
  ZSMOP_UTF8        = 0x000400,      /* encoding utf-8  overrides US-ASCII */
  ZSMOP_LATIN1      = 0x000800,      /* encoding ISO-8859-1 exclusive to (overrides) ZSMOP_UTF8  */


  /* if none of options below is specified, text format is plain text */
  ZSMOP_BODYPLAIN   = 0x010000,      /* mail message body is plain text  : default */
  ZSMOP_BODYRTF     = 0x020000,      /* mail message body is rtf text  */
  ZSMOP_BODYHTML    = 0x030000,      /* mail message body is html - exclusive to (overrides) ZSMOP_BODYPLAIN  */
// not allowed:  ZSMOP_BODYXHTML   = 0x040000,      /* mail message body is xhtml - exclusive to (overrides) ZSMOP_BODYPLAIN  */

  ZSMOP_MIME_Mask   = 0xFF0000

};

struct ZSMOP_MIME_struct {
  int ZSMOP;
  const char* MIME;
};


class ZMailAbstract: public ZSSLAbstract, protected ZSocket
{
public:
  ZMailAbstract();
  ~ZMailAbstract();

  using ZSocket::isActive;
  using ZSocket::zshutdown;

  ZStatus setup(const utf8VaryingString &pHostName,
                int pZSMOP,
                int pPort ,
                const char* pLogFile=nullptr,
                bool pNonBlocking=false,
                int pTimeout = 30000);

  ZStatus SSLConnect(const SSLFileFormat_type pFormat);

  ZStatus smtpSSLAuthenticate(const utf8VaryingString &pUsername,
      const utf8VaryingString &pPassword,
      const SSLFileFormat_type pFormat=SFF_PEM);

  ZStatus SSLSend(const utf8VaryingString& pCommand);
  ZStatus SSLSendHugeByChunks(ZDataBuffer& pContent);
  ZStatus SSLSendHuge(ZDataBuffer& pContent);


  ZStatus openLog(const char* pLogname);
  void log(const char* pMessage,...);
  void logServer(const char* pMessage);
  void logClient(const char* pMessage);
  void logError(const char* pMessage,...);

  uriString generateLogfilename();

  void setPerformanceTracking (bool pPerf);

  /** @brief displayPerformanceReport displays current network performance data associated to socket */
  void displayPerformanceReport(FILE*pOutput=stdout);


  size_t TotalSize=0;
  size_t CurrentSize=0;

  ssize_t ChunkSize=-1;

  utf8VaryingString ServerResponse;
  size_t ServerMaxSize=65635;
  utf8VaryingString ServerAddress;
  bool  ServerUtf8Capable=false;


protected:

  bool Authenticated = false;

  utf8VaryingString Command;
  int SmtpCode=0;
  utf8VaryingString SmtpMessage;

  bool        PerformanceTrack = false;
  int         ZSMOP = 0;  // refer to ZSmtpOption
//  int         ZSMOP = ZSMOP_Nothing;  // refer to ZSmtpOption
  FILE*       SmtpLog=nullptr;


  const char* MIMEBoundary ="kkKKmimeboundaryKKkk";


};

const char* getZSMOMIME(int pZSMOP);

#endif // ZMAILABSTRACT_H
