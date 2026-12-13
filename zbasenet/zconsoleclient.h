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

    ZStatus setSleepClient(int pClientId);
    ZStatus wakeupClient(int pClientId);
    ZStatus cancelClient(ZThread_Id& pClientId,ZNetException& pReturn,ZaiErrors* pErrorLog);

    ZStatus shutdownServer(ZaiErrors* pErrorLog);


    ZStatus addUser(utf8VaryingString& pUserName,utf8VaryingString& pPassword,UserPrivilegeBase pPrivileges, checkSum& pOutUserHash);

    ZStatus changeUserPassword(checkSum& pUserHash,utf8VaryingString& pPassword);
    ZStatus changeUserPrivilege(checkSum& pUserHash,UserPrivilegeBase pPrivileges);

    ZStatus getUserAllAttributes(checkSum& pUserHash,zbs::ZArray<ZUserAttribute>& pAttributesList);

    ZStatus changeOrAddUserAttribute(checkSum& pUserHash,UserAttributeBase pAttributeType,utf8VaryingString& pAttributeContent);


};

#endif // ZCONSOLECLIENT_H
