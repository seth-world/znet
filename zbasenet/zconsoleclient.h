#ifndef ZCONSOLECLIENT_H
#define ZCONSOLECLIENT_H

#include "ztypenet.h"
#include "zclientsocket.h"
#include "zconsolecommand.h"
#include "zclientinfo.h"
#include "zauthorizations.h"
#include "zthread/zthread.h"

class ZConsoleClient : public ZBaseClientSocket
{
public:
    ZConsoleClient();


 //   ZStatus sendRequest(const utf8VaryingString& pRequest);

    ZStatus listAllClients(zbs::ZArray<ZClientDescription>& pClientList, ZaiErrors *pErrorLog);

    ZStatus requestServerPMS(ZServerPMS& pServerPMS);
    ZStatus requestSocketPMS(ZSocketPMS& pSocketPMS,int pClientId);
    ZStatus requestAllSocketPMS(zbs::ZArray<ZSocketPMS>& pSocketPMSList);

    ZStatus setClientSleep(ZThread_Id& pClientId,long pMilliSeconds,ZNetException& pReturn,ZaiErrors* pErrorLog);
    ZStatus wakeupClient(ZThread_Id& pClientId,ZNetException& pReturn,ZaiErrors* pErrorLog);
    ZStatus cancelClient(ZThread_Id& pClientId,ZNetException& pReturn,ZaiErrors* pErrorLog);

    ZStatus shutdownServer(ZaiErrors* pErrorLog);


    ZStatus listUser(checkSum& pUserHash, ZUser& pUser, ZNetException &pZNetE, ZaiErrors *pErrorLog);

    ZStatus listAllUsers(ZArray<ZUser *> &pUserArray, ZNetException &pZNetE, ZaiErrors *pErrorLog);

    ZStatus addUser(utf8VaryingString &pUserName,       // B64 encoded
                    utf8VaryingString &pPassword,       // B64 encoded
                    UserPrivilegeBase pPrivileges,
                    ZNetException &pZNetE,
                    ZaiErrors *pErrorLog);

    ZStatus changeUserPassword(checkSum& pUserHash,utf8VaryingString& pPassword);
    ZStatus changeUserPrivilege(checkSum& pUserHash,UserPrivilegeBase pPrivileges);

    ZStatus getUserAllAttributes(checkSum& pUserHash,zbs::ZArray<ZUserAttribute>& pAttributesList);

    ZStatus changeOrAddUserAttribute(checkSum& pUserHash,UserAttributeBase pAttributeType,utf8VaryingString& pAttributeContent);


};


/**
 * @brief testZException
 * @param wPtr                  input buffer pointer
 * @param wPtrEnd               end of input buffer data
 * @param pOutZNetException     returned ZNetException extracted from buffer if any or cleared if nothing
 * @param pErrorLog             Any cases are logged in given error log
 * @return  ZS_NOTHING  if wPtr does not point to a ZNetException structure. pOutZNetException is cleared.
 *          ZS_CORRUPTED if wPtr points to a ZNetException but information is truncated or corrupted.
 *          ZNetException::status : ZNetException has been validly extracted and its inner status is returned.
 */

ZStatus testZException(const char* pModuleName,const uint8_t* wPtr,const uint8_t* wPtrEnd,ZNetException& pOutZNetException,ZaiErrors* pErrorLog);



#endif // ZCONSOLECLIENT_H
