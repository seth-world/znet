#ifndef ZMAILCOMMON_CPP
#define ZMAILCOMMON_CPP

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include <zmail/zmailcommon.h>

bool isnumericdigit(char *pBuf)
{
    int wl=strlen(pBuf);
    for (int wi=0;wi<wl;wi ++)
            if ((pBuf[wi]<48)||(pBuf[wi]>57))
                                return false;
    return true;
}

int
getSequence (const char *pBuffer,char *pSequence,char *&pOutPtrEnd)
{
    char wSeq[20];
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
                        if (pSequence!=nullptr)
                                        pSequence[0]='\0';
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
}//getSequence



zmail_status_type
analyzeImapResponse(const char *pBuffer,int &pNum,char *pErrorCode,char *pErrorMessage)
{

char *wPtr;
int wS , wS2;

    pNum = getSequence (pBuffer,nullptr,wPtr);
    char *ptrdeb =(char *) wPtr;
    char *ptr = strchr(ptrdeb,' ');
    while ((ptr==ptrdeb)&&(*ptr!='\0'))
            {
            ptrdeb++;
            ptr = strchr(ptrdeb,' ');
            }

    int wi = (int) (ptr-ptrdeb);
    strncpy (pErrorCode,ptrdeb,wi);
    pErrorCode[wi]='\0';

    ptr++;
    wS=(int)(ptr-pBuffer);
    wS2=strlen(pBuffer)-wS;

    strncpy(pErrorMessage,ptr,wS2);
    pErrorMessage[wS2]='\0';

    if (strcmp(pErrorCode,"*")==0)
                              return(zmail_success);
    if (strcmp(pErrorCode,"OK")==0)
                              return(zmail_success);
    if (strcmp(pErrorCode,"BAD")==0)
                              return(zmail_badparams);
    return (zmail_invalidparams);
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





#endif //ZMAILCOMMON_CPP
