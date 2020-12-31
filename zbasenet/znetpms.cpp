#ifndef ZNETPMS_CPP
#define ZNETPMS_CPP
#include <zbasenet/znetpms.h>
#include <ztoolset/zdatabuffer.h>
//======================== PMS ====================================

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
    utfdescString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;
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
    return pOutput.DataChar;
}// getSocketReport

utf8String
ZSocketPMS::getSocketReport()
{
  utf8String wReturn;
  ZTime wAvgRead , wAvgWait ,wAvgWrite;
  utfdescString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;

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
    utfdescString wWaitReadS,wReadS,wAvgReadS,wAvgWriteS;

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
    utfdescString wZTime, wZWait , wZProcess;
    snprintf (wOutbuf,cst_outbuf,
             " ____________________________________________\n"
             " Performance collection started at...%s\n"
             " Accepted client connections.........%ld (cumulated)\n"
             " Processing time.....................%20s (precision=microseconds)\n"
             " Idle time  (wait for select)........%20s (precision=microseconds)\n",
              Start.toString((char*)wZTime.content,cst_desclen),
             (long)AcceptClients,
             ProcessingTime.delaytoString((char*)wZProcess.content,cst_desclen,ZDPT_Microseconds),
             SelectWaitTime.delaytoString((char*)wZWait.content,cst_desclen,ZDPT_Microseconds)

             );
    pOutput=wOutbuf;
    return pOutput.DataChar;
}//getServerReport

#endif // ZNETPMS_CPP





