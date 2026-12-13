#ifndef ZCONSOLECOMMAND_H
#define ZCONSOLECOMMAND_H
#include <stdint.h>
#include <ztoolset/utfvaryingstring.h>


typedef int32_t ZConsoleHeaderBase;

enum ZConsoleHeader_type : ZConsoleHeaderBase
{
    ZCHD_Nothing     = 0,
    ZCHD_Exception   = 1,
    ZCHD_Data        = 2,
    ZCHD_EndofData   = -1
};

typedef    uint32_t ZCMDBase ;
enum ZConsoleCommand_type : ZCMDBase {
    ZCMD_Nothing                = 0,
    ZCMD_listClients            = 0x01,      /* send clients list    */
    ZCMD_cancelClient           = 0x02,       /* cancel client -client rank                                           */
    ZCMD_setClientSleep         = 0x04,       /* make client sleep rank-duration                                  */
    ZCMD_setClientExecute       = 0x08,       /* make client execute rank-function (code) to execute                */
    ZCMD_sendServerPMS          = 0x10,       /* send Server PMS            */
    ZCMD_sendAllPMS             = 0x20,       /* send PMS for all clients    */
    ZCMD_sendClientPMS          = 0x40,       /* send PMS for client  */
    ZCMD_sendConsoleClientPMS   = 0x41,     /* send PMS for console client  */
    ZCMD_sendConsoleServerPMS   = 0x101,     /* send console server PMS            */
    ZCMD_exitConsole            = 0x800,       /* terminate console thread and exit */
    ZCMD_shutdown               = 0xFFFF,        /* stops the whole server */


    ZCMD_AddUser                = 0x00010001,
    ZCMD_RemoveUser             = 0x00010002,
    ZCMD_ListUsers              = 0x00010003,  /* list users with ... (username, given attribute) */
    ZCMD_ChangeUserPassword     = 0x00010006,

    ZCMD_AddUserAttribute       = 0x00010013,
    ZCMD_RemoveUserAttribute    = 0x00010014,   /* multiple attributes may be added in one instruction */
    ZCMD_ChangeUserAttribute    = 0x00010015,

    ZCMD_AddUserPrivilege       = 0x00010020,
    ZCMD_ChangeUserPrivilege    = 0x00010021,
    ZCMD_RemoveUserPrivilege    = 0x00010022,

    ZCMD_EndOfData              = 0xFFFFFFFF,

    ZCMD_ApplicationBase        = 0x00100000    /* Higher than this value : application specific codes */
};

/**
 * ZCMD usage
 *
 * each ZCMD sent receives back a ZNetException in return whose status gives the result of requested operation (ZCMD_shutdown excepted)
 *
 * message sent
 *  <ZCMD_shutdown>  --no argument--
 * server return
 *  --no return from server--
 *
 * message sent
 *  <ZCMD_exitConsole>  --no argument--
 * server return
 *  --no return from server--
 *
 *
 * message sent
 *  <ZCMD_listClients> --no argument--
 * server return
 *  <ZCMD_listClients><ZClientDescription 1><ZClientDescription 2><cZClientDescription 3>...<ZCMD_EndOfData>
 *
 * message sent
 *  ZCMD_cancelClient        +
 *  ZCMD_setClientSleep      |->  <ZCMD instruction><client id : thread id>
 *  ZCMD_setClientExecute    +
 * server return
 *  ZNetException
 *
 * message sent
 *  ZCMD_AddUser <utf8varyingstring user name B64 encoded><utf8varyingstring user password B64 encoded(mandatory but empty if no password yet defined)>
 * server return
 *  ZNetException
 *
 * message sent
 *  ZCMD_RemoveUser <utf8varyingstring user name B64 encoded>
 * server return
 *  ZNetException
 *
 *
 * message sent
 *  ZCMD_AddUserAttribute       |
 *                              | <utf8varyingstring user name B64 encoded><UATTRBase attribute1 code><utf8varyingstring attribute1 content> [<UATTRBase attribute2 code>...]
 *  ZCMD_ChangeUserAttribute    |
 * server return
 *  ZNetException
 *
 * message sent
 *  ZCMD_RemoveUserAttribute    <utf8varyingstring user name B64 encoded><UATTRBase attribute1 code>[<UATTRBase attribute2 code>...]
 * server return
 *  ZNetException
 *
 *
 *
 */
namespace zbs {


ZStatus searchNextGivenCmd (ZCMDBase pCMDToSearch, ZDataBuffer& pRecord, const uint8_t *&pPtrStart, ZaiErrors* pErrorLog);

ZStatus searchNextGivenCmd (ZCMDBase pCMDToSearch,const uint8_t* &pPtr, const uint8_t* pPtrEnd,ZaiErrors* pErrorLog);


} // namespace zbs

const char * decode_ZCMD(ZCMDBase pZTSG);

ZCMDBase encode_ZCMD(const utf8VaryingString &pString);

#endif // ZCONSOLECOMMAND_H

