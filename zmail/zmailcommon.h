#ifndef ZMAILCOMMON_H
#define ZMAILCOMMON_H
#include <ztoolset/zstatus.h>
#include <ztoolset/zdatabuffer.h>
#include <ztoolset/zutfstrings.h>
/*
enum zmail_status_type {
  zmail_nothing                           =     0,
  zmail_success                           =     1,
  zmail_timeout                           =     2,        // could be ANDED to get generic timeout error
  zmail_connect_timeout                   =     6,

  zmail_read_timeout                      =-0x1202,
  zmail_write_timeout                     =-0x1402,

  zmail_smtp_transmit_error               =-0x1801,
  zmail_badparams                         =-0x1802,
  zmail_invalidparams                     =-0x1804,
  zmail_encrypt_conn_timeout              =-0x1808,

  zmail_socketisclosed                    =-0x1810
};
*/
struct ZMailBoxStat {
    int MailNb ;
    int RecentNb;
    int UnseenNb;
};


// Functions

/* for imap error codes see Section 7.1 of [RFC3501]
 */

bool isnumericdigit(char *pBuf, int pSize=-1);
char* getImapError(char * pBuf);
ZStatus
analyzeImapResponse(const ZDataBuffer &pBuffer,int &pSequenceNum,utfcodeString &pSequence,utfcodeString& pImapCode,utfmessageString&pImapMessage);

ZStatus
analyzeImapResponse(const utf8String &pBuffer,
                    int &pSequenceNum,
                    utfcodeString &pSequence,
                    utfcodeString &pImapCode,
                    utfmessageString &pImapMessage);


ZStatus
analyzeSmtpResponse(const utf8String &pBuffer,
    int &pSequenceNum,
    utfcodeString &pSequence,
    utfcodeString &pImapCode,
    utfmessageString &pImapMessage);

//ZStatus analyzeImapResponse(const char *pBuffer,int &pNum,char *pErrorCode,char *pErrorMessage);
int
getSequence (const char *pBuffer, utfcodeString &pSequence, char *&pPtrNext);

char* getSmtpError(char * pBuf);

#endif // ZMAILCOMMON_H

