#ifndef AUTHID_H
#define AUTHID_H

#include <stdint.h>

#include "ztoolset/zdatabuffer.h"

#include "zcontent/zcontentcommon/urffield.h"
#include "zcontent/zcontentcommon/zresource.h"

#include "ztypenet.h"

enum ZAuth_Cat_type : uint16_t {
    ZACAT_Nothing = 0,
    ZACAT_Session ,
    ZACAT_Resource
};



class UserIdentifyC
{
public:
    UserIdentifyC() { memset(_UserHash,0,SHA256_DIGEST_LENGTH); }
    UserIdentifyC(const UserIdentifyC& pIn) { _copyFrom(pIn); }
    ~UserIdentifyC() {}

    UserIdentifyC& _copyFrom(const UserIdentifyC& pIn) { memmove( _UserHash , pIn._UserHash , SHA256_DIGEST_LENGTH); return *this;}

    UserIdentifyC& operator = (const UserIdentifyC& pIn) { return _copyFrom(pIn); }

    bool operator == (const UserIdentifyC& pIn) const { return !memcmp(pIn._UserHash,_UserHash,SHA256_DIGEST_LENGTH); }

    void setInvalid()
    {
        memset(_UserHash,0,SHA256_DIGEST_LENGTH);
    }

    bool isValid()
    {
        uint8_t wInvalidComp[SHA256_DIGEST_LENGTH];
        memset(wInvalidComp,0,SHA256_DIGEST_LENGTH);
        return !memcmp(_UserHash,wInvalidComp,SHA256_DIGEST_LENGTH);
    }

    uint8_t* getContentPtr() { return _UserHash;}

    void setHash(const utf8VaryingString& pValidatedUserName)
    {
        SHA256(pValidatedUserName.Data,pValidatedUserName.strlen(),_UserHash);
    }

    ZDataBuffer& getURF(ZDataBuffer& pInOut)
    {
        URFField wF;
        wF.ZType = ZType_ByteSeq;
        wF.Size  = SHA256_DIGEST_LENGTH;
        wF.appendURFHeader(pInOut);
        pInOut.appendData(&_UserHash,SHA256_DIGEST_LENGTH);
        return pInOut;
    }

protected:
    uint8_t     _UserHash[SHA256_DIGEST_LENGTH];
};



class AuthNumberC
{
public:
    AuthNumberC() {}
    AuthNumberC(const AuthNumberC& pIn) { _copyFrom(pIn); }
    ~AuthNumberC() {}

    AuthNumberC& _copyFrom(const AuthNumberC& pIn) {_Num = pIn._Num; return *this;}

    AuthNumberC& operator = (const AuthNumberC& pIn) { return _copyFrom(pIn); }

    void removeAuthNumber();
    AuthNumberC getUniqueAuthNumber();

    static AuthNumberC getUniqueAuthNumberS()
    {
        AuthNumberC wAN;
        return wAN.getUniqueAuthNumber();
    }

    ZDataBuffer& getURF(ZDataBuffer& pInOut)
    {
        URFField::getURFfromAtomicValue<uint64_t>(_Num, pInOut, ZType_AtomicU64);
        return pInOut;
    }

    uint64_t _Num=0;
};



/*
#pragma pack(push)
#pragma pack(1) // memory alignment on byte
*/
class ZAuthId
{
public:
    ZAuthId() ;

    ZAuthId(const ZAuthId& pIn) {_copyFrom(pIn);}

    ZAuthId& _copyFrom(const ZAuthId& pIn) ;

    ZAuthId& operator = (const ZAuthId& pIn) { return _copyFrom(pIn); }

    bool hasUser(const UserIdentifyC& pUserHash) const { return _UserId == pUserHash; }
    bool hasUser(const ZAuthId& pOther) const { return pOther._UserId == _UserId; }

    bool isValid() { return  _UserId.isValid(); }

    static ZAuthId setSession(const utf8VaryingString& pValidatedUserName) ;

    /** @brief generateAuth generates a new Authorization object descriptor from current Authorization (user hash etc.)
     *                      for object type pAuth_type, and resource pResource.
     *                      This new authorization object has a specific, unique authorization number.
     */
    ZAuthId generateAuth(Resourceid_type    pResource,uint16_t    pAuth_type);

    ZDataBuffer& _URFexport(ZDataBuffer& pOut);


protected:
    UserIdentifyC       _UserId;                   // unique hashcode for user
    uint16_t            _Auth_type=0;                // category of authorization : login , resource , other.  ZAID_Session for login
    Resourceid_type    _Resource=0;                 // resource identifier : 0 for session login
    AuthNumberC         _Number;                     // granted authorization unique number
    //    uint64_t    _Number=0;
};
/*
#pragma pack(pop) // default memory alignment
*/


#endif // AUTHID_H
