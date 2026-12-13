#include "authid.h"


ZAuthId::ZAuthId() { memset(&_UserId,0,SHA256_DIGEST_LENGTH); }


ZAuthId&
ZAuthId::_copyFrom(const ZAuthId& pIn) {
    memmove(&_UserId,&pIn._UserId,SHA256_DIGEST_LENGTH);
    _Auth_type = pIn._Auth_type;
    _Resource = pIn._Resource;
    _Number = pIn._Number;
    return *this;
}


ZAuthId ZAuthId::setSession(const utf8VaryingString& pValidatedUserName)
{
    ZAuthId wAB;
    wAB._UserId.setHash(pValidatedUserName);
    //        SHA256(pValidatedUserName.Data,pValidatedUserName.strlen(),wAB._User.getContentPtr());
    wAB._Auth_type = ZACAT_Session;
    wAB._Resource=0;
    wAB._Number.getUniqueAuthNumber();
    return wAB;
}

/** @brief generateAuth generates a new Authorization object descriptor from current Authorization (user hash etc.)
     *                      for object type pAuth_type, and resource pResource.
     *                      This new authorization object has a specific, unique authorization number.
     */
ZAuthId
ZAuthId::generateAuth(Resourceid_type    pResource,uint16_t    pAuth_type)
{
    ZAuthId wAI;
    wAI._UserId = _UserId;
    wAI._Resource = pResource;
    wAI._Auth_type = pAuth_type;
    wAI._Number.getUniqueAuthNumber();
    return wAI;
}

ZDataBuffer&
ZAuthId::_URFexport(ZDataBuffer& pOut)
{
    pOut.clear();
    _UserId.getURF(pOut);
    URFField::getURFfromAtomicValue<uint16_t>(_Auth_type,pOut,ZType_U16);
    URFField::getURFfromAtomicValue<uint32_t>(_Resource,pOut,ZType_U32);
    _Number.getURF(pOut);
    return pOut;
}
