#ifndef ZAUTHORIZATIONS_H
#define ZAUTHORIZATIONS_H

#include <stdint.h>
#include "ztoolset/zdatabuffer.h"
#include "ztoolset/uristring.h"
#include "ztoolset/zfunctions.h" /* for getVersionnumxxx */
#include "zcrypt/checksum.h"

#include "zcontent/zcontentcommon/zresource.h"

#include "ztypenet.h"

#include "authid.h"

#define __VERSION_MAX__ 9999999999
#define __ZUSER_AUTHORIZATION_VERSION_CHAR__  "\"1.1-0\""
#define __ZUSER_AUTHORIZATION_VERSION__ 11000UL

namespace zbs {


typedef uint32_t            UserPrivilegeBase;
enum UserPrivilege_type :   UserPrivilegeBase
{
    /* login granted privileges */
    UPRIV_SingleUser    = 0,
    UPRIV_SuperUser     = 0x00000001,
    UPRIV_Administrator = 0x00000002,
    UPRIV_End           = 0x00000010        /* appliction privileges definition may start at UPRIV_End */
};



typedef uint32_t            UserAttributeBase;
enum UserAttribute_type :   UserAttributeBase
{
    UATTR_Nothing       = 0,
    UATTR_Title         = 0x0101,
    UATTR_FirstName     = 0x0102,
    UATTR_MiddleName    = 0x0103,
    UATTR_LastName      = 0x0104,
    UATTR_Email         = 0x0201,
    UATTR_Phone         = 0x0202,
    UATTR_MobilePhone   = 0x0203,
    UATTR_Address1      = 0x0401,
    UATTR_Address2      = 0x0402,
    UATTR_ZipCode       = 0x0403,
    UATTR_City          = 0x0404,
    UATTR_State         = 0x0405,
    UATTR_Country       = 0x0406
};


//utf8VaryingString decode_UATTR(uint32_t pUATTR);

class ZUserAuthorization
{
public:
    ZUserAuthorization() {}
    ~ZUserAuthorization() {}

    ZUserAuthorization (const checkSum& pUserHash,uint32_t pResource,uint32_t pPrivileges)
    {
//        setUser(pUserHash);
        _UserHash = pUserHash;
        _Resource=pResource;
        _Privileges = pPrivileges;
    }
    ZUserAuthorization(const ZUserAuthorization& pIn) { copyFrom(pIn); }

    ZUserAuthorization& copyFrom(const ZUserAuthorization& pIn)
    {
//        setUser( pIn._UserHash);
        _UserHash = pIn._UserHash;
        _Resource= pIn._Resource;
        _Privileges = pIn._Privileges;
        return *this;
    }
    ZUserAuthorization& operator = (const ZUserAuthorization& pIn) { return copyFrom(pIn); }

    void _exportURF(ZDataBuffer &pURF) const;

    ZStatus _importURF(ZDataBuffer& pZDBIn,const uint8_t *&pURFPtr, ZaiErrors *pErrorLog=nullptr);
    ZStatus _importURF(const uint8_t* &pURFPtr, const uint8_t *&pURFPtrEnd, ZaiErrors *pErrorLog=nullptr) ;

    size_t getURFExportSize() const;

    bool hasUser(const checkSum& pUserHash) const { return _UserHash == pUserHash ; }

//    void setUser(const uint8_t* pUserHash) { memmove(_UserHash,pUserHash,SHA256_DIGEST_LENGTH); }

    utf8VaryingString toXml(int pLevel,bool pComment);

//    uint8_t            _UserHash[SHA256_DIGEST_LENGTH];
    checkSum            _UserHash;
    Resourceid_type    _Resource=0;
    UserPrivilegeBase   _Privileges=0;
};

class ZUserAuthorizationArray : public zbs::ZArray<ZUserAuthorization>
{
public:
    ZUserAuthorizationArray() {}
    ~ZUserAuthorizationArray() { clear(); }

    void newAuthorization (const checkSum& pUserHash,Resourceid_type pResourceId,uint32_t pPrivileges)
    {
        push(ZUserAuthorization(pUserHash,pResourceId,pPrivileges));
    }

    utf8VaryingString toXml(int pLevel,bool pComment);

};

class ZUserAttribute
{
public:
    ZUserAttribute() {}

    ZUserAttribute(const ZUserAttribute& pIn) { copyFrom(pIn); }

    ZUserAttribute(const checkSum& pUserHash,uint32_t pUATTR,utf8VaryingString& pContent)
    {
//        setUser(pUserHash);
        _UserHash = pUserHash;
        _UATTR=pUATTR;
        _Content = pContent;
    }

    ZUserAttribute& copyFrom (const ZUserAttribute& pIn)
    {
        _UserHash = pIn._UserHash;
        _UATTR = pIn._UATTR;
        _Content = pIn._Content;
        return *this;
    }

    ZUserAttribute& operator = (const ZUserAttribute& pIn) { return copyFrom(pIn); }


    utf8VaryingString toXml(int pLevel,bool pComment);

    bool hasUser(const checkSum& pUserHash) const { return _UserHash==pUserHash; }


    checkSum            _UserHash;
    UserAttributeBase   _UATTR=0;   /* user attribute type */
    utf8VaryingString   _Content;   /* attribute content */
};

class ZUserAttributeArray : public zbs::ZArray<ZUserAttribute>
{
public:
    ZUserAttributeArray() {}
    ~ZUserAttributeArray() { clear();}

    void newUserAttribute (const checkSum& pUserHash,uint32_t pUATT,utf8VaryingString& pContent)
    {
        push(ZUserAttribute(pUserHash,pUATT,pContent));
    }

    utf8VaryingString toXml(int pLevel,bool pComment);
};


class ZUser
{
public:
    ZUser()
    {

    }
    ZUser(ZUser()&) = delete;

    ~ZUser() {

    }
    ZUser(utf8VaryingString& pUsername,utf8VaryingString& pPassword,const checkSum& pUserHash=checkSum(),const checkSum& pPasswordHash=checkSum())
    {
        _UserName=pUsername;
        _Password=pPassword;

        if (pUserHash.isEmpty())
            _UserHash.compute(&pUsername);
            else
            _UserHash=pUserHash;

        if (pPasswordHash.isEmpty())
            _PasswordHash.compute(&pPassword);
        else
             _PasswordHash=pPasswordHash;
    }

    bool hasUser(const checkSum& pUserHash)
    {
        return pUserHash == _UserHash;
//        return !memcmp(pUserHash,_UserHash,SHA256_DIGEST_LENGTH);
    }

    bool isConsole()
    {
        return _UserPrivileges & UPRIV_Administrator;
    }

    void newAttribute(uint32_t pUATT,utf8VaryingString& pContent) {
        _Attributes.push( ZUserAttribute(_UserHash,pUATT,pContent));
    }
    void newAutorization(uint32_t pResource,uint32_t pPrivileges) {
        _Authorizations.push( ZUserAuthorization(_UserHash,pResource,pPrivileges));
    }

    utf8VaryingString toXml(int pLevel,bool pComment);

    ZStatus fromXml(zxmlNode *pUserNode, int &pErrored, int &pWarned, ZaiErrors* pErrorLog);

    /** _exportMinURF  exports minimal info for user : hash and privileges */
    void _exportMinURF(ZDataBuffer& pZDBURF) ;

    /** _importMinURF  imports minimal info for user : hash and privileges all other fields are lefts as they are */
    ZStatus _importMinURF(const uint8_t*& pPtrIn, const uint8_t* pPtrEnd, ZaiErrors *pErrorLog=nullptr);

    /** _exportURF  exports info for user : NB: attributes and authorizations are not exported and must be exported separatedly */
    void _exportURF(ZDataBuffer& pZDBURF) ;
    /** _importURF  imports info for user : NB: attributes and authorizations are not imported and must be imported separatedly */
    ZStatus _importURF(const uint8_t*& pPtrIn, const uint8_t* pPtrEnd, ZaiErrors *pErrorLog=nullptr);

    inline  size_t _getURFMinSize()
    {
        return SHA256_DIGEST_LENGTH + sizeof(uint32_t) + (sizeof(ZTypeBase)*2) ;
    }
    inline  size_t _getURFSize()
    {
        return   _getURFMinSize() + _UserName.getURFSize() + _creationDate.getURFSize() + _modificationDate.getURFSize() ;
    }

    ZUserAttributeArray     _Attributes;
    ZUserAuthorizationArray _Authorizations;

    checkSum            _UserHash;
    checkSum            _PasswordHash;
    utf8VaryingString   _UserName;
    utf8VaryingString   _Password;
    UserPrivilegeBase   _UserPrivileges=0;
    ZDateFull           _creationDate;
    ZDateFull           _modificationDate;
};


class ZUserArray : public zbs::ZArray<ZUser*>
{
public:
    ZUserArray() {}

    void clear()
    {
        while (size()) {
            delete popR();
        }
    }

    void newUser(utf8VaryingString& pUsername,utf8VaryingString& pPassword,const checkSum& pUserHash=checkSum(),const checkSum& pPasswordHash=checkSum())
    {
        push (new ZUser( pUsername,pPassword,pUserHash, pPasswordHash));
    }

    ZUser *getUser(const checkSum& pUserHash);

    ZStatus removeByUser(const checkSum& pUserHash);


    /**
     * @brief sessionLogin search for B64 encoded string username pB64UName and validate password as HASH256 password using pB64Pass.
     * @param pOutUser Pointer to Corresponding ZUser structure in case of authentication success, nullptr is not.
     * @param pB64UName
     * @param pB64Pass
     * @param pErrorLog
     * @return  ZS_SUCCESS if authentication is successfull
     *          ZS_BADUSERNAME if user is not found in user base
     *          ZS_BADPASSWORD if password does not match
     */
    ZStatus sessionLogin(ZUser* &pOutUser, utf8VaryingString& pB64UName,utf8VaryingString& pB64Pass, ZaiErrors* pErrorLog);

    ZStatus getUserResourcePrivileges(const uint8_t* &pInUserHash, uint32_t , ZaiErrors* pErrorLog);


    ZStatus XmlLoadFromString(const utf8VaryingString &pXmlString, ZaiErrors* pErrorLog);

    ZStatus fromXml(zxmlNode *pRootNode, ZaiErrors* pErrorLog);

    utf8VaryingString XmlSaveToString(bool pComment);
    utf8VaryingString toXml(int pLevel,bool pComment);



    unsigned long     Version = 1000000UL;
};


ZStatus loadUserBase(ZUserArray& pOutUserArray, uriString& pUriBase, ZaiErrors *pErrorLog);

#ifdef __COMMENT__    moved to utfvtemplatestring.h
template <typename _Utf>
/**
 * @brief UtfHashtoHexa  converts hashcode pHash of length pSize to displayable hexa digits with capital letters ('A' in place of 'a') if pCap is set to true.
 * @param pHash
 * @param pSize
 * @param pCap
 * @return  utfVaryingString<_Utf> with displayable hexadigits.
 */
utfVaryingString<_Utf> UtfHashtoHexa(const uint8_t *pHash, size_t pSize=SHA256_DIGEST_LENGTH, bool pCap=true)
{
    utfVaryingString<_Utf> wH;
    _Utf* wPtr=wH.allocateUnitsBZero((pSize*2)+1);

    uint8_t wAChar = 'A';
    if (!pCap)
        wAChar = 'a';

    for (int wi=0; wi < pSize; wi++) {
        uint8_t wLow = uint8_t(pHash[wi] & 0x0F);
        uint8_t wHigh = uint8_t(pHash[wi] & 0xF0) >> 4 ;
        if (wHigh > 9) {
            //            wH.addUtfUnit( uint8_t(wAChar+(wHigh-10)));
            *wPtr++=_Utf(wAChar+(wHigh-10));
        }
        else {
            //            wH.addUtfUnit( uint8_t('0'+ wHigh));
            *wPtr++=_Utf('0'+ wHigh);
        }
        if (wLow > 9) {
            //            wH.addUtfUnit(uint8_t(wAChar+(wLow-10)));
            *wPtr++=_Utf(wAChar+(wLow-10));
        }
        else {
            //            wH.addUtfUnit(uint8_t('0'+ wLow));
            *wPtr++=_Utf('0'+ wLow);
        }
    }
    return(wH);
} // UtfHashtoHexa
#endif // __COMMENT__


const char* decode_UserPrivilege(UserPrivilegeBase pPriv) ;

const char* decode_UATTR(UserAttributeBase pUATTR);


} // namespace zbs


extern zbs::ZUserArray UserArray;


#endif // ZAUTHORIZATIONS_H
