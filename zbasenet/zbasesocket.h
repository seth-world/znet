#ifndef ZBASESOCKET_H
#define ZBASESOCKET_H

/** @file zbasesocket.h  Implements ZBase protocol for socket */

#include <config/zconfig_network.h>

#include<stdio.h>
#include<string.h>    //strlen
#include <netdb.h>
#include<arpa/inet.h> //inet_addr
#include<sys/socket.h>

#include<unistd.h>    //write

#include <ztoolset/utfvaryingstring.h>
#include <ztoolset/zarray.h>
#include <zthread/zthread.h>

#include <zbasenet/znetcommon.h>
#include <zbasenet/znetpms.h>

#include <ztoolset/ztimer.h>

#include <zbasenet/zsocket.h>

#include "ztoolset/zaierrors.h"


typedef uint32_t  NetSize_type;


/* Signals management
 --------------------
 @note with debug you have to tell gdb to pass signal to running processes using instructions :

handle SIGUSER1 pass nostop noprint
handle SIGUSER2 pass nostop noprint
handle SIGPIPE pass nostop noprint

For Qt Creator, these instructions are set in menu <tools><options><gdb>
then two windows
<additional startup commands>
or
<additional attach commands> if you attach to a gdbserver

  3 cases :
    - SIGPIPE signal management (broken pipe):
    signal must be inactivated using signal(SIGPIPE,SIG_IGN) instruction in the main Process (not in a Thread).
    Broken pipe error is managed during read/write operations managed with status returned.

    - 2 user chosen signals (beware the nature of the chosen signal) :
        . for sending a signal to server saying the whole server must cancel or shutdown.
        by default server cancelling signal is SIGUSR1 (user defined signal number 1)
        . for sending a signal from server to client thread saying client thread must cancel or shutdown
        by default client cancelling signal is SIGUSR2

*/




namespace zbs {

class ZBaseSocket : public  ZSocket
{
public:
  ZBaseSocket() ;
    ~ZBaseSocket(void) {}


    /** @brief zread() read socket according ZBase protocol and put result within pBuffer :
     * zbase protocol says : first transmit size of data to be read (wBufferSize) - then transmit data
     */
    ZStatus zbaseread(ZDataBuffer& pBuffer, ZaiErrors *pErrorLog);
    ZStatus zbaseread(utf8VaryingString& pBuffer, ZaiErrors *pErrorLog);
    /**
     * @brief ZBaseSocket::zbasewrite writes a ZDataBuffer content to a socket according ZBase protocol
     * first the size is sent  (ssize_t  int64_t)
     * then ZDataBuffer full content
     * Data is always prefixed with size of following data
     * In case of error, ZException is set with appropriate error content.
     * @param pBuffer
     * @return  a ZStatus set to ZS_SUCCESS if OK or ZS_WRITEERROR in case of IO error or if size written does not match size to write
     */
    ZStatus zbasewrite(const ZDataBuffer &pBuffer, ZaiErrors *pErrorLog=nullptr);
    ZStatus zbasewrite(const utf8VaryingString &pBuffer, ZaiErrors *pErrorLog=nullptr);

};// ZBaseSocket





} // namespace zbs

#endif // ZBASESOCKET_H
