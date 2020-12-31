#ifndef ZCONSOLECOMMAND_H
#define ZCONSOLECOMMAND_H
#include <cstdint>


enum ZConsoleHeader_type {
    ZCHD_Nothing     = 0,
    ZCHD_Exception   = 1,
    ZCHD_Data        = 2,
    ZCHD_EndofData   = -1
};
enum ZConsoleCommand_type : uint32_t {
    ZCMD_Nothing            = 0,
    ZCMD_listClients        = 0x0100,      /* send clients list    */
    ZCMD_cancelClient      = 0x0200,       /* cancel client -client rank                                           */
    ZCMD_setClientSleep    = 0x0400,       /* make client sleep rank-duration                                  */
    ZCMD_setClientExecute  = 0x0800,       /* make client execute rank-function (code) to execute                */
    ZCMD_sendServerPMS     = 0x1000,       /* send Server PMS            */
    ZCMD_sendAllPMS        = 0x2000,       /* send PMS for all clients    */
    ZCMD_sendClientPMS     = 0x4000,       /* send PMS for client  */
    ZCMD_sendConsoleClientPMS = 0x4001,     /* send PMS for console client  */
    ZCMD_sendConsoleServerPMS = 0x1001,     /* send console server PMS            */
    ZCMD_exitConsole       = 0x8000,       /* terminate console thread and exit */
    ZCMD_shutdown          = 0xFFFF        /* stops the whole server */
};

const char * decode_ZCMD(ZConsoleCommand_type pZTSG);

int32_t encode_ZCMD (char *pString);

#endif // ZCONSOLECOMMAND_H

