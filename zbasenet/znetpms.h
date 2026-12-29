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
    utf8VaryingString getSocketReport();
    void lineReport(FILE *pOutput);
    void report(FILE*pOutput=stdout);

    /** @brief _export() serializes pms data */
    void _export(ZDataBuffer &pURFData);


    /** @brief _import() deserializes pms data and loads it to current PMS object */
    const unsigned char *_import(const unsigned char *&pPtrIn);

    size_t getURFSize();

    /**
     * @brief _exportURF  semi-URF export : i.e. Leading ZTypeBase atomic values (ssize_t) are simply reversed conditionally then ZTime are exported in URF format.
     * @param pURFDat
     * @param pErrorLog
     */

    void _exportURF(ZDataBuffer & pURFDat, ZaiErrors *pErrorLog=nullptr);
    ZStatus _importURF(const uint8_t* &pURFPtr,const uint8_t*pPtrEnd, ZaiErrors *pErrorLog=nullptr);

    ZTimer  Timer;


};



class ZServerPMS
{
public:
    ZServerPMS() {reset(); Start.getCurrentTime();}
    ssize_t  AcceptClients=0;       //!< number of accepted clients
    ZTime WaitTime;                 //!< time spent during select/epoll wait
    ZTime ProcessingTime;           //!< time spent in processing time (elapsed)
    ZTime Start;                    //!< time started

    void reset()
    {
        AcceptClients=0;
        WaitTime.clear();
        ProcessingTime.clear();
        Start.clear();
    }

    ZTimer  TimerIdle;
    ZTimer  TimerProcessing;

    void report(FILE*pOutput=stdout);
    char* getServerReport(ZDataBuffer& pOutput);


    size_t getURFSize();

    /**
     * @brief _exportURF  semi-URF export : i.e. Leading ZTypeBase atomic values (ssize_t) are simply reversed conditionally then ZTime are exported in URF format.
     * @param pURFDat
     * @param pErrorLog
     */

    void _exportURF(ZDataBuffer & pURFDat, ZaiErrors *pErrorLog=nullptr);
    ZStatus _importURF(const uint8_t* &pURFPtr,const uint8_t*pPtrEnd, ZaiErrors *pErrorLog=nullptr);

};



#endif // ZNETPMS_H
