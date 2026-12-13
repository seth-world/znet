#ifndef ZSMTP_CPP
#define ZSMTP_CPP

#include <netdb.h>
#include <arpa/inet.h> //inet_addr
#include <sys/socket.h>

#include "zsmtp.h"

#include <iostream>
#include <zmail/zmailcommon.h>

#include <ztoolset/zexceptionmin.h>
#include <ztoolset/zstatus.h>

//#include <zbasenet/zsslabstract.h>
//#include <zbasenet/zclientsocket.h>



/**


IMAP uses port 143, but SSL/TLS encrypted IMAP uses port 993.
POP uses port 110, but SSL/TLS encrypted POP uses port 995.
SMTP uses port 25, but SSL/TLS encrypted SMTP uses port 465.
SMTP systems that offer message submission over port 587 require
clients to use STARTLS to upgrade the connection and also require a username and password to authenticate



References:
https://tools.ietf.org/html/rfc5321
https://www.samlogic.net/articles/smtp-commands-reference.htm


smtp send mail protocol sequence : typical short session
--------------------------------
<connection to server::port>
S:"220"
C:"EHLO localhost\r\n"
S:"220" or "250"
C:"STARTTLS\r\n"
S:"250"
->startEncryption
C:EHLO localhost\r\n"
S:"250"
C:"AUTH LOGIN\r\n"
S:"334"
//GMAIL is using XOAUTH2 protocol, which basically means that password and username has to be sent in base64 coding
//https://developers.google.com/gmail/xoauth2_protocol
C:<usernameB64encoded>"\r\n"
S:"334"
C:<passwordB64encoded>"\r\n"
S:"235"

//Appearantly for Google it is mandatory to have MAIL FROM and RCPT email formated the following way -> <email@gmail.com>

C:"MAIL FROM:<"<senderemailaddress>">\r\n"
S:"250"

C:"RCPT TO:<"<recipientmailaddress>">\r\n"
S:"250 OK"
[  C:"RCPT TO:<"<recipientmailaddress>">\r\n"
S:"250 OK"
... ]  as many times as CC recipients
// server returns "550" -> recipient is known not to be a deliverable address
C:"DATA\r\n"
S:"354"
C:<messagetext>"\r\n.\r\n"
S:"250"
// quit smtp session
C:"QUIT\r\n"
S:"250"
 */

ZSmtp::ZSmtp( )
{

}



ZSmtp::~ZSmtp()
{
  if (isActive())
        smtpQuit();
//  if (SmtpLog!=nullptr)
//    fclose(SmtpLog);
}





/* source : RFC 5321 */
  /*
   500  Syntax error, command unrecognized (This may include errors such
      as command line too long)

   501  Syntax error in parameters or a// NO: this is desallocating memory not allocated by this programrguments

   502  Command not implemented (see Section 4.2.4)

   503  Bad sequence of commands

   504  Command parameter not implemented

   535  Bad credentials


   211  System status, or system help reply

   214  Help message (Information on how to use the receiver or the
      meaning of a particular non-standard command; this reply is useful
      only to the human user)


   220  <domain> Service ready

   221  <domain> Service closing transmission channel

   421  <domain> Service not available, closing transmission channel
      (This may be a reply to any command if the service knows it must
      shut down)


   250  Requested mail action okay, completed

   251  User not local; will forward to <forward-path> (See Section 3.4)

   252  Cannot VRFY user, but will accept message and attempt delivery
      (See Section 3.5.3)

   455  Server unable to accommodate parameters

   555  MAIL FROM/RCPT TO parameters not recognized or not implemented

   450  Requested mail action not taken: mailbox unavailable (e.g.,
      mailbox busy or temporarily blocked for policy reasons)

   550  Requested action not taken: mailbox unavailable (e.g., mailbox
      not found, no access, or command rejected for policy reasons)

   451  Requested action aborted: error in processing

   551  User not local; please try <forward-path> (See Section 3.4)

   452  Requested action not taken: insufficient system storage

   552  Requested mail action aborted: exceeded storage allocation

   553  Requested action not taken: mailbox name not allowed (e.g.,
      mailbox syntax incorrect)

   354  Start mail input; end with <CRLF>.<CRLF>

   554  Transaction failed (Or, in the case of a connection-opening
      response, "No SMTP service here")


Sender reply codes
    ------------------

    2yz  Positive Completion reply
        The requested action has been successfully completed.  A new
    request may be initiated.

    3yz  Positive Intermediate reply

    4yz  Transient Negative Completion reply

    5yz  Permanent Negative Completion reply

   */

const char* decode_SmtpCode(int pResponse)
{
  switch (pResponse)
  {
  case 250:
    return "OK ";
  case 354:
    return "DATA received : Server is waiting for message data.";
  case 235:
    return "Credentials accepted";
  case 334:
    return "Server is waiting for credentials.";

  case 500:
    return "Syntax error, command unrecognized";
  case 501:
    return "Syntax error in parameters or arguments";
  case 502:
    return "Command not implemented : cannot understand your message.";
  case 503:
    return "Bad sequence of commands";
  case 504:
    return "Command parameter not implemented";
  case 535:
    return "Bad credentials";
  case 421:
    return "<domain> Service not available, closing transmission channel";
  case 455:
    return "Server unable to accommodate parameters";
  case 555:
    return "MAIL FROM/RCPT TO parameters not recognized or not implemented";
  case 450:
    return "Requested mail action not taken: mailbox unavailable";
  case 550:
    return "Requested action not taken: mailbox unavailable or invalid mail address.";
  case 451:
    return "Requested action aborted: error in processing";
  case 551:
    return "User not local; please try <forward-path>";
  case 452:
    return "Requested action not taken: insufficient system storage";
  case 552:
    return "Requested mail action aborted: exceeded storage allocation";
  case 553:
    return "Requested action not taken: mailbox name not allowed ";
  case 554:
    return "Transaction failed or No SMTP service here";

  default:
    return "unknown smtp status";
  }

}//decode_SmtpCode

ZStatus ZSmtp::smtpSSLReadResponse( const int pExpected,int& pResponse)
{
  const ssize_t wSizeToRead=1024;
  utf8VaryingString pResponseCode;

  ServerResponse.allocateBytes(wSizeToRead);
  ZStatus wSt=ZSSLAbstract::zread(ServerResponse,wSizeToRead);
  if (wSt!=ZS_SUCCESS)
    {
      logError(ZException.formatFullUserMessage().toCChar());
      zshutdown();
      return wSt;
    }

//  fprintf(stdout,"Received>>%s\n",pResponse.toCChar());
  logServer(ServerResponse.toCChar());

  pResponseCode.strnset(ServerResponse.toUtf(),3);
//  int pResponse = pResponseCode.toInt();
  pResponse=pResponseCode.toInt();
/*  if (pResponse==354)
    return ZS_IMAPWAITNEXT;
  if (pResponse==250)
    return ZS_SUCCESS;
*/
  if (pResponse!=pExpected)
    {
    ZException.setMessage("ZSmtp::smtpSSLReadResponse",
                          ZS_SMTP_ERROR,
                          Severity_Error,
                          "Smtp server says <%s>",ServerResponse.toCChar());
    ZException.setComplement("smtp server error code <%d> <%s>",pResponse,decode_SmtpCode(pResponse));

    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
    return (ZS_SMTP_ERROR);
    }
  return ZS_SUCCESS;
}//smtpSSLReadResponse

/* Extract following fields
 *  [78.120.62.4]   -> server ip address
250-SIZE 35882577   -> maximum message size
250-8BITMIME        -> transmit format
250-AUTH LOGIN PLAIN XOAUTH2 PLAIN-CLIENTTOKEN OAUTHBEARER XOAUTH  ->Authentication possibilities
250-ENHANCEDSTATUSCODES
250-PIPELINING
250-CHUNKING
250 SMTPUTF8    ->RFC 6531 internationalization
*/



void ZSmtp::analyzeEHLO(utf8VaryingString& pResponse)
{
  /* extract server ip address */
  utf8VaryingString wServerAddress;
  utf8_t* wPtr2;
  size_t wServerMaxSize=0;

  utf8_t* wPtr=utfFindEnquoted<utf8_t>(pResponse.Data,'[',']');
  if (wPtr)
  {
    ServerAddress=wServerAddress=wPtr;
    free (wPtr);
    log("Server address is <%s>\n",ServerAddress.toCChar());
  }
  else
    log("Server address not found in server response\n");



   /* extract size */

  while (true)
  {
    wPtr =pResponse.strstr((const utf8_t*)"-SIZE ");
    if (wPtr==nullptr)
    {
      log("Server maximum size not found in server response\n");
      break;
    }
    wPtr += sizeof("-SIZE ")-1;
    wPtr2=wPtr;
    while (utfIsdigit(*wPtr2))
                wPtr2++;
    wPtr2--;
    int wPow=1;
    while (wPtr2 >= wPtr)
        {
      wServerMaxSize += (size_t)(utftoint(*wPtr2--) * wPow) ;
        wPow *= 10;
        }
    ServerMaxSize = wServerMaxSize  ;
    log("Server maximum size is <%ld>\n",ServerMaxSize);
    break;
    }// while true

/* UTF-8 capable */

    ServerUtf8Capable = pResponse.strstr((const utf8_t*)" SMTPUTF8")!=nullptr;
    log("Server is utf-8 capable <%s>\n",ServerUtf8Capable?"Yes":"No");
    return;
}

ZStatus ZSmtp::smtpSSLSendWithReply(const utf8VaryingString& pCommand, const int pExpected,int& pResponse)
{
  ssize_t wSizeWritten;
//  fprintf(stdout,"Sending>>%s\n",pCommand.toCChar());

  logClient(pCommand.toCChar());


//  ZStatus wSt=ZSSLAbstract::zwrite(pCommand,wSizeWritten);
  ZStatus wSt=_SSLwrite(pCommand.Data,pCommand.ByteSize-1,wSizeWritten);
  if (wSt!=ZS_SUCCESS)
      {
      logError(ZException.formatFullUserMessage().toCChar());
      zshutdown();
      return wSt;
      }
  return smtpSSLReadResponse(pExpected,pResponse);
}//SSLSendInstruction


ZStatus ZSmtp::smtpSendInstruction(const utf8VaryingString& pCommand, const int pExpected)
{
  ssize_t wSizeWritten;
  utf8VaryingString wBuffer;
  const ssize_t wSizeToRead=1024;

//  ZStatus wSt=_SSLwrite(pCommand.Data,pCommand.ByteSize-1,wSizeWritten);
  ZStatus wSt=ZSocket::_write(pCommand.Data,pCommand.ByteSize-1,wSizeWritten);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }
  wSt=ZSocket::zread(wBuffer,wSizeToRead);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  int wResponse = wBuffer.toInt();
  if ((wResponse!=pExpected)&&(wResponse!=250))
  {
    ZException.setMessage("ZSmtp::SSLSmtpclientConnect",ZS_SMTP_ERROR,Severity_Error,"Smtp server says <%s>",wBuffer.toCChar());
    ZException.setComplement("smtp server error code <%d> <%s>",wResponse,decode_SmtpCode(wResponse));
    zshutdown();
    return (ZS_SMTP_ERROR);
  }
  return ZS_SUCCESS;
}//smtpSendInstruction


/**
 * @brief ZClientSocket::clientConnect network connect over the client socket using ZBase protocol
 * Send credentials for base Authentication.
 * Protocol :
 *
 * at each written block, server returns a ZNetException object content :
 * - empty, with Status set to ZS_SUCCESS if successfull
 * - with server ZExceptionBase content, in case of error.
 * @param pUsername
 * @param pPassword
 * @param pCertificate pathname to a file containing a local copy of certificate.
 * This certificate will be used to validate the one obtained from server.
 * If equals nullptr (default value), then no server certificate validation is made.
 * @param pFormat a SSLFileFormat_type describing the format of the given pCertificate (if any).
 * Defaulted to SFF_PEM (PEM format).
 *
 *
 * <connection to server::port> with explicit TLS encryption startup : port 587 or port 2525
// <all this sequence must be missed>
  S:"220"
  C:"EHLO localhost\r\n"
  S:"220" or "250"
  C:"STARTTLS\r\n"
  S:"250"
// <end all this sequence must be missed>
->startEncryption
  C:EHLO localhost\r\n"
  S:"250"
  C:"AUTH LOGIN\r\n"
  S:"334"
//GMAIL is using XOAUTH2 protocol, which basically means that password and username has to be sent in base64 coding
// see https://developers.google.com/gmail/xoauth2_protocol
  C:<usernameB64encoded>"\r\n"
  S:"334"
  C:<passwordB64encoded>"\r\n"
  S:"235"


To an encrypted port : port 465

->connect, start immediately encryption
S:"220"
C:"EHLO localhost\r\n"  (encrypted message)
S:"250"
C:"AUTH LOGIN\r\n"
S:"334"
//GMAIL is using XOAUTH2 protocol, which basically means that password and username has to be sent in base64 coding
// see https://developers.google.com/gmail/xoauth2_protocol
  C:<usernameB64encoded>"\r\n"
  S:"334"
  C:<passwordB64encoded>"\r\n"
  S:"235"

 *
 * @return
 */
ZStatus
ZSmtp::smtpSSLAuthenticate(const utf8VaryingString &pUsername,
    const utf8VaryingString &pPassword,
    const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wU8Buffer,wU8Pass,wU8Return;
  int wResponse=0;

#ifdef __COMMENT__
    if (!isActive())
      {
        ZException.setMessage("ZSmtp::SSLSmtpclientConnect",ZS_SOCKCONNECT,Severity_Error,"Socket is not connected to <%s:%d>",
            ZSocket::HostName.toCChar(),ZSocket::Port);
        return ZS_SOCKCONNECT;
      }
    if (ZSocket::zconnect()!=ZS_SUCCESS) // either IPV4 or IPV6, points to the same data buffer
        {
          ZException.getErrno(-1,
              _GET_FUNCTION_NAME_,
              ZS_SOCKCONNECT,
              Severity_Error,
        "Error while connecting smtp server <%s:%d>",ZSocket::HostName.toCChar(),ZSocket::Port);
          zshutdown();
          return ZS_SOCKCONNECT;
        }

    /* if OK start encryption */
  //----------SSL handshaking initiation---------------------------
  wSt= initClientHandShake((ZSocket*)this);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

//  if (__ZNETVERBOSE__)
  logServer(getSSLServerInformation().toCChar());
#endif // __COMMENT__

  wSt= SSLConnect(pFormat);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  wSt=smtpSSLReadResponse(220,wResponse);
  if (wSt!=ZS_SUCCESS)
  {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_SMTP_ERROR,Severity_Error,"Invalid first message from smtp server. See lower exception for server message.");
    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
    return wSt;
  }
  wSt=smtpSSLSendWithReply("EHLO localhost\r\n",250,wResponse);
  if (wSt!=ZS_SUCCESS)
    {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_AUTHREJECTED,Severity_Error,"Welcome message rejected by smtp server. See lower exception for server message.");
    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
    return wSt;
    }

  analyzeEHLO(ServerResponse);

  wSt=smtpSSLSendWithReply("AUTH LOGIN\r\n",334,wResponse);
  if (wSt!=ZS_SUCCESS)
    {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_AUTHREJECTED,Severity_Error,"Authorization login instruction rejected by smtp server. See lower exception for server message.");
    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
    return wSt;
    }

  wU8Buffer=pUsername;
  wU8Buffer.encodeB64();
  wU8Buffer.add("\r\n");

  wSt=smtpSSLSendWithReply(wU8Buffer,334,wResponse);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  wU8Pass=pPassword;
  wU8Pass.encodeB64();
  wU8Pass.add("\r\n");

  wSt=smtpSSLSendWithReply(wU8Pass,235,wResponse);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  return ZS_SUCCESS;

}// SSLSmtpclientConnect


#ifdef __COMMENT__
uriString ZSmtp::generateLogfilename()
{
  uriString wName = "smtplog";
//  wName += ZDateFull::currentDateTime().toUTC().toCChar();  // for debug : no date/time
  wName += ".log";
  return wName;
}


ZStatus ZSmtp::openLog(const char* pLogname)
{
  SmtpLog =  fopen (pLogname,"w");
  if (SmtpLog==nullptr)
  {
    fprintf(stderr,"ZSmtp::openLog-E-IVLOGFIL Cannot open log file <%s>.SmtpMessage loggin disabled.\n",pLogname);
    ZSMOP &= ~ZSMOP_LOG;
  }
  else
  {
    fprintf(SmtpLog,"ZSmtp::start starting smtp session at <%s>\n",ZDateFull::currentDateTime().toLocaleFormatted().toCChar());
    fprintf(SmtpLog," Performance tracking is %s\n",PerformanceTrack?"activated":"disabled");
    ZSMOP |= ZSMOP_LOG;
  }
}

void ZSmtp::setPerformanceTracking (bool pPerf)
{
  /*  PerformanceTrack=pPerf;
  if (pPerf)
    ZVerbose |= ZVB_NetStats;
  else
    ZVerbose &= ~ ZVB_NetStats;
*/
  setSocketPerformance(pPerf);

  log(" Performance tracking is %s\n",PerformanceTrack?"activated":"disabled");
}

void ZSmtp::displayPerformanceReport(FILE*pOutput)
{
  ZDataBuffer wZDB;
  int wWritten;
  utf8VaryingString wReport = ZSocket::SocketPMS->getSocketReport();
  fwrite(wReport.toCChar(),wReport.ByteSize,1, pOutput);
}

void ZSmtp::logServer(const char* pMessage)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  fprintf(SmtpLog,"Server>%s",pMessage);
  fflush(SmtpLog);

}
void ZSmtp::logClient(const char* pMessage)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  fprintf(SmtpLog,"Client>%s",pMessage);
  fflush(SmtpLog);
}
void ZSmtp::logError(const char* pMessage,...)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  char wMessage [300];
  va_list arglist;
  va_start (arglist, pMessage);
  vsnprintf(wMessage,250,pMessage,arglist);
  va_end(arglist);
  fprintf(SmtpLog,"Error>%s",wMessage);
  fflush(SmtpLog);
}
void ZSmtp::log(const char* pMessage,...)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  char wMessage [300];
  va_list arglist;
  va_start (arglist, pMessage);
  vsnprintf(wMessage,250,pMessage,arglist);
  va_end(arglist);
  fprintf(SmtpLog,wMessage);
  fflush(SmtpLog);
}
/*
ZStatus ZSmtp::setup(const utf8VaryingString &pHostName,
    int pPort,
    bool pNonBlocking,
    int pTimeout)
{
  ZSMOP=ZSMOP_DIRECTTLS | ZSMOP_BODYPLAIN;

  ZStatus wSt=ZSocket::zsetup(pHostName,pPort,AF_UNSPEC,pNonBlocking,pTimeout,pTimeout);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  return ZSSLAbstract::createTLSClientContext();
}
*/
ZStatus ZSmtp::setup(const utf8VaryingString &pHostName,
                    int pZSMOP,
                    int pPort,
                    const char *pLogFile,
                    bool pNonBlocking,
                    int pTimeout)
{
  ZSMOP = pZSMOP;

  /* smtp messages loggin */
  if (pLogFile!=nullptr)
  {
    openLog(pLogFile);
  } //  if (pLogFile!=nullptr)
  else
  /* if no log file name but option is required, then propose a logfile name */
  {
    if (ZSMOP & ZSMOP_LOG)
    {
      openLog(generateLogfilename().toCChar());
    }
  }

  setPerformanceTracking(ZSMOP & ZSMOP_PERFORMANCE);

  ZStatus wSt=ZSocket::zsetup(pHostName,pPort,AF_UNSPEC,pNonBlocking,pTimeout,pTimeout);
  if (wSt!=ZS_SUCCESS)
    {
    logError(ZException.formatFullUserMessage().toCChar());
    return wSt;
    }
  wSt= ZSSLAbstract::createTLSClientContext();
  if (wSt!=ZS_SUCCESS)
  {
    logError(ZException.formatFullUserMessage().toCChar());
    return wSt;
  }
  return wSt;
}
#endif // __COMMENT__

/*
plain text mail
---------------
C:"MAIL FROM:<"<senderemailaddress>">\r\n"
S:"250"

C:"RCPT TO:<"<recipientmailaddress>">\r\n"
S:"250 OK"
[  C:"RCPT TO:<"<recipientmailaddress>">\r\n"
S:"250 OK"
... ]  as many times as CC recipients
// server returns "550" -> recipient is known not to be a deliverable address
C:"DATA\r\n"
S:"354"
C:<messagetext>"\r\n.\r\n"
S:"250"

*/
#include <stdarg.h>

ZStatus ZSmtp::sendSimpleMail(utf8VaryingString &pMailBody,
                        const utf8VaryingString &pSubject,
                        const utf8VaryingString &pFrom,
                        const utf8VaryingString &pTo)
{

  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wBuffer;
  int wResponse=0;

  TotalSize = pMailBody.ByteSize;
  TotalSize += 1000 ;

  CurrentSize = 0;

  log("sendSimpleMail subject <%s>\n",pSubject.toCChar());

/* smtp header */
  wBuffer.sprintf("MAIL FROM:<%s>\r\n",pFrom.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  wBuffer.sprintf("RCPT TO:<%s>\r\n",pTo.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */
  wSt=smtpSSLSendWithReply("DATA\r\n",354,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */
/* mail data */
  wBuffer.sprintf("To: %s\r\n",pTo.toCChar() );
  wBuffer.addsprintf("From: %s\r\n",pFrom.toCChar() );
  wBuffer.addsprintf("Subject: %s\r\n\r\n",pSubject.toCChar() );
  CurrentSize += 300;

  pMailBody.replace("\n","\r\n");
  wBuffer += pMailBody;

  wBuffer.add("\r\n.\r\n" );

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt==ZS_SUCCESS)
      CurrentSize += pMailBody.ByteSize;
  log("mail sent at <%s> with returned smtp status <%d> <%s> ZStatus <%s>\n",
      ZDateFull::currentDateTime().toFormatted().toCChar(),
      wResponse,
      decode_SmtpCode(wResponse),
      decode_ZStatus(wSt));

  return wSt;     /* no shutdown here in case of error */
} //sendSimpleMail



/*   content of a MIME mail with attachment
 * ------------------------------------------
 *  sources
 *    <http://www.gentle.it/alvise/smtp.htm>
 *    <https://www.codeguru.com/cpp/i-n/internet/email/article.php/c3405/EMail-File-Attachments-Using-MIME.htm>
 *
 *  here below a skeleton for mail data
 * -------------------------------------
From: <donald.duck@disney.com> CRLF
To: <mickey.mouse@disney.com> CRLF
Subject: foobar CRLF
MIME-Version: 1.0 CRLF
Content-Type: multipart/mixed; CRLF
 boundary= "KkK170891tpbkKk__FV_KKKkkkjjwq" CRLF
CRLF
--KkK170891tpbkKk__FV_KKKkkkjjwq CRLF
Content-Type: text/plain; charset=US-ASCII CRLF
CRLF
here goes the text message CRLF
CRLF
--KkK170891tpbkKk__FV_KKKkkkjjwq CRLF
Content-Type: application/octet-stream CRLF
Content-Transfer-Encoding: base64 CRLF
Content-Disposition: attachment; CRLF
 filename= "suggested name of the attachment" CRLF
CRLF
here goes the Base64 encoded attachment CRLF
--KkK170891tpbkKk__FV_KKKkkkjjwq-- CRLF
CRLF.CRLF
*/

ZStatus
ZSmtp::sendMimeMail(const utf8VaryingString &pFrom,
                    const utf8VaryingString &pTo,
                    const utf8VaryingString &pSubject,
                    const utf8VaryingString &pMailBody,
                    const uriString* pAttachmentFile,
                    int     pOptions)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wBuffer;
  int wResponse=0;
/* before sending : an evaluation of mail size must be done :
 * attachment file size (test if exist fimail sent atrst, then get its size)
 * mail message size
 * evaluation of total mail data size
 */
  log("sendMimeMail mail subject <%s> \n",pSubject.toCChar());

  TotalSize = pMailBody.ByteSize;
  if (pAttachmentFile)
      TotalSize += size_t(double(200 + (pAttachmentFile->getFileSize()) * 1.3)) ; /* because B64 encoding */
  TotalSize += 2000 ;

  CurrentSize = 0;

/* smtp header */
  wBuffer.sprintf("MAIL FROM:<%s>\r\n",pFrom.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  wBuffer.sprintf("RCPT TO:<%s>\r\n",pTo.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */



  wSt=smtpSSLSendWithReply("DATA\r\n",354,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  CurrentSize += 100;

/* mail data */

  wBuffer.sprintf("From: %s\r\n",pFrom.toCChar() );
  wBuffer.addsprintf("To: %s\r\n",pTo.toCChar() );
  wBuffer.addsprintf("Subject: %s\r\n",pSubject.toCChar() );
  wBuffer+=   "MIME-Version: 1.0\r\n"
              "Content-Type: multipart/mixed;\r\n";

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 100;

  wBuffer.sprintf("      boundary=\"%s\" \r\n\r\n",MIMEBoundary); /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

/* mail message starting */
  wBuffer.sprintf("--%s\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;
/* mail message type and encoding : type text/plain or text/html    charset=US-ASCII UTF8 ISO8859-1 according server capabilities */

  const char* wMimeText = "text/plain";
  const char* wCharSet  = "US-ASCII" ;

  wMimeText = getZSMOMIME(pOptions);

  if (pOptions & ZSMOP_UTF8)
    wCharSet = "UTF-8";
  else
    if (pOptions & ZSMOP_LATIN1)
      wCharSet = "ISO-8859-1";


/* here is set body message type and encoding */
  wBuffer.sprintf("Content-Type: %s; charset=%s \r\n\r\n", /* nota bene : double CRLF */
                  wMimeText,wCharSet);


  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 300;

/* mail message */
  wBuffer = pMailBody;
  wBuffer += "\r\n\r\n";    /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += pMailBody.ByteSize + 5 ;
  if (pAttachmentFile)
    {
    if (pAttachmentFile->exists())
        {
          wSt=smtpSendAttachement(*pAttachmentFile);
          if (wSt!=ZS_SUCCESS)
            return wSt;
        }
        else
          log("ZSmtp::sendMimeMail-E Attachment file <%s> does not exist- Mail is sent without attachment.\n",
              pAttachmentFile->toCChar());
    }
  /* end attachments */
  wBuffer.sprintf("--%s--\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  wBuffer="\r\n.\r\n";
  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);

  log("mail sent at <%s> with returned smtp status <%d> <%s> ZStatus <%s>\n",
      ZDateFull::currentDateTime().toFormatted().toCChar(),
      wResponse,
      decode_SmtpCode(wResponse),
      decode_ZStatus(wSt));
  return wSt;
}//sendMimeMail

ZStatus
ZSmtp::sendMimeMailOld(const utf8VaryingString &pFrom,
                      const utf8VaryingString &pTo,
                      const utf8VaryingString &pSubject,
                      const utf8VaryingString &pMailBody,
                      const uriString &pAttachmentFile,
                      int     pOptions)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wBuffer;
  int wResponse=0;
  /* before sending : an evaluation of mail size must be done :
 * attachment file size (test if exist first, then get its size)
 * mail message size
 * evaluation of total mail data size
 */
  log("sendMimeMail mail subject <%s> \n",pSubject.toCChar());
  if (!pAttachmentFile.exists())
  {
    wBuffer.sprintf("Attachement file <%s> not found : mail send cancelled status ZS_FILENOTEXIST",pAttachmentFile.toCChar());
    logError(wBuffer.toCChar());
    return ZS_FILENOTEXIST;
  }
  TotalSize = pMailBody.ByteSize;
  TotalSize += size_t(double(pAttachmentFile.getFileSize()) * 1.3) ; /* because B64 encoding */
  TotalSize += 2000 ;

  CurrentSize = 0;

  /* smtp header */
  wBuffer.sprintf("MAIL FROM:<%s>\r\n",pFrom.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  wBuffer.sprintf("RCPT TO:<%s>\r\n",pTo.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */



  wSt=smtpSSLSendWithReply("DATA\r\n",354,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  CurrentSize += 100;

  /* mail data */

  wBuffer.sprintf("From: %s\r\n",pFrom.toCChar() );
  wBuffer.addsprintf("To: %s\r\n",pTo.toCChar() );
  wBuffer.addsprintf("Subject: %s\r\n",pSubject.toCChar() );
  wBuffer+=   "MIME-Version: 1.0\r\n"
             "Content-Type: multipart/mixed;\r\n";

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 100;

  wBuffer.sprintf("      boundary=\"%s\" \r\n\r\n",MIMEBoundary); /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  /* mail message starting */
  wBuffer.sprintf("--%s\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  /* mail message type and encoding : type text/plain or text/html    charset=US-ASCII UTF8 ISO8859-1 according server capabilities */

  const char* wMimeText = "text/plain";
  const char* wCharSet  = "US-ASCII" ;

  wMimeText = getZSMOMIME(pOptions);

  if (pOptions & ZSMOP_UTF8)
    wCharSet = "UTF-8";
  else
      if (pOptions & ZSMOP_LATIN1)
    wCharSet = "ISO-8859-1";


  /* here is set body message type and encoding */
  wBuffer.sprintf("Content-Type: %s; charset=%s \r\n\r\n", /* nota bene : double CRLF */
      wMimeText,wCharSet);


  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 300;

  /* mail message */
  wBuffer = pMailBody;
  wBuffer += "\r\n\r\n";    /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += pMailBody.ByteSize + 5 ;

  /* attachment */

  wBuffer.sprintf("--%s\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;


  wBuffer.sprintf("Content-Type: application/octet-stream \r\n"
                  "Content-Transfer-Encoding: base64 \r\n"
                  "Content-Disposition: attachment; \r\n"
                  " filename=\"%s\"\r\n\r\n",                    /* nota bene : double CRLF */
      pAttachmentFile.getBasename().toCChar());

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 200 ;

  ZDataBuffer wZDB;
  wSt=pAttachmentFile.loadContent(wZDB);
  if (wSt!=ZS_SUCCESS)  /* here must cancel mail send */
  {
    logError("Mail interruption by client.Mail reset transmitted.");
    logError(ZException.formatFullUserMessage().toCChar());
    wSt=smtpSSLSendWithReply("RSET\r\n",250,wResponse); /* send Reset to server to forget current mail */
    return wSt;
  }
  wSt=wZDB.encryptB64();
  if (wSt!=ZS_SUCCESS)  /* here must cancel mail send */
  {
    logError("Mail interruption by client. Mail reset transmitted.");
    logError(ZException.formatFullUserMessage().toCChar());
    wSt=smtpSSLSendWithReply("RSET\r\n",250,wResponse); /* send Reset to server to forget current mail */
    return wSt;
  }
  //  wBuffer = wZDB.Data ;
  //  wBuffer += "\r\n";
  //  wSt=SSLSendInstruction(wBuffer,354);
  wZDB.appendText("\r\n");
  wSt=SSLSendHuge(wZDB);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  /* end attachment*/
  wBuffer.sprintf("--%s--\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  wBuffer="\r\n.\r\n";
  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  //  if (wSt==ZS_IMAPWAITNEXT)
  //   wSt=smtpSSLReadResponse(250);
  if ((wSt!=ZS_SUCCESS)&&(wSt!=ZS_IMAPWAITNEXT))
    return wSt;

  log("mail sent at <%s> with returned smtp status <%d> <%s> ZStatus <%s>\n",
      ZDateFull::currentDateTime().toFormatted().toCChar(),
      wResponse,
      decode_SmtpCode(wResponse),
      decode_ZStatus(wSt));
  return wSt;
}//sendMimeMailOld

ZStatus
ZSmtp::sendMimeMailMulti(const utf8VaryingString &pFrom,
                        zbs::ZArray<utf8VaryingString> &pTos,
                        const utf8VaryingString &pSubject,
                        const utf8VaryingString &pMailBody,
                        zbs::ZArray<uriString> &pAttachments,
                        int     pOptions)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wBuffer;
  int wResponse=0;
  /* before sending : an evaluation of mail size must be done :
 * attachment file size (test if exist first, then get its size)
 * mail message size
 * evaluation of total mail data size
 */
  log("sendMimeMailMulti subject <%s> \n",pSubject.toCChar());

  if (pTos.count() > 100 )
    log("Warning: Recipients count is <%ld>. It must be less than 100.\n",pTos.count());

  for (long wi=0;wi < pAttachments.count();wi++)
      if (!pAttachments[wi].exists())
        {
        wBuffer.sprintf("Attachement file <%s> not found : mail send cancelled status ZS_FILENOTEXIST",pAttachments[wi].toCChar());
        logError(wBuffer.toCChar());
        return ZS_FILENOTEXIST;
        }

  TotalSize = pMailBody.ByteSize;
  for (long wi=0;wi < pAttachments.count();wi++)
      TotalSize += size_t(double(pAttachments[wi].getFileSize()) * 1.3) ; /* because B64 encoding */
  TotalSize += 2000 ;

  CurrentSize = 0;

  /* smtp header */
  wBuffer.sprintf("MAIL FROM:<%s>\r\n",pFrom.toCChar());

  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  /* Recipients */
  /* According to RFC 5321 :
   * 4.5.3.1.8.  Recipients Buffer
   The minimum total number of recipients that MUST be buffered is 100
   recipients.  ....  A client that needs to deliver a message containing over 100 RCPT commands
   SHOULD be prepared to transmit in 100-recipient "chunks" if the
   server declines to accept more than 100 recipients in a single
   message.*/

  wBuffer="";
  for (long wi=0; wi < pTos.count();wi++)
      {
      wBuffer.sprintf("RCPT TO:<%s>\r\n",pTos[wi].toCChar());
      wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);        /* One validation per Recipient address */
      if (wSt!=ZS_SUCCESS)
        {
        if ((wSt&ZS_SMTP_ERROR)==ZS_SMTP_ERROR)
          {
          /* if invalid address smtp server sends 550 code*/
          if (wResponse==550)
            return ZS_SMTP_IVMAIL;
          }
        return wSt;     /* no shutdown here in case of error */
        }
      }
 // wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
 // if (wSt!=ZS_SUCCESS)
 //   return wSt;     /* no shutdown here in case of error */


  wSt=smtpSSLSendWithReply("DATA\r\n",354,wResponse);
  if ((wSt!=ZS_IMAPNEXT)&& (wSt!=ZS_SUCCESS))
      return wSt;     /* no shutdown here in case of error */

  CurrentSize += 100;

  /* mail data */
  wBuffer.sprintf("From: %s\r\n",pFrom.toCChar() );
  /* Must be less than 100 */
  for (long wi=0; wi < pTos.count();wi++)
    wBuffer.addsprintf("To: %s\r\n",pTos[wi].toCChar() );

  wBuffer.addsprintf("Subject: %s\r\n",pSubject.toCChar() );
  wBuffer+=   "MIME-Version: 1.0\r\n"
             "Content-Type: multipart/mixed;\r\n";

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 100;

  wBuffer.sprintf("      boundary=\"%s\" \r\n\r\n",MIMEBoundary); /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  /* mail message starting */

  wBuffer.sprintf("--%s\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  /* mail message type and encoding : type text/plain or text/html    charset=US-ASCII UTF8 ISO8859-1 according server capabilities */

  const char* wMimeText = "text/plain";
  const char* wCharSet  = "US-ASCII" ;

  wMimeText = getZSMOMIME(pOptions);

  if (pOptions & ZSMOP_UTF8)
    wCharSet = "UTF-8";
  else
      if (pOptions & ZSMOP_LATIN1)
    wCharSet = "ISO-8859-1";


  /* here is set body message type and encoding */
  wBuffer.sprintf("Content-Type: %s; charset=%s \r\n\r\n", /* nota bene : double CRLF */
                  wMimeText,wCharSet);

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 300;

  /* mail message */
  wBuffer = pMailBody;
  wBuffer += "\r\n\r\n";    /* nota bene : double CRLF */
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += pMailBody.ByteSize + 5 ;

  /* attachments */

  for (long wi=0; (wi < pAttachments.count())&&(wSt==ZS_SUCCESS);wi++)
      wSt=smtpSendAttachement(pAttachments[wi]);

  if (wSt!=ZS_SUCCESS)
    return wSt;

  /* end attachments */
  wBuffer.sprintf("--%s--\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  wBuffer="\r\n.\r\n";
  wSt=smtpSSLSendWithReply(wBuffer,250,wResponse);
/*  if (wSt==ZS_IMAPWAITNEXT)
    wSt=smtpSSLReadResponse(250);
  if (wSt!=ZS_SUCCESS)
    return wSt;*/
  if ((wSt!=ZS_SUCCESS)&&(wSt!=ZS_IMAPWAITNEXT))
    return wSt;

  log("mail sent at <%s> with returned smtp status <%d> <%s>\n",
      ZDateFull::currentDateTime().toFormatted().toCChar(),
      wResponse,
      decode_SmtpCode(wResponse));
  return wSt;
}//sendMimeMailMulti


ZStatus
ZSmtp::smtpSendAttachement(const uriString &pAttachmentFile)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8VaryingString wBuffer;
  int wResponse=0;

  wBuffer.sprintf("--%s\r\n",MIMEBoundary);
  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  wBuffer.sprintf("Content-Type: application/octet-stream \r\n"
                  "Content-Transfer-Encoding: base64 \r\n"
                  "Content-Disposition: attachment; \r\n"
                  " filename=\"%s\"\r\n\r\n",                    /* nota bene : double CRLF */
                  pAttachmentFile.getBasename().toCChar());

  wSt=SSLSend(wBuffer);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  CurrentSize += 200 ;

  ZDataBuffer wZDB;
  wSt=pAttachmentFile.loadContent(wZDB);
  if (wSt!=ZS_SUCCESS)  /* here must cancel mail send */
    {
    logError("Mail interruption by client. Mail reset transmitted.");
    logError(ZException.formatFullUserMessage().toCChar());
    wSt=smtpSSLSendWithReply("RSET\r\n",250,wResponse); /* send Reset to server to forget current mail */
    return wSt;
    }
  wSt=wZDB.encryptB64();
  if (wSt!=ZS_SUCCESS)  /* here must cancel mail send */
    {
    logError("Mail interruption by client. Mail reset transmitted.");
    logError(ZException.formatFullUserMessage().toCChar());
    wSt=smtpSSLSendWithReply("RSET\r\n",250,wResponse); /* send Reset to server to forget current mail */
    return wSt;
    }

  wZDB.appendText("\r\n");

  wSt=SSLSendHuge(wZDB); // routine updates CurrentSize
//  if (wSt!=ZS_SUCCESS)
//    return wSt;
  return wSt;
} // smtpSendAttachement


/*
smtp Lines

Lines consist of zero or more data characters terminated by the
sequence ASCII character "CR" (hex value 0D) followed immediately by
ASCII character "LF" (hex value 0A).  This termination sequence is
denoted as <CRLF> in this document.  Conforming implementations MUST
NOT recognize or generate any other character or character sequence
as a line terminator.  Limits MAY be imposed on line lengths by
servers (see Section 4).

In addition, the appearance of "bare" "CR" or "LF" characters in text
(i.e., either without the other) has a long history of causing
problems in mail implementations and applications that use the mail
system as a tool.  SMTP client implementations MUST NOT transmit
these characters except when they are intended as line terminators
and then MUST, as indicated above, transmit them only as a <CRLF>
sequence.

References:
https://tools.ietf.org/html/rfc5321
https://www.samlogic.net/articles/smtp-commands-reference.htm


smtp send mail protocol sequence
--------------------------------
<connection to server::port>
  S:"220"
  C:"EHLO localhost\r\n"
  S:"220" or "250"
  C:"STARTTLS\r\n"
  S:"250"
->startEncryption
  C:EHLO localhost\r\n"
  S:"250"
  C:"AUTH LOGIN\r\n"
  S:"334"
//GMAIL is using XOAUTH2 protocol, which basically means that password and username has to be sent in base64 coding
//https://developers.google.com/gmail/xoauth2_protocol
  C:<usernameB64encoded>"\r\n"
  S:"334"
  C:<passwordB64encoded>"\r\n"
  S:"235"

//Appearantly for Google it is mandatory to have MAIL FROM and RCPT email formated the following way -> <email@gmail.com>

  C:"MAIL FROM:<"<senderemailaddress>">\r\n"
  S:"250"

  C:"RCPT TO:<"<recipientmailaddress>">\r\n"
  S:"250 OK"
[  C:"RCPT TO:<"<recipientmailaddress>">\r\n"
  S:"250 OK"
... ]  as many times as CC recipients
// server returns "550" -> recipient is known not to be a deliverable address
  C:"DATA\r\n"
  S:"354"

  C:<messagetext>"\r\n.\r\n"
  S:"250"
// quit smtp session
  C:"QUIT\r\n"
  S:"250"


*/

void ZSmtp::smtpQuit(void)
{
    if (isActive())
            {
            SSLSend("QUIT\r\n");
            /* dont care about the return status */
            zshutdown();
            ZSSLAbstract::cleanup_openssl();
            }
    return ;
}



#endif // ZSMTP_CPP
