#ifndef ZMAILCOMMON_CPP
#define ZMAILCOMMON_CPP

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zmail/zmailcommon.h>
//#include <ztoolset/zexceptionmin.h>


//#include <ztoolset/zutfstrings.h>
//#include <ztoolset/zdatabuffer.h>

bool isnumericdigit(char *pBuf,int pSize)
{
  int wl=pSize;
  if (wl<0)
      wl=strlen(pBuf);
    for (int wi=0;wi<wl;wi ++)
            if ((pBuf[wi]<48)||(pBuf[wi]>57))
                                return false;
    return true;
}

/** imap sequence "A0001 command..." */
int
getSequence (const char* pBuffer,utfcodeString& pSequence,char *&pPtrNext)
{
    char wSeq[20];

#ifdef __COMMENT__
    char *ptrdeb =(char *) pBuffer;


    char *ptr = strchr(ptrdeb,' ');


    while ((ptr==ptrdeb)&&(*ptr!='\0'))
            {
            ptrdeb++;
            ptr = strchr(ptrdeb,' ');
            }



    int wi = (int) (ptr-ptrdeb);

    if (ptrdeb[wi] == '\0')         // if end of string
                        {
                        pOutPtrEnd=(char *)pBuffer;
                        pSequence=-1;
                        return -1;
                        }
    memmove(wSeq,ptrdeb,wi);
    wSeq[wi]='\0';
    if (pSequence!=nullptr)
                {
                memmove(pSequence,ptrdeb,wi);
                pSequence[wi]='\0';
                }

    if (!isnumericdigit(wSeq) )
                            {
                            pOutPtrEnd=(char *)pBuffer;     // no sequence mentionned
                            return -1;
                            }
    ptr++;
    pOutPtrEnd=ptr;
    return atoi(wSeq);
#endif
    char* wPtr=pPtrNext=(char *) pBuffer;
    /* find sequence delimiter i.e. space character from message beginning */
    size_t wj=0;
    while ((wPtr[wj]!=0)&&(wPtr[wj]!=' '))
      wj++;
    if (wj==0)  /* empty */
      {
      pSequence[0]='\0';
      return -1;
      }
    memmove(wSeq,pBuffer,wj);
    wSeq[wj]='\0';
    pSequence=wSeq;
    pPtrNext = (char*)(pBuffer + wj + 1);
    int wd=0;
    if (!std::isdigit(wSeq[wd]))
      wd++;
    if (!isnumericdigit(&wSeq[wd]))
        return -1;
    return atoi(&wSeq[wd]);
}//getSequence

/*
 *
 */
ZStatus
analyzeImapResponse(const ZDataBuffer &pBuffer,int &pSequenceNum,utfcodeString& pSequence,utfcodeString& pImapCode,utfmessageString&pImapMessage)
{
  return analyzeImapResponse(utf8String(pBuffer.DataChar),pSequenceNum,pSequence,pImapCode,pImapMessage);
}
/**
 * @brief analyzeImapResponse
 * @param pBuffer
 * @param pSequenceNum
 * @param pSequence
 * @param pErrorCode
 * @param pErrorMessage
 * @return
 *  ZS_SUCCESS if imap return first character is <*> or <+>
 *    In this case, no sequence is searched and given back
 *  ZS_SUCCESS if imap return is  <OK>
 *
 *  ZS_SMTP_INVPARAM if no sequence is found
 *  ZS_SMTP_BADPARAM if imap return is <BAD>
 *
 */

/*
 C: a001 CAPABILITY
               S: * CAPABILITY IMAP4rev1 STARTTLS LOGINDISABLED
               S: a001 OK CAPABILITY completed
               C: a002 STARTTLS
               S: a002 OK Begin TLS negotiation now
               <TLS negotiation, further commands are under [TLS] layer>
               C: a003 CAPABILITY
               S: * CAPABILITY IMAP4rev1 AUTH=PLAIN
               S: a003 OK CAPABILITY completed
               C: a004 LOGIN joe password
               S: a004 OK LOGIN completed
*/

void
getImapKeyAndMsg(const char* pBuffer,utfcodeString& pImapCode,utfmessageString&pImapMessage)
{
  /* get keyword */
  char* wPtr=(char*)pBuffer;
  char* wPtr1=::strchr(wPtr,' ');
  if (wPtr1)
  {
    size_t wLK= (size_t)(wPtr1-wPtr);
    strncpy((char*)pImapCode.content,wPtr,wLK);
    /* get response message */
    wPtr1++;
    pImapMessage = wPtr1;
    return;
  }
  /* no keyword message */
  pImapMessage = wPtr;
  return;
}
void
getKeyWord(const char*pBuffer,utfcodeString& pKeyword,const char*pPtrNext)
{
  pKeyword.clear();
  char* wPtr=(char*)pBuffer;
  char* wPtr1=::strchr(wPtr,' ');
  if (wPtr1)
    {
    size_t wLK= (size_t)(wPtr1-wPtr);
    strncpy((char*)pKeyword.content,wPtr,wLK);
    wPtr1++;
    }
    else
      pKeyword = pBuffer;
  pPtrNext = wPtr1;
}
void
getSequence(const char*pBuffer,int& pSequenceNum,utfcodeString& pSequence,const char*pPtrNext)
{
  pSequence.clear();
  pSequenceNum=-1;

  char* wPtr=(char*)pBuffer;
  char* wPtr1=::strchr(wPtr,' ');
  if (wPtr1)
  {
    size_t wLK= (size_t)(wPtr1-wPtr);
    strncpy((char*)pSequence.content,wPtr,wLK);
    wPtr1++;
  }
  else
    pSequence = pBuffer;
  pPtrNext = wPtr1;
}
/** RFC 3501  see https://tools.ietf.org/html/rfc3501#section-2.2 */
ZStatus
analyzeImapResponse(const utf8String &pBuffer,
                    int &pSequenceNum,
                    utfcodeString& pSequence,
                    utfcodeString& pImapCode,
                    utfmessageString&pImapMessage)
{

char *wPtr;
int wS , wS2;
    pSequence.clear();
    pImapCode.clear();
    pImapMessage.clear();
    pSequenceNum=-1;
/*  server response : <* KEYWORD message>  no sequence number in response

    KEYWORD  <OK>
             <NO>
             <BAD>

  but wait for response with tag (sequence number)
*/
    if (pBuffer.Data[0]=='*')
        {
        getImapKeyAndMsg((char*)pBuffer.Data+1,pImapCode,pImapMessage);
        return(ZS_IMAPNEXT);
        }
    if (pBuffer.Data[0]=='+') /* server response : <+ fsdfjklfsd> waiting for continuation*/
        {
        getImapKeyAndMsg((char*)pBuffer.Data+1,pImapCode,pImapMessage);
        return(ZS_IMAPWAITNEXT);
        }
/* extract sequence if any */
    pSequenceNum = getSequence (pBuffer.toCChar(),pSequence,wPtr);

    char *wPtrdeb;
    if (wPtr) /* if there is an ImapSequence */
      wPtrdeb =wPtr;
    else
      wPtrdeb = (char*)pBuffer.toCChar();
    wPtr = ::strchr(wPtrdeb,' ');
    while ((wPtr!=nullptr)&&(wPtr==wPtrdeb)&&(*wPtr!='\0'))
            {
            wPtrdeb++;
            wPtr = ::strchr(wPtrdeb,' ');
            }

/* extract error code if any */
    pImapCode.clear();
    int wi = (int) (wPtr-wPtrdeb);
    strncpy ((char*)pImapCode.content,wPtrdeb,wi);
    pImapCode[wi]='\0';

    if (pImapCode=="OK")
      {
      wPtrdeb=wPtr+1;
      getKeyWord(wPtrdeb,pImapCode,wPtr);
      pImapMessage = wPtr;
      return ZS_SUCCESS;
      }

    wPtr++;
    pImapMessage=wPtr;

 /*   if (strcmp(pErrorCode,"*")==0)
                              return(zmail_success);
    if (strcmp(pErrorCode,"OK")==0)
                              return(zmail_success);
    if (strcmp(pErrorCode,"BAD")==0)
                              return(zmail_badparams);*/

//    if (pImapCode=="OK")
//      return ZS_SUCCESS;
    if (pImapCode=="BAD")
        {
        wPtrdeb=wPtr+1;
        getKeyWord(wPtrdeb,pImapCode,wPtr);
        pImapMessage = wPtr;
        return ZS_IMAP_BADPARAM;
        }
    if (pImapCode=="NO")
        {
        wPtrdeb=wPtr+1;
        getKeyWord(wPtrdeb,pImapCode,wPtr);
        pImapMessage = wPtr;
        return ZS_IMAPREJECTED;
        }


 /*   if (strcmp(pErrorCode,"OK")==0)
      return(ZS_SUCCESS);
    if (strcmp(pErrorCode,"BAD")==0)
      return(ZS_SMTP_BADPARAM);*/

    return (ZS_IMAP_INVPARAM);
} // analyzeImapResponse



char* getImapError(char * pBuf)
{
char wErr [10];
int Err;
char wBuf [500];

    strncpy (wErr,pBuf,3);
    wErr[3]='\0';
    Err= atoi(wErr);

    sprintf (wBuf,"received Imap error code <%d>. see http://www.serversmtp.com/en/smtp-error for explaination ",Err);
    return(wBuf);
}



char* getSmtpError(char * pBuf)
{
char wErr [10];
int Err;
char wBuf [500];

    strncpy (wErr,pBuf,3);
    wErr[3]='\0';
    Err= atoi(wErr);

    sprintf (wBuf,"received smtp error code <%d>. see http://www.serversmtp.com/en/smtp-error for explaination ",Err);
    return(wBuf);
}
ZStatus
analyzeSmtpResponse(const utf8String &pBuffer,
    int &pSequenceNum,
    utfcodeString &pSequence,
    utfcodeString &pImapCode,
    utfmessageString &pImapMessage)
{


}




#endif //ZMAILCOMMON_CPP
