#ifndef ZNETPMS_H
#define ZNETPMS_H

#include <ztoolset/ztimer.h>

extern const size_t cst_outbuf;

class ZSocketPMS{
public:
    ZSocketPMS() {reset();Start.getCurrentTime();}
    ssize_t Read=0;                //!< number of read operations
    ssize_t ReadSize=0;            //!< total size read
    ssize_t Write=0;               //!< number of write operations
    ssize_t WriteSize=0;           //!< total size written
    ZTime WaitRead;                 //!< time spent waiting
    ZTime ReadTime;                 //!< time spent in reading
    ZTime WriteTime;                //!< time spent in writing
    ZTime Start;                    //!< time started

    void reset() {memset(this,0,sizeof(ZSocketPMS));}
    char* getSocketReport(ZDataBuffer &pOutput);
    utf8String getSocketReport();
    void lineReport(FILE *pOutput);
    void report(FILE*pOutput=stdout);

    ZTimer  Timer;
};



class ZServerPMS
{
public:
    ZServerPMS() {reset(); Start.getCurrentTime();}
    ssize_t  AcceptClients=0;       //!< number of accepted clients
    ZTime SelectWaitTime;           //!< time spent during select wait
    ZTime ProcessingTime;           //!< time spent in processing time (elapsed)
    ZTime Start;                    //!< time started

    void reset() {memset(this,0,sizeof(ZServerPMS));}

    ZTimer  TimerIdle;
    ZTimer  TimerProcessing;

    void report(FILE*pOutput=stdout);
    char* getServerReport(ZDataBuffer& pOutput);

};



#endif // ZNETPMS_H
