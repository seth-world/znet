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

#include <zbasenet/zsslabstract.h>
#include <zbasenet/zclientsocket.h>

#include <QDebug>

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
  //delete t;
  //  if (Socket!=nullptr)
  //            delete Socket;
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
    return "Requested action not taken: mailbox unavailable";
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
    return "unknown smtp error";
  }

}//decode_SmtpCode

ZStatus ZSmtp::smtpSSLReadResponse(utf8String& pResponse, const int pExpected)
{
  const ssize_t wSizeToRead=1024;
  utfcodeString wResponseCode;

  pResponse.allocateBytes(wSizeToRead);
  ZStatus wSt=ZSSLAbstract::zread(pResponse,wSizeToRead);
  if (wSt!=ZS_SUCCESS)
    return wSt;

  fprintf(stdout,"Received>>%s\n",pResponse.toCChar());

  wResponseCode.strnset(pResponse.toUtf(),3);
  int wResponse = wResponseCode.toInt();
  if ((wResponse!=pExpected)&&(wResponse!=250))
  {
    ZException.setMessage("ZSmtp::SSLSmtpclientConnect",
                          ZS_SMTP_ERROR,
                          Severity_Error,
                          "Smtp server says <%s>",pResponse.toCChar());
    ZException.setComplement("smtp server error code <%d> <%s>",wResponse,decode_SmtpCode(wResponse));
    zshutdown();
    return (ZS_SMTP_ERROR);
  }
  return ZS_SUCCESS;
}//smtpSSLReadResponse

ZStatus ZSmtp::smtpSSLSendInstruction(const utf8String& pCommand, const int pExpected)
{
  ssize_t wSizeWritten;
  utf8String wBuffer;
  utfcodeString wResponseCode;

  fprintf(stdout,"Sending>>%s\n",pCommand.toCChar());

//  ZStatus wSt=ZSSLAbstract::zwrite(pCommand,wSizeWritten);
  ZStatus wSt=_SSLwrite(pCommand.Data,pCommand.ByteSize-1,wSizeWritten);
  if (wSt!=ZS_SUCCESS)
      {
        zshutdown();
        return wSt;
      }
      return smtpSSLReadResponse(wBuffer,pExpected);
}//smtpSSLSendInstruction


ZStatus ZSmtp::smtpSendInstruction(const utf8String& pCommand, const int pExpected)
{
  ssize_t wSizeWritten;
  utf8String wBuffer;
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
ZSmtp::smtpSSLAuthenticate(const utf8String &pUsername,
    const utf8String &pPassword,
    const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8String wU8Buffer,wU8Pass,wU8Return;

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
  wSt= initClientHandShake(Fd);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

//  if (__ZNETVERBOSE__)
    printSSLServerInformation();


  wSt=smtpSSLReadResponse(wU8Return,220);
  if (wSt!=ZS_SUCCESS)
  {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_SMTP_ERROR,Severity_Error,"Invalid first message from smtp server. See lower exception for server message.");
    zshutdown();
    return wSt;
  }
  wSt=smtpSSLSendInstruction("EHLO localhost\r\n",250);
  if (wSt!=ZS_SUCCESS)
    {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_AUTHREJECTED,Severity_Error,"Welcome message rejected by smtp server. See lower exception for server message.");
    zshutdown();
    return wSt;
    }
  wSt=smtpSSLSendInstruction("AUTH LOGIN\r\n",334);
  if (wSt!=ZS_SUCCESS)
    {
    ZException.setMessage("ZSmtp::smtpAuthenticate",ZS_AUTHREJECTED,Severity_Error,"Authorization login instruction rejected by smtp server. See lower exception for server message.");
    zshutdown();
    return wSt;
    }

  wU8Buffer=pUsername;
  fprintf(stdout,"username content\n");
  wU8Buffer.Dump();

  wU8Buffer.encodeB64();

  fprintf(stdout,"Buffer content before \n");
  wU8Buffer.Dump();

  wU8Buffer.add("\r\n");

  fprintf(stdout,"Buffer content\n");
  wU8Buffer.Dump();

  QByteArray wQB,wQB64;
  wQB=pUsername.toCChar();

  wQB64 = wQB.toBase64();
  wQB64.append("\r\n");
  int wSize=std::min(wQB64.size(),(int)wU8Buffer.ByteSize);
  if (wQB64.size() != (int)wU8Buffer.ByteSize )
    {
    fprintf(stdout,"QBArray <%d> and U8 <%ld> sizes are different \n",wQB64.size(),wU8Buffer.ByteSize);
    }
    for (int wi=0;wi <wSize;wi++ )
    {
      int wQBC = wQB64[wi];
      if (wQBC!=wU8Buffer[(size_t)wi])
      {
        fprintf(stderr,"Difference at position <%d> \n",wi);
      }
    }

    qDebug() << "QByteArray <" << wQB64 << ">";



  wSt=smtpSSLSendInstruction(wU8Buffer,334);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }


  wU8Pass=pPassword;

  fprintf(stdout,"Pasword content\n");
  wU8Pass.Dump();

  wU8Pass.encodeB64();
  wU8Pass.add("\r\n");
  fprintf(stdout,"Buffer content\n");
  wU8Pass.Dump();
  wSt=smtpSSLSendInstruction(wU8Pass,235);
  if (wSt!=ZS_SUCCESS)
  {
    zshutdown();
    return wSt;
  }

  return ZS_SUCCESS;

}// SSLSmtpclientConnect


/*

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

ZStatus ZSmtp::sendMail(const utf8String &pMailBody,
                        const utf8String &pSubject,
                        const utf8String &pFrom,
                        const utf8String &pTo)
{

  ZStatus wSt;
  ZDataBuffer wReturn;
  utf8String wBuffer;

  wBuffer.sprintf("MAIL FROM:<%s>\r\n",pFrom.toCChar());

  wSt=smtpSSLSendInstruction(wBuffer,250);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  wBuffer.sprintf("RCPT TO:<%s>\r\n",pTo.toCChar());

  wSt=smtpSSLSendInstruction(wBuffer,250);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */
  wSt=smtpSSLSendInstruction("DATA\r\n",354);
  if (wSt!=ZS_SUCCESS)
    return wSt;     /* no shutdown here in case of error */

  wBuffer.sprintf("To: %s\n",pTo.toCChar() );
  wBuffer.addsprintf("From: %s\n",pFrom.toCChar() );
  wBuffer.addsprintf("Subject: %s\n\n",pSubject.toCChar() );
  wBuffer += pMailBody;
  wBuffer.replace("\n","\r\n");
  wBuffer.add("\r\n.\r\n" );
/*
  message.append(body);
  message.replace( QString::fromLatin1( "\n" ), QString::fromLatin1( "\r\n" ) );
  message.replace( QString::fromLatin1( "\r\n.\r\n" ),
      QString::fromLatin1( "\r\n..\r\n" ) );
  this->From = pFrom;
*/
  wSt=smtpSSLSendInstruction(wBuffer,250);
  return wSt;     /* no shutdown here in case of error */
}



ZStatus ZSmtp::setup(const utf8String &pHostName,
                      int pPort,
                      bool pNonBlocking,
                      int pTimeout)
{
  ZStatus wSt=ZSocket::zsetup(pHostName,pPort,AF_UNSPEC,pNonBlocking,pTimeout,pTimeout);
  if (wSt!=ZS_SUCCESS)
    return wSt;
  return ZSSLAbstract::createTLSClientContext();
}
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
            smtpSSLSendInstruction("QUIT\r\n",250);
            /* dont care about the return status */
            zshutdown();
            ZSSLAbstract::cleanup_openssl();
            }
    return ;
}



#endif // ZSMTP_CPP
