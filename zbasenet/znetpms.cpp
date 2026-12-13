#ifndef ZNETPMS_CPP
#define ZNETPMS_CPP
#include <zbasenet/znetpms.h>
#include <ztoolset/zdatabuffer.h>
#include <zcontent/zcontentcommon/urffield.h>
#include "ztypenet.h"
#include "ztoolset/zstatus.h"

#include "ztoolset/ztime.h"

//======================== PMS ====================================

void
ZSocketPMS::_export(ZDataBuffer& pURFData)
{
  ZDataBuffer wReturn;
    size_t wSize = sizeof(ssize_t)* 7;
  uint8_t* wPtr=wReturn.extendBZero(wSize);
  _exportAtomicPtr<ssize_t>(Read,wPtr);
  _exportAtomicPtr<ssize_t>(ReadSize,wPtr);
  _exportAtomicPtr<ssize_t>(Write,wPtr);
  _exportAtomicPtr<ssize_t>(WriteSize,wPtr);
  _exportAtomicPtr<ssize_t>(Read,wPtr);
  _exportAtomicPtr<ssize_t>(Read,wPtr);
  _exportAtomicPtr<ssize_t>(Read,wPtr);
  WaitRead._export(wReturn);
  ReadTime._export(wReturn);
  WriteTime._export(wReturn);
  Start._export(wReturn);

  return ;
}//_export

/*
void
ZSocketPMS::_export(ZDataBuffer& pZDB)
{

    _exportAtomic<ssize_t>(Read,pZDB);
    _exportAtomic<ssize_t>(ReadSize,pZDB);
    _exportAtomic<ssize_t>(Write,pZDB);
    _exportAtomic<ssize_t>(WriteSize,pZDB);
    _exportAtomic<ssize_t>(Read,pZDB);
    _exportAtomic<ssize_t>(Read,pZDB);
    _exportAtomic<ssize_t>(Read,pZDB);
    WaitRead._export(pZDB);
    ReadTime._export(pZDB);
    WriteTime._export(pZDB);
    Start._export(pZDB);

}//_export
*/
const unsigned char*
ZSocketPMS::_import(const unsigned char* &pPtrIn)
{

  _importAtomic<ssize_t>(Read,pPtrIn);
  _importAtomic<ssize_t>(ReadSize,pPtrIn);
  _importAtomic<ssize_t>(Write,pPtrIn);
  _importAtomic<ssize_t>(WriteSize,pPtrIn);
  _importAtomic<ssize_t>(Read,pPtrIn);
  _importAtomic<ssize_t>(Read,pPtrIn);
  _importAtomic<ssize_t>(Read,pPtrIn);
  WaitRead._import(pPtrIn);
  ReadTime._import(pPtrIn);
  WriteTime._import(pPtrIn);
  Start._import(pPtrIn);
  return pPtrIn;
}//_import

size_t ZSocketPMS::getURFSize()
{
    size_t wSize= (sizeof(ssize_t)+1)* 7;  /* natural signed format : plus one byte */
    wSize += WaitRead.getURFSize();
    wSize += ReadTime.getURFSize();
    wSize += WriteTime.getURFSize();
    wSize += Start.getURFSize();
    return wSize;
}

void ZSocketPMS::_exportURF(ZDataBuffer & pURFData,ZaiErrors* pErrorLog)
{
    uint8_t* wURFPtr = pURFData.extendBZero(getURFSize());
    uint8_t* wURFPtrEnd = wURFPtr + getURFSize();

    _exportAtomicPtr<ZTypeBase>(ZType_CSocketPMS,wURFPtr);

    URFexportAtomic_Ptr<ssize_t>(Read,wURFPtr,wURFPtrEnd);
    URFexportAtomic_Ptr<ssize_t>(Read,wURFPtr,wURFPtrEnd);
    _export(pURFData);
}

ZStatus  ZSocketPMS::_importURF(const uint8_t*& pURFPtr,const uint8_t* pPtrEnd,ZaiErrors* pErrorLog)
{
    ZStatus wSt= URFsearchNextZType_Ptr(pURFPtr,pPtrEnd,ZType_CSocketPMS,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    pURFPtr += sizeof(ZTypeBase);
    _import(pURFPtr);
    return wSt;
}


void
ZSocketPMS::report(FILE*pOutput)
{
    ZDataBuffer wReportContent;
    fprintf(pOutput,"%s", getSocketReport(wReportContent));
    return;
}// report

char*
ZSocketPMS::getSocketReport(ZDataBuffer &pOutput)
{
    char wBuf[cst_outbuf];
    ZTime wAvgRead , wAvgWait ,wAvgWrite;
    utf8VaryingString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;
/*      wT.Nanoseconds((long long)(ReadTime.toNanoseconds()/Read));
    wT1.Nanoseconds((long long)(WaitRead.toNanoseconds()/Read));
    wT2.Nanoseconds((long long)(WriteTime.toNanoseconds()/Write));
*/
    long wRead = (Read==0)?1:Read;
    long wWrite = (Write==0)?1:Write;

    wAvgRead=ReadTime;

    wAvgWait=WaitRead;
    wAvgWrite= WriteTime;
    snprintf (wBuf,cst_outbuf,
             " Reads___________________________________________________\n"
             " Number...............%ld\n"
             " Total bytes read ....%ld\n"
             " Average size.........%ld\n"
             " Average Read time....%20s (precision microseconds)\n"
             " Wait time for read...%20s (precision microseconds)\n"
             " Average Wait time....%20s (precision microseconds)\n"
             " Writes__________________________________________________\n"
             " Number...............%ld\n"
             " Total bytes written..%ld\n"
             " Average size.........%ld\n"
             " Average Write time...%20s (precision microseconds)\n",
             (long)Read,
             (long)ReadSize,
             (long)(ReadSize/wRead),
              wAvgRead.Average(Read).delaytoString((char*)wReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
             WaitRead.delaytoString((char*)wWaitReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
              wAvgWait.Average(wRead).delaytoString((char*)wAvgReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
             (long)Write,
             (long)WriteSize,
             (long)(WriteSize/wWrite),
             wAvgWrite.Average(wWrite).delaytoString((char*)wAvgWriteS.toCChar(),cst_desclen,ZDPT_Microseconds)
             );
    pOutput = wBuf;
    return (char*)pOutput.Data;
}// getSocketReport

utf8VaryingString
ZSocketPMS::getSocketReport()
{
  utf8VaryingString wReturn;
  ZTime wAvgRead , wAvgWait ,wAvgWrite;
  utf8VaryingString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;

  long wRead = (Read==0)?1:Read;
  long wWrite = (Write==0)?1:Write;

  wAvgRead=ReadTime;

  wAvgWait=WaitRead;
  wAvgWrite= WriteTime;
  wReturn.sprintf (
      " Reads___________________________________________________\n"
      " Number...............%ld\n"
      " Total bytes read ....%ld\n"
      " Average size.........%ld\n"
      " Average Read time....%20s (precision microseconds)\n"
      " Wait time for read...%20s (precision microseconds)\n"
      " Average Wait time....%20s (precision microseconds)\n"
      " Writes__________________________________________________\n"
      " Number...............%ld\n"
      " Total bytes written..%ld\n"
      " Average size.........%ld\n"
      " Average Write time...%20s (precision microseconds)\n",
      (long)Read,
      (long)ReadSize,
      (long)(ReadSize/wRead),
      wAvgRead.Average(Read).delaytoString((char*)wReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
      WaitRead.delaytoString((char*)wWaitReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
      wAvgWait.Average(wRead).delaytoString((char*)wAvgReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
      (long)Write,
      (long)WriteSize,
      (long)(WriteSize/wWrite),
      wAvgWrite.Average(wWrite).delaytoString((char*)wAvgWriteS.toCChar(),cst_desclen,ZDPT_Microseconds)
      );

  return wReturn;
}// getSocketReport
void
ZSocketPMS::lineReport(FILE* pOutput)
{

    ZTime wAvgRead , wAvgWait ,wAvgWrite;
    utf8VaryingString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;

    wAvgRead=ReadTime;

    wAvgWait=WaitRead;
    wAvgWrite= WriteTime;
    fprintf (pOutput,
             " _______________________________________________________Reads__________________________________________________"
             "|________________________________Writes_______________________________\n"
             "%15s|%16s|%15s|%20s|%20s|%20s"
             "|%15s|%16s|%15s|%20s|\n",
             "Number",
             "Bytes read",
             "Average size",
             "Average read time",
             "Total wait time",
             "Average wait time",

             "Number",
             "Bytes written",
             "Average size",
             "Average write time"
             );
    fprintf (pOutput,
             "%15ld|%16ld|%15ld|%20s|%20s|%20s"
             "|%15ld|%16ld|%15ld|%20s|\n",
             (long)Read,
             (long)ReadSize,
             (long)(ReadSize/Read),
            wAvgRead.Average(Read).delaytoString((char*)wReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
              WaitRead.delaytoString((char*)wWaitReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
              wAvgWait.Average(Read).delaytoString((char*)wAvgReadS.toCChar(),cst_desclen,ZDPT_Microseconds),
             (long)Write,
             (long)WriteSize,
             (long)(WriteSize/Read),
              wAvgWrite.Average(Write).delaytoString((char*)wAvgWriteS.toCChar(),cst_desclen,ZDPT_Microseconds)
             );

    return;
}// getSocketReport


void
ZServerPMS::report(FILE*pOutput)
{
    ZDataBuffer wReportContent;
    fprintf (pOutput,
             "%s",
             getServerReport(wReportContent));
    return;
}//report
char*
ZServerPMS::getServerReport(ZDataBuffer& pOutput)
{
    char wOutbuf[cst_outbuf+1];
    utf8VaryingString wZTime, wZWait , wZProcess;
    snprintf (wOutbuf,cst_outbuf,
             " ____________________________________________\n"
             " Performance collection started at...%s\n"
             " Accepted client connections.........%ld (cumulated)\n"
             " Processing time.....................%20s (precision=microseconds)\n"
             " Idle time  (wait for select)........%20s (precision=microseconds)\n",
             Start.toString().toString(),
             (long)AcceptClients,
             ProcessingTime.delaytoString(ZDPT_Microseconds).toString(),
             WaitTime.delaytoString(ZDPT_Microseconds).toString()
             );
    pOutput=wOutbuf;
    return (char*)pOutput.Data;
}//getServerReport


size_t ZServerPMS::getURFSize()
{
    size_t wSize = sizeof(ZTypeBase);
    wSize += sizeof(ZTypeBase) + sizeof (ssize_t);
    wSize += WaitTime.getURFSize();
    wSize += ProcessingTime.getURFSize();
    wSize += Start.getURFSize();

}
void ZServerPMS::_exportURF(ZDataBuffer & pURFData,ZaiErrors* pErrorLog)
{
    uint8_t* wURFPtr = pURFData.extendBZero(getURFSize());
    uint8_t* wURFPtrEnd = wURFPtr + getURFSize();

    _exportAtomicPtr<ZTypeBase>(ZType_CServerPMS,wURFPtr);

    URFexportAtomic_Ptr<ssize_t>(AcceptClients,wURFPtr,wURFPtrEnd);
    WaitTime._exportURF(pURFData);
    ProcessingTime._exportURF(pURFData);
    Start._exportURF(pURFData);
}

ZStatus  ZServerPMS::_importURF(const uint8_t*& pURFPtr,const uint8_t* pPtrEnd,ZaiErrors* pErrorLog)
{
    ZStatus wSt= URFsearchNextZType_Ptr(pURFPtr,pPtrEnd,ZType_CServerPMS,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    pURFPtr += sizeof(ZTypeBase);

    _importAtomic<ssize_t>(AcceptClients,pURFPtr);

    WaitTime._importURF(pURFPtr,pErrorLog);
    ProcessingTime._importURF(pURFPtr,pErrorLog);
    Start._importURF(pURFPtr,pErrorLog);

    return ZS_SUCCESS;
}



#endif // ZNETPMS_CPP





