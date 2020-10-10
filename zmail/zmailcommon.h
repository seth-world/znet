#ifndef ZMAILCOMMON_H
#define ZMAILCOMMON_H

enum zmail_status_type {
    zmail_nothing                           =     0,
    zmail_success                           =     1,
    zmail_timeout                           =     2,        // could be ANDED to get generic timeout error
    zmail_connect_timeout                   =     6,
    zmail_read_timeout                      =0x0012,
    zmail_smtp_transmit_error               =0x0020,
    zmail_badparams                         =0x0100,
    zmail_invalidparams                     =0x0200,
    zmail_encrypt_conn_timeout              =0x0042,
    zmail_socketisclosed                    =0xF000
};

struct ZMailBoxStat {
    int MailNb ;
    int RecentNb;
    int UnseenNb;
};


//! Functions
//!


bool isnumericdigit(char *pBuf);
char* getImapError(char * pBuf);
zmail_status_type
analyzeImapResponse(const char *pBuffer,int &pNum,char *pErrorCode,char *pErrorMessage);
int
getSequence (const char *pBuffer,char *pSequence,char *&pOutPtrEnd);

char* getSmtpError(char * pBuf);

#endif // ZMAILCOMMON_H

