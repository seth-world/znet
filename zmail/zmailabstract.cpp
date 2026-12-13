#include "zmailabstract.h"


ZSMOP_MIME_struct ZSMOPMIME []={
    {ZSMOP_BODYPLAIN,"text/plain"},
    {ZSMOP_BODYRTF,"text/rtf"},
    {ZSMOP_BODYHTML,"text/html"},
//    {ZSMOP_BODYXHTML,"application/xhtml+xml"},  // not allowed for a message body
    {ZSMOP_Nothing, "text/plain"}
};
const char*
getZSMOMIME(int pZSMOP)
{
  int wZSMOP = pZSMOP & ZSMOP_MIME_Mask;
  long wi=0;
  for (;ZSMOPMIME[wi].ZSMOP!=ZSMOP_Nothing;wi++)
    if (wZSMOP==ZSMOPMIME[wi].ZSMOP)
      break;
  return ZSMOPMIME[wi].MIME;
}

ZMailAbstract::ZMailAbstract()
{
}
ZMailAbstract::~ZMailAbstract()
{
  if (SmtpLog!=nullptr)
    fclose(SmtpLog);
}

ZStatus ZMailAbstract::setup(const utf8VaryingString &pHostName,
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

ZStatus ZMailAbstract::SSLConnect(const SSLFileFormat_type pFormat)
{
  ZStatus wSt;
  if (!isActive())
  {
    ZException.setMessage("ZMailAbstract::SSLConnect",ZS_SOCKCONNECT,Severity_Error,"Socket is not connected to <%s:%d>",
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
  return wSt;
}//SSLConnect


ZStatus ZMailAbstract::SSLSend(const utf8VaryingString& pCommand)
{
  ssize_t wSizeWritten;
  utf8VaryingString wBuffer;

  logClient(pCommand.toCChar());
  ZStatus wSt=_SSLwrite(pCommand.Data,pCommand.ByteSize-1,wSizeWritten);
  if (wSt!=ZS_SUCCESS)
  {
    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
  }
  return wSt;
}//SSLSend

ZStatus ZMailAbstract::SSLSendHugeByChunks(ZDataBuffer& pContent)
{
  ssize_t wSizeWritten;
  ssize_t wRemainToBeSent;
  size_t wSent=0;
  size_t wChunkSize= ChunkSize==-1?pContent.Size:(size_t)ChunkSize;
  utf8VaryingString wBuffer;
  ZStatus wSt;

  ZDataBuffer wZDB;

  log("sending %ld KBytes\n",pContent.Size/1024);

  wRemainToBeSent = pContent.Size ;
  if (pContent.Data[pContent.Size-1]==0)
    wRemainToBeSent--;

  while (wRemainToBeSent>0)
  {
    if (wRemainToBeSent <=  wChunkSize )
      wChunkSize = wRemainToBeSent;

    wZDB.setData(pContent.Data+wSent,wChunkSize);
    size_t wSizeToWrite=wZDB.Size;
    if (wZDB.Data[wZDB.Size-1]==0)
      wSizeToWrite--;

    wSt=_SSLwrite(wZDB.Data,wSizeToWrite,wSizeWritten);
    if (wSt!=ZS_SUCCESS)
    {
      logError(ZException.formatFullUserMessage().toCChar());
      zshutdown();
      return wSt;
    }
    log("sent %ld bytes \n",wSizeWritten);
    wSent+= wSizeWritten;
    wRemainToBeSent-= wSizeWritten;
    CurrentSize += wSizeWritten;
  }// while
  return wSt;
}//SSLSendHugeByChunks

ZStatus ZMailAbstract::SSLSendHuge(ZDataBuffer& pContent)
{
  ssize_t wSizeWritten;
  ssize_t wRemainToBeSent;
  size_t wSent=0;
  utf8VaryingString wBuffer;
  ZStatus wSt;

  ZDataBuffer wZDB;
  log("sending %ld KBytes\n",pContent.Size/1024);

  wRemainToBeSent = pContent.Size ;
  if (pContent.Data[pContent.Size-1]==0) /* skip <\n> char if string */
    wRemainToBeSent--;


  wSt=_SSLwrite(pContent.Data,wRemainToBeSent,wSizeWritten);
  if (wSt!=ZS_SUCCESS)
  {
    logError(ZException.formatFullUserMessage().toCChar());
    zshutdown();
    return wSt;
  }
  log("sent %ld bytes \n",wSizeWritten);
  CurrentSize += wSizeWritten;
  return wSt;
}//SSLSendHuge



uriString ZMailAbstract::generateLogfilename()
{
  uriString wName = "smtplog";
  //  wName += ZDateFull::currentDateTime().toUTC().toCChar();  // for debug : no date/time
  wName += ".log";
  return wName;
}


ZStatus ZMailAbstract::openLog(const char* pLogname)
{
  SmtpLog =  fopen (pLogname,"w");
  if (SmtpLog==nullptr)
  {
    fprintf(stderr,"ZSmtp::openLog-E-IVLOGFIL Cannot open log file <%s>.SmtpMessage loggin disabled.\n",pLogname);
    ZSMOP &= ~ZSMOP_LOG;
    return ZS_ERROPEN;
  }

  fprintf(SmtpLog,"ZSmtp::start starting smtp session at <%s>\n",ZDateFull::currentDateTime().toFormatted().toCChar());
  fprintf(SmtpLog," Performance tracking is %s\n",PerformanceTrack?"activated":"disabled");
  ZSMOP |= ZSMOP_LOG;
  return ZS_SUCCESS;
}

void ZMailAbstract::setPerformanceTracking (bool pPerf)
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

void ZMailAbstract::displayPerformanceReport(FILE*pOutput)
{
  ZDataBuffer wZDB;
  int wWritten;
  utf8VaryingString wReport = ZSocket::SocketPMS->getSocketReport();
  fwrite(wReport.toCChar(),wReport.ByteSize,1, pOutput);
}

void ZMailAbstract::logServer(const char* pMessage)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  fprintf(SmtpLog,"Server>%s",pMessage);
  fflush(SmtpLog);

}
void ZMailAbstract::logClient(const char* pMessage)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  fprintf(SmtpLog,"Client>%s",pMessage);
  fflush(SmtpLog);
}
void ZMailAbstract::logError(const char* pMessage,...)
{
  if (!(ZSMOP & ZSMOP_LOG))
    return;
  char wMessage [300];
  va_list arglist;
  va_start (arglist, pMessage);
  vsnprintf(wMessage,300,pMessage,arglist);
  va_end(arglist);
  fprintf(SmtpLog,"Error>%s\n",wMessage);
  fflush(SmtpLog);
}
void ZMailAbstract::log(const char* pMessage,...)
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


