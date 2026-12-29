#ifndef ZCONSOLECOMMAND_H
#define ZCONSOLECOMMAND_H
#include <stdint.h>
#include <ztoolset/utfvaryingstring.h>


typedef int32_t ZConsoleHeaderBase;
/*
enum ZConsoleHeader_type : ZConsoleHeaderBase
{
    ZCHD_Nothing     = 0,
    ZCHD_Exception   = 1,
    ZCHD_Data        = 2,
    ZCHD_EndofData   = -1
};
*/
typedef    uint32_t ZCMDBase ;
enum ZConsoleCommand_type : ZCMDBase {
    ZCMD_Nothing                = 0,
    ZCMD_listClients            = 0x01,       /* send clients list    */
    ZCMD_cancelClient           = 0x02,       /* cancel client -client rank                                           */
    ZCMD_setClientSleep         = 0x04,       /* make client sleep rank-duration                                  */
    ZCMD_setClientExecute       = 0x08,       /* make client execute rank-function (code) to execute                */
    ZCMD_sendServerPMS          = 0x10,       /* send Server PMS            */
    ZCMD_sendAllPMS             = 0x11,       /* send PMS for all clients    */
    ZCMD_sendClientPMS          = 0x12,       /* send PMS for client  */
    ZCMD_EnablePMS              = 0x20,       /* enable PMS (if not enabled) for Server and all clients. If PMS structure are existing, data is kept */
    ZCMD_DisablePMS             = 0x21,       /* disable PMS for server and all clients : PMS structures are not cleared and stay as is */
//    ZCMD_sendConsoleClientPMS   = 0x41,     /* send PMS for console client  */
//    ZCMD_sendConsoleServerPMS   = 0x101,     /* send console server PMS            */

    ZCMD_shutdown               =  0x00001000,  /* stops managed server and all clients, stops console server and console client */
    ZCMD_ConsoleShutdown        =  0x00001001,  /* stops only console server and console client. */
    ZCMD_ConsoleExit            =  0x00001002,  /* terminate console client thread : console server is still running */

    ZCMD_LoadParameters         =  0x00001010,  /* download main server parameters from given file (or from default) */
    ZCMD_SaveParameters         =  0x00001011,  /* save main server parameters to given file (or to default) */

    ZCMD_LoadAuthorizations     =  0x00001012,  /* makes main server load authentication user base from given file (or from default) */
    ZCMD_SaveAuthorizations     =  0x00001013,  /* makes main server save authentication user base to given file (or to default) */


    ZCMD_AddUser                =  0x00010001,
    ZCMD_RemoveUser             =  0x00010002,
    ZCMD_ListUser               =  0x00010003,  /* list user given by its hascode ... (username, given attribute) */
    ZCMD_ListAllUsers           =  0x00010004,  /* list all users  */

    ZCMD_ChangeUserPassword     =  0x00010006,

    ZCMD_AddOrChangeUATTR       =  0x00010007,
    ZCMD_RemoveUATTR            =  0x00010008,   /* multiple attributes may be added in one instruction */

    ZCMD_ChangeUserPrivilege    =  0x00010009,  /* replace given user privilege by given privilege */

    ZCMD_EndOfData              =  0x001FFFFF,

    ZCMD_ZContentBase           =  0x00200000,  /* Higher than this value and less than ZCMD_ApplicationBase : ZContent specific request codes */

    ZCMD_ApplicationBase        =  0x10000000    /* Higher than this value : application specific codes */
};

/**
 * ZCMD usage
 *
 * each ZCMD sent receives back a ZNetException in return whose status gives the result of requested operation (ZCMD_shutdown excepted)
 *
 * message sent
 *  <ZCMD_shutdown>  --no argument--
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_exitConsole>  --no argument--
 * server return
 *  <ZNetException>
 *
 *
 * message sent
 *  <ZCMD_listClients> --no argument--
 * server return
 *  <ZCMD_listClients><ZClientDescription 1><ZClientDescription 2><cZClientDescription 3>...<ZCMD_EndOfData>
 * or <ZNetException> if errored
 *
 *
 * message sent
 *  <ZCMD_cancelClient><ZThread_Id client unique identification>
 *  <ZCMD_setClientSleep><ZThread_Id client unique identification><milliseconds to sleep as long>
 *  <ZCMD_setClientExecute>    To be done later
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_LoadParameters><utf8varyingstring parameter file path name B64 encoded> // if empty or omitted : default path is used
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_SaveParameters>utf8varyingstring parameter file path name B64 encoded> // if empty or omitted : default path is used
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_LoadAuthorizations>utf8varyingstring parameter file path name B64 encoded> // if empty or omitted : default path is used
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_SaveAuthorizations>utf8varyingstring parameter file path name B64 encoded> // if empty or omitted : default path is used
 * server return
 *  <ZNetException>
 *
 *     *************** User Authorizations ******************
 *
 * message sent
 *  <ZCMD_AddUser><utf8varyingstring user name B64 encoded>
 *                <utf8varyingstring user password B64 encoded(mandatory but empty if no password yet defined)>
 *                <UserPrivilegeBase>
 *                <ZCMD_EndOfData>
 * server return
 *  <ZNetException>
 *
 * message sent
 *  ZCMD_RemoveUser <utf8varyingstring user name B64 encoded>
 * server return
 *  <ZNetException>
 *
 * message sent
 *  ZCMD_ChangeUserPassword<user hash(checkSum)><utf8varyingstring old password B64 encoded><utf8varyingstring NEW password B64 encoded>
 * server return
 *  <ZNetException>
 *
 *
 * message sent
 *  ZCMD_AddUserAttribute       |
 *                              | <utf8varyingstring user name B64 encoded><UATTRBase attribute1 code><utf8varyingstring attribute1 content> [<UATTRBase attribute2 code>...]
 *  ZCMD_ChangeUserAttribute    |
 * server return
 *  <ZNetException>
 *
 * message sent
 *  ZCMD_RemoveUserAttribute    <utf8varyingstring user name B64 encoded><UATTRBase attribute1 code>[<UATTRBase attribute2 code>...]
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_sendClientPMS><ZThread_Id client id>
 * server return
 *  <ZCMD_sendClientPMS><ZThread_Id client id><client PMS class>
 *  or <ZNetException> in case of error
 *
 * message sent
 *  <ZCMD_AddUser><utf8VaryingString B64 username><utf8VaryingString B64 password><UserPrivilegeBase>
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_RemoveUser><utf8VaryingString B64 username>
 * server return
 *  <ZNetException>
 *
 * message sent
 *  <ZCMD_ListUser><user hash (checkSum)>
 * server return
 *  <ZCMD_ListUser><user hash (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><creation date><modification date>
 *                                      [<UATTR 1><utf8VaryingString content> [...]]<ZCMD_EndOfData>
 *  or <ZNetException> in case of error
 *
 * message sent
 *  <ZCMD_ListAllUsers>
 * server return
 *  <ZCMD_ListAllUsers><user hash 1 (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><creation date><modification date><UATTR 1><utf8VaryingString content>[ ...]
 *                     [<user hash 2 (checkSum)><utf8VaryingString B64 username><UserPrivilegeBase><UATTR 1><utf8VaryingString content>[ ...]
 *                     [...]]
 *                     <ZCMD_EndOfData>
 *  or <ZNetException> in case of error
 *
 *
 * message sent
 *  <ZCMD_AddOrChangeUATTR><UserHash(checkSum)><UATTR type(UserAttributeBase)><utf8VaryingString content>
 *                                              [<UATTR type(UserAttributeBase)><utf8VaryingString content>[...]]<ZCMD_EndOfData>
 * server return
 *  <ZNetException> Nb: Error is user not found - invalid UATTR
 *
 * message sent
 *  <ZCMD_RemoveUATTR><UserHash(checkSum)><UATTR type(UserAttributeBase)>[<UATTR type(UserAttributeBase)>[...]]<ZCMD_EndOfData>
 * server return
 *  <ZNetException>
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

