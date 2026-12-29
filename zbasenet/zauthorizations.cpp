#include "zauthorizations.h"
#include "ztoolset/zaierrors.h"
#include "zxml/zxml.h"
#include "zxml/zxmlprimitives.h"

#include <openssl/sha.h>


zbs::ZUserArray UserArray;

/*
<zuserbase>
    <version> </version>
<zuserarray>

    <zuser>
        <name> </name>
        <password> </password>

        <namehash> </namehash>
        <passwordhash> </passwordhash>

        <creationdate> </creationdate>
        <modificationdate> </modificationdate>

        <attributearray>
            <zattribute>
                <uatt>      <!-- uint32_t user attribute type  -->
                </uatt>
                <content>   <!-- utf8VaryingString user attribute content  -->
                </content>
            </zattribute>
            ...
        </attributearray>

        <userauthorizationarray>
            <resource>          <!-- uint32_t resource type  -->
            </resource>
            <privileges>        <!-- uint32_t privilege mask for user using this resource -->
            </privileges>
            ...
        </userauthorizationarray>
    </zuser>
    ...
</zuserarray>
</zuserbase>
*/

namespace zbs {






ZStatus ZUserArray::XmlLoadFromString(const utf8VaryingString &pXmlString,ZaiErrors* pErrorLog)
{
    ZStatus wSt;

    zxmlDoc *wDoc = nullptr;
    zxmlElement *wRoot = nullptr;
    zxmlElement *wUserBaseRootNode=nullptr;

    pErrorLog->setContext("ZUser::XmlLoadFromString");

    wDoc = new zxmlDoc;

    wSt = wDoc->XmlParseFromMemory(pXmlString,pErrorLog);
    if (wSt != ZS_SUCCESS) {
        return wSt;
    }
    wSt = wDoc->getRootElement(wRoot);
    if (wSt != ZS_SUCCESS) {
        pErrorLog->logZExceptionLast("ZUserArray::XmlLoadFromString");
        return wSt;
    }
    if (!(wRoot->getName() == "zuserbase")) {
        pErrorLog->errorLog(
            "ZUserArray::XmlLoadFromString-E-INVROOT Invalid root node name <%s> expected <zuserbase>",
            wRoot->getName().toCChar());
        return ZS_XMLINVROOTNAME;
    }

    utf8VaryingString wVersionStr ;

    unsigned long wVersion;
    wSt=wRoot->getAttributeValue((const utf8_t*)"version",wVersionStr);
    if (wSt != ZS_SUCCESS) {
        pErrorLog->errorLog(
            "ZUserArray::XmlLoadFromString-W-VERNUL cannot find attribute VERSION for root node <zuserbase>");
        //      return ZS_XMLINVROOTNAME;
        wVersion = __VERSION_MAX__ ;
    }
    else {
        wVersion = getVersionNum(wVersionStr);
    }


    wSt=wRoot->getChildByName((zxmlNode*&)wUserBaseRootNode,"zuserarray");
    if (wSt!=ZS_SUCCESS)
    {
        pErrorLog->logZStatus(
            ZAIES_Error,
            wSt,
            "ZUserArray::XmlLoadFromString-E-CNTFINDND Error cannot find node element with name <%s> status <%s>",
            "zuserarray",
            decode_ZStatus(wSt));
        return wSt;
    }

    wSt = fromXml(wUserBaseRootNode,  pErrorLog);

    XMLderegister((zxmlNode *&) wUserBaseRootNode);
    XMLderegister((zxmlNode *&) wRoot);

    return wSt;
}//ZUserArray::XmlLoadFromString

ZStatus
ZUserArray::fromXml(zxmlNode* pRootNode ,ZaiErrors* pErrorlog)
{

    zxmlElement *wUserBaseNode=nullptr;
    zxmlElement *wFieldsRootNode=nullptr;
    zxmlElement *wZUserNode=nullptr;
    zxmlElement *wSwapNode=nullptr;
    utf8VaryingString wXmlHexaId;

    utf8VaryingString wValue;
    utf8VaryingString wCValue;
    int wErroredFields=0,wWarnedFields=0;



    wUserBaseNode=( zxmlElement *)pRootNode;
    if( wUserBaseNode->getName() != "zuserarray")
    {
        pErrorlog->logZStatus(ZAIES_Fatal,
                              ZS_XMLINVROOTNAME,
                              "ZUserArray::fromXml-F-INVROOTNAME Wrong name <%s> for given root node. Expected <zuserarray> ",wUserBaseNode->getName().toCChar());
        return ZS_XMLINVROOTNAME;
    }


    ZStatus wSt=wUserBaseNode->getFirstChild((zxmlNode*&)wZUserNode);


    while (wSt==ZS_SUCCESS)
    {
        if (wUserBaseNode->getName() == "zuser") {
            ZUser* wZUser=new ZUser;
            wSt=wZUser->fromXml(wZUserNode,wErroredFields,wWarnedFields,pErrorlog);
            if (wSt > 0) /* ZS_SUCCESS or ZS_WARNING  -> field is oK */
                push(wZUser);
            else
                delete wZUser;

        } // if (wUserBaseNode->getName() == "zuser")
        wSt=wZUserNode->getNextNode((zxmlNode*&)wSwapNode);
        XMLderegister(wZUserNode);
        wZUserNode=wSwapNode;
    }
    pErrorlog->textLog("ZUserArray::fromXml\n"
                       "___________User definitions load report____________________\n"

                       " %ld loaded.\n"
                       " %d fields warned.\n"
                       " %d errored and not loaded.\n"
                       "_____________________________________________________________",
                       count(), wWarnedFields,wErroredFields);

    XMLderegister(wUserBaseNode);
    XMLderegister(wFieldsRootNode);
    return pErrorlog->hasError()?ZS_XMLERROR:ZS_SUCCESS;
}//ZUserArray::fromXml


ZStatus
ZUser::fromXml(zxmlNode *pUserNode,int &pErrored,int &pWarned, ZaiErrors *pErrorLog)
{

bool        wErrored=false, wWarned=false;
bool        wUserHashismissing=false,wPasswordHashismissing=false;
zxmlElement *wRootNode;
utf8VaryingString wXmlHexaId;
utf8VaryingString wStringValue;
utf8VaryingString   wName;
ZDateFull           wDate;
bool wBool;
unsigned int  wInt;
ZTypeBase     wZType;
    if (pUserNode->getName()!="zuser")
    {
        pErrorLog->logZStatus(ZAIES_Error,
                              ZS_XMLINVROOTNAME,
                              "ZUser::fromXml-E-CNTFINDPAR Cannot find root node <%s>. Stopping xml parsing.",
                              "zuser");
        pErrored++;
        return ZS_XMLINVROOTNAME;
    }

    wRootNode = (zxmlElement *)pUserNode;

    if (XMLgetChildText(wRootNode, "name", wName, pErrorLog) < 0) {
        pErrorLog->logZStatus(ZAIES_Error,ZS_XMLMISSREQ,
                              "ZUser::fromXml-E-CNTFINDPAR Cannot find field %s .",
                              "name");
        wErrored=true;
    }
    else
        _UserName=wName.toCChar();


    if (XMLgetChildText(wRootNode, "password", wStringValue, pErrorLog) < 0) {
        pErrorLog->logZStatus(ZAIES_Error,ZS_XMLMISSREQ,
                              "ZUser::fromXml-E-CNTFINDPAR Cannot find field %s .",
                              "password");
        wErrored=true;
    }
    else
        _Password=wStringValue.toCChar();



    if (XMLgetChildZDateFull(wRootNode, "creationdate", wDate, pErrorLog) < 0) {
        pErrorLog->logZStatus(ZAIES_Error,ZS_XMLMISSREQ,
                              "ZUser::fromXml-E-CNTFINDPAR Cannot find field %s .",
                              "creationdate");
        wErrored=true;
    }
    else
        _creationDate=wDate;

    if (XMLgetChildZDateFull(wRootNode, "modificationdate", wDate, pErrorLog) < 0) {
        pErrorLog->logZStatus(ZAIES_Error,ZS_XMLMISSREQ,
                              "ZUser::fromXml-E-CNTFINDPAR Cannot find field %s .",
                              "modificationdate");
        wErrored=true;
    }
    else
        _modificationDate=wDate;


    /* hashcodes */

//    memset (_UserHash,0,SHA256_DIGEST_LENGTH);

    if (XMLgetChildText(wRootNode, "namehash", wXmlHexaId, pErrorLog,ZAIES_Warning) < 0) {
        pErrorLog->warningLog(
            "ZUser::fromXml-W-CNTFINDPAR node <namehash> is missing for named %s.",
            wName.toCChar());
        wWarned=true;
        wUserHashismissing=true;
    }
    else {

        /* convert from hexa value byte per byte */



        if (wXmlHexaId.strlen() < (SHA256_DIGEST_LENGTH*2)) {
            pErrorLog->warningLog("ZUser::fromXml-E- HexaStringConversion For username %s invalid hashcode hexa string size for username. Expected %ld got %ld.\n",
                                  wName.toCChar(),
                                  (SHA256_DIGEST_LENGTH*2),
                                  wXmlHexaId.strlen());
            wUserHashismissing=true;
            wWarned=true;
        }
        else {
            _UserHash.fromHexa(wXmlHexaId);
 //           convertHexaStrToHash(wXmlHexaId,_UserHash,SHA256_DIGEST_LENGTH,0);
        }

    }

//    memset (_PasswordHash,0,SHA256_DIGEST_LENGTH);

    if (XMLgetChildText(wRootNode, "passwordhash", wXmlHexaId, pErrorLog,ZAIES_Warning) < 0) {
        pErrorLog->warningLog(
            "ZUser::fromXml-W-CNTFINDPAR node <passwordhash> is missing for named %s.",
            wName.toCChar());
        wWarned=true;
        wPasswordHashismissing=true;
    }
    else {
        /* convert from hexa value byte per byte */



        if (wXmlHexaId.strlen() < (SHA256_DIGEST_LENGTH*2)) {
            pErrorLog->warningLog("ZUser::fromXml-E- HexaStringConversion For username %s invalid hashcode hexa string size for password. Expected %ld got %ld.\n",
                                  wName.toCChar(),
                                  (SHA256_DIGEST_LENGTH*2),
                                  wXmlHexaId.strlen());
            wPasswordHashismissing=true;
        }
        else {
            _PasswordHash.fromHexa(wXmlHexaId);
//            convertHexaStrToHash(wXmlHexaId,_PasswordHash,SHA256_DIGEST_LENGTH,0);
        }

    } // else



    if ((!wErrored) && wUserHashismissing) {
        _UserHash.compute(&wName);
//        SHA256(wName.toUtf(),_UserName.strlen(),_UserHash);
        wXmlHexaId.clear();
        pErrorLog->infoLog(
            "ZUser::fromXml-I-RECOMPHASH User <%s> : recomputing hashcode for username : value is <%s>.",
            wName.toCChar(),
            _UserHash.toHexa().toCChar());
//            convertHashToStr(wXmlHexaId,_UserHash,SHA256_DIGEST_LENGTH).toCChar());
    }

    if ((!wErrored) && wPasswordHashismissing) {
        _PasswordHash.compute(&wXmlHexaId);
//        SHA256(wName.toUtf(),_Password.strlen(),_PasswordHash);
        wXmlHexaId.clear();
        pErrorLog->infoLog(
            "ZUser::fromXml-I-RECOMPHASH User <%s> : recomputing hashcode for username : value is <%s>.",
            wName.toCChar(),
            _UserHash.toHexa().toCChar());
//            convertHashToStr(wXmlHexaId,_PasswordHash,SHA256_DIGEST_LENGTH).toCChar());
    }


    if (wErrored) {
        pErrored++;
        return ZS_XMLMISSREQ;
    }
    if (wWarned) {
        pWarned++;
        return ZS_XMLWARNING;
    }


    return ZS_SUCCESS;
}



uint8_t _getValueFromHexaDigit(uint8_t pDigitValue)
{
    if ((pDigitValue > 0x0F) || (pDigitValue < 0))  {
        fprintf (stderr,"_getHexaFromDigitValue-F-OUTBND Value %d must be [0, 0x0F].\n",pDigitValue);
        abort();
    }

    if (pDigitValue >= 'A') {
        return uint8_t(pDigitValue - uint8_t('A') + 10 ) ;
    }
    return uint8_t(pDigitValue) - uint8_t('0');
}



uint8_t _getDigitFromSemiByteValue(uint8_t pSemiByteValue)
{
    if (pSemiByteValue > 9) {
        return uint8_t(pSemiByteValue - 10 ) + uint8_t('A') ;
    }
    return uint8_t(pSemiByteValue) + uint8_t('0') ;
}

std::pair<uint8_t,uint8_t> _getHexaDigitsPairFromByteValue(int pDigitValue)
{
    std::pair<uint8_t,uint8_t> wRet;

    uint8_t wFirst = uint8_t (pDigitValue & 0x0F) ;
    uint8_t wSecond = uint8_t ((pDigitValue & 0xF0) >> 4 );
    wRet.first = _getDigitFromSemiByteValue(wFirst);
    wRet.second = _getDigitFromSemiByteValue(wSecond);
    return wRet;
}

ZStatus
convertHexaStrToHash(utf8VaryingString& pHexaStr,uint8_t* pOutHash,size_t pOutHashSize=SHA256_DIGEST_LENGTH,size_t pOffset=0)
{
    memset (pOutHash,0,pOutHashSize);

    if (pHexaStr.strlen() < ((pOutHashSize*2)+pOffset)) {
        fprintf(stderr,"HexaStringConversion invalid string size. Expected %ld got %ld.\n",pHexaStr.strlen(),(pOutHashSize*2)+pOffset);
        return ZS_INVSIZE;
    }
    int wHashI = 0;
    size_t wLen =  (pOutHashSize*2)+pOffset ;
    for (int wi=pOffset ; wi < wLen ; wi++) {
        pOutHash[wHashI]    =_getValueFromHexaDigit(pHexaStr[wi++]);
        pOutHash[wHashI++] +=_getValueFromHexaDigit(pHexaStr[wi]);
    }
    return ZS_SUCCESS;
}



utf8VaryingString&
convertHashToStr(utf8VaryingString& pOutHexaStr,uint8_t* pInHash,size_t pInHashSize=SHA256_DIGEST_LENGTH)
{
    uint8_t wBuf [(pInHashSize*2)+1];
    memset(wBuf,0,(pInHashSize*2)+1);
    size_t wHashStrI = 0;
    for (size_t wi=0 ; wi < pInHashSize; wi++) {

        uint8_t wFirst = uint8_t (pInHash[wi] & 0x0F) ;
        uint8_t wSecond = uint8_t ((pInHash[wi]& 0xF0) >> 4 );

        wBuf[wHashStrI++] = _getDigitFromSemiByteValue(wFirst);
        wBuf[wHashStrI++] = _getDigitFromSemiByteValue(wSecond);
    }
    pOutHexaStr += wBuf;
    return pOutHexaStr;
}



utf8VaryingString
ZUserArray::XmlSaveToString(bool pComment)
{
    utf8VaryingString wReturn = fmtXMLdeclaration();
    wReturn += fmtXMLmainVersion("zuserbase",__ZUSER_AUTHORIZATION_VERSION__,0);
    wReturn += toXml(1,pComment);
    wReturn += fmtXMLendnode("zuserbase",0);
    return wReturn;
}

utf8VaryingString
ZUserArray::toXml(int pLevel,bool pComment)
{
    int wLevel=pLevel+1;
    utf8VaryingString wReturn;
    ZDataBuffer wB64;
    wReturn = fmtXMLnode("zuserarray",pLevel);

    wReturn += fmtXMLversion("version",Version,wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," /version/ field is the local version of user database (not to be confused with software version).");


    for (int wi=0; wi < size(); wi++) {
        wReturn += Tab(wi)->toXml(wLevel,pComment);
    }


    wReturn += fmtXMLendnode("zuserarray",pLevel);
    return wReturn;
} // ZUserArray::toXml


utf8VaryingString
ZUser::toXml(int pLevel,bool pComment)
{
    int wLevel=pLevel+1;
    utf8VaryingString wReturn;
    ZDataBuffer wB64;
    wReturn = fmtXMLnode("zuser",pLevel);

    wReturn += fmtXMLchar("username",_UserName.toCChar(),wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," to be later suppressed.");
    wReturn += fmtXMLchar("password",_Password.toCChar(),wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," to be later suppressed.");

    wReturn += fmtXMLchar("userhash",_UserHash.toHexa(),wLevel);
    wReturn += fmtXMLchar("passwordhash",_PasswordHash.toHexa(),wLevel);


/*
    wReturn += fmtXMLchar("userhash",UtfHashtoHexa(_UserHash,SHA256_DIGEST_LENGTH).toCChar(),wLevel);
    wReturn += fmtXMLchar("passwordhash",HashtoHexa(_PasswordHash,SHA256_DIGEST_LENGTH).toCChar(),wLevel);
*/

    wReturn += fmtXMLdatefull("creationdate",_creationDate,wLevel);
    wReturn += fmtXMLdatefull("modificationdate",_modificationDate,wLevel);

    wReturn += _Attributes.toXml(pLevel,pComment);
    wReturn += _Authorizations.toXml(pLevel,pComment);


    wReturn += fmtXMLendnode("zuser",pLevel);
    return wReturn;
} // ZUser::toXml




size_t
ZUserAuthorization::getURFExportSize() const
{
    return  (sizeof(ZTypeBase) * 4) + SHA256_DIGEST_LENGTH + sizeof(uint32_t) + sizeof(uint32_t);

}

/**
 * @brief _exportURF export current varying utf string into an URF format.
 *  Container used is a ZDataBuffer that may be provided by calling procedure.
 *  Universal Record Format is ALWAYS big endian regardless what platform is used.
 *
 *  URF format for an utf Varying string.
 *
 *  URF header depends on the type of object given by the first header information : ZTypeBase (ZType_type)
 *  for an utfVaryingString, header is as follows
 *
 *  URF data is converted to Universal format.
 *  Universal format is big endian with special encoding for atomic data that allows to sort on the whole data in a coherent, simple maner.
 *
 *header :
 *   - ZTypeBase : ZType_utf8VaryingString, ZType_utf16VaryingString,... Gives the Character Unit size with ZType_AtomicMask
 *   - uint64_t number of character units effectively contained within the string.
 *
 *
 *  see <ZType_Type vs Header sizes> in file <zindexedfiles/znaturalfromurf.cpp>
 *data :
 *  a suite of _Utf character unit sequense up to number of characters units.
 *  _Utf character units are converted to big endian if necessary.
 *
 * limits :
 *
 *  Maximum size is in bytes :      	18446744073709551615 (2^64-1)
 *
 * @param pURF  a ZDataBuffer that will contain URF data in return.
 * @return full size of exported data
 */
void
ZUserAuthorization::_exportURF(ZDataBuffer &pURF) const
{
    uint8_t* wURF_Ptr = pURF.extendBZero(getURFExportSize());
    uint8_t* wURF_PtrEnd =  wURF_Ptr + pURF.getByteSize();

    wURF_Ptr=URFsetReversed<ZTypeBase>(wURF_Ptr,ZType_CAuthorization);

    _UserHash._exportURF_Ptr(wURF_Ptr);
    /*
    wURF_Ptr=URFsetReversed<ZTypeBase>(wURF_Ptr,ZType_CheckSum);
    const uint8_t* wHashPtr= (const uint8_t*)_UserHash;
    URFexportUint8Blockptr(wURF_Ptr,wHashPtr,SHA256_DIGEST_LENGTH);
    */
    URFexportAtomic_Ptr<int64_t>(_Resource,wURF_Ptr,wURF_PtrEnd);
    URFexportAtomic_Ptr<uint32_t>(_Privileges,wURF_Ptr,wURF_PtrEnd);

//    return getURFExportSize();
}//_exportURF

ZStatus
ZUserAuthorization::_importURF(ZDataBuffer& pZDBIn, const uint8_t *&pURFPtr, ZaiErrors *pErrorLog)
{
    const uint8_t * wURFPtrEnd= (const uint8_t *) (pZDBIn.getData()+pZDBIn.getByteSize());
    if (pURFPtr==nullptr) {
        pURFPtr = (const uint8_t *) pZDBIn.getData();
    }
    return _importURF(pURFPtr,wURFPtrEnd, pErrorLog);
}

ZStatus
ZUserAuthorization::_importURF(const uint8_t *&pURFPtr,const uint8_t *&pURFPtrEnd, ZaiErrors* pErrorLog)
{
    ZStatus wSt=URFsearchNextZType_Ptr(pURFPtr,pURFPtrEnd,ZType_CAuthorization,pErrorLog);
    if (isZStatusErrored(wSt)) {
        return wSt;
    }

    /* next ZType MUST BE ZType_CheckSum */

    wSt=URFsearchNextZType_Ptr(pURFPtr,pURFPtrEnd,ZType_CheckSum,pErrorLog);
    if (isZStatusErrored(wSt)) {
        return wSt;
    }
    if (wSt!=ZS_SUCCESS) {  /* must be ZS_FOUND : there is a hole within data surface */
        pErrorLog->warningLog("ZUserAuthorization::_importURF-W-HOLE A hole has been detected within ZUserAuthorization structure before field <%s>.","_UserHash");
    }
    wSt=_UserHash._importURF(pURFPtr);
//    URFimportUint8Blockptr(_UserHash,pURFPtr,SHA256_DIGEST_LENGTH);
    ZTypeBase wT = ZType_S64;
    wSt=URFimportSpecificAtomic<Resourceid_type>(_Resource,wT,pURFPtr,pURFPtrEnd);
    wT = ZType_U32;
    wSt=URFimportSpecificAtomic<uint32_t>(_Privileges,wT,pURFPtr,pURFPtrEnd);

    return wSt;
}//_importURF




void ZUser::_exportMinURF(ZDataBuffer& pZDBURF)
{
    size_t pSize= _getURFMinSize() ;
    uint8_t* wPtr= pZDBURF.extend(pSize) ;
    uint8_t* wPtrEnd=wPtr+pSize;

    URFexportAtomic_Ptr<ZTypeBase>(ZType_CheckSum,wPtr,wPtrEnd);
    uint8_t* wPtrIn=_UserHash.content;
    int wi = 0;
    while (wi++ < SHA256_DIGEST_LENGTH) {
        *wPtr++ = *wPtrIn++;
    }
    URFexportAtomic_Ptr<ZTypeBase>(ZType_U32,wPtr,wPtrEnd);
    memmove(wPtr,&_UserPrivileges,sizeof(uint32_t));
    wPtr += sizeof(uint32_t);
}
void ZUser::_exportURF(ZDataBuffer& pZDBURF)
{
    size_t pSize= _getURFSize() ;
    uint8_t* wPtr= pZDBURF.extend(pSize) ;
    uint8_t* wPtrEnd=wPtr+pSize;

    /* User hash */
    _UserHash._exportURF_Ptr(wPtr);
/*    URFexportAtomic_Ptr<ZTypeBase>(ZType_CheckSum,wPtr,wPtrEnd);
    uint8_t* wPtrIn=_UserHash;
    int wi = 0;
    while (wi++ < SHA256_DIGEST_LENGTH) {
        *wPtr++ = *wPtrIn++;
    }
*/
    /* Password hash */
    _PasswordHash._exportURF_Ptr(wPtr);
    /*
    URFexportAtomic_Ptr<ZTypeBase>(ZType_CheckSum,wPtr,wPtrEnd);
    wPtrIn=_PasswordHash;
    wi = 0;
    while (wi++ < SHA256_DIGEST_LENGTH) {
        *wPtr++ = *wPtrIn++;
    }
*/
    /* username as string */
    _UserName._exportURF_Ptr(wPtr);

    /* PASSWORD STRING IS NEVER EXPORTED */

    /* Dates */

    _creationDate._exportURF_Ptr(wPtr);
    _modificationDate._exportURF_Ptr(wPtr);
}
ZStatus ZUser::_importMinURF(const uint8_t*& pPtrIn, const uint8_t* pPtrEnd,ZaiErrors* pErrorLog)
{

    if (pPtrIn+_getURFMinSize() > pPtrEnd) {
        if (pErrorLog) {
            pErrorLog->logZStatus(ZAIES_Error,ZS_OUTBOUND,"_importURF-S-OUTBND Not enough space in buffer to import user data.");
        }
        else
            _DBGPRINT("URFimportAtomicWithZType-S-OUTBND Not enough space in buffer to import user data.\n");
        return ZS_OUTBOUND;
    }


    /* hash code */
    ZStatus wSt=URFsearchNextZType_Ptr(pPtrIn,pPtrEnd, ZType_CheckSum,pErrorLog);
    if (isZStatusErrored(wSt))
        return wSt;
    uint8_t* wPtrOut=_UserHash.content;
    for (int wi=0; wi<SHA256_DIGEST_LENGTH; wi++) {
        *wPtrOut++ = *pPtrIn++;
    }
    /* privileges */
    return URFimportSpecificAtomic<uint32_t>(_UserPrivileges, ZType_U32,pPtrIn,pPtrEnd,pErrorLog);
}

utf8VaryingString
ZUserAttributeArray::toXml(int pLevel,bool pComment)
{
    utf8VaryingString wReturn;
    int wLevel = pLevel+1;
    wReturn += fmtXMLnode("attributearray",pLevel);

    for (int wi=0; wi < size() ; wi++)
        wReturn += Tab(wi).toXml(wLevel,pComment);

    wReturn += fmtXMLendnode("attributearray",pLevel);

    return wReturn;
}

utf8VaryingString
ZUserAttribute::toXml(int pLevel,bool pComment)
{
    utf8VaryingString wReturn;
    int wLevel = pLevel+1;
    wReturn += fmtXMLnode("attribute",pLevel);

    wReturn += fmtXMLuint32("uattr",_UATTR,wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," uint32_t user attribute type (see enum UserAttribute_type ).");

    wReturn += fmtXMLstring("content",_Content,wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," utf8VaryingString user attribute content.");

    wReturn += fmtXMLendnode("attribute",pLevel);

    return wReturn;
}

utf8VaryingString
ZUserAuthorizationArray::toXml(int pLevel,bool pComment)
{
    utf8VaryingString wReturn;
    int wLevel = pLevel+1;
    wReturn += fmtXMLnode("userauthorizationarray",pLevel);

    for (int wi=0; wi < size() ; wi++)
        wReturn += Tab(wi).toXml(wLevel,pComment);

    wReturn += fmtXMLendnode("userauthorizationarray",pLevel);

    return wReturn;
}

utf8VaryingString
ZUserAuthorization::toXml(int pLevel,bool pComment)
{
    utf8VaryingString wReturn;
    int wLevel = pLevel+1;
    wReturn += fmtXMLnode("userauthorization",pLevel);

    wReturn += fmtXMLuint32("resource",_Resource,wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," uint32_t resource identifier.");
    wReturn += fmtXMLuint32("privileges",_Privileges,wLevel);
    if (pComment)
        fmtXMLaddInlineComment(wReturn," uint32_t privilege mask for user using this resource.");

    wReturn += fmtXMLendnode("userauthorization",pLevel);

    return wReturn;
}

ZUser* ZUserArray::getUser(const checkSum &pUserHash)
{

    int wi=0;
    for (;  ( wi < size() ); wi++ ) {
        if ( Tab(wi)->hasUser(pUserHash)  ) {
            return Tab(wi);
        }
    }
    return nullptr;
} // getUser


ZStatus ZUserArray::removeByUser(const checkSum& pUserHash)
{
    int wi=0;
    for (;  ( wi < size() ); wi++ ) {
        if ( Tab(wi)->hasUser(pUserHash)  ) {
            lock();
            delete Tab(wi);
            remove(wi);
            unlock();
            return ZS_SUCCESS;
        }
    }
    return ZS_NOTFOUND;
}




ZStatus ZUserArray::sessionLogin(ZUser* &pOutUser, utf8VaryingString& pB64UName,utf8VaryingString& pB64Pass, ZaiErrors* pErrorLog)
{
    pErrorLog->setContext("user loggin");
    utf8VaryingString wUName = pB64UName.decodeB64();
    utf8VaryingString wPassword = pB64Pass.decodeB64();

    checkSum wPassHash, wUHash ;

/*
    uint8_t wUHash[SHA256_DIGEST_LENGTH];
    uint8_t wPassHash[SHA256_DIGEST_LENGTH];

    SHA256(wUName.toUtf(),wUName.strlen(),wUHash);
    SHA256(wPassword.toUtf(),wPassword.strlen(),wPassHash);
*/
    wPassHash.compute(&wPassword);
    wUHash.compute(&wUName);

    pOutUser = nullptr;

    int wi=0;
    ZStatus wSt=ZS_NOTFOUND;
    for (;  ( wi < size() ); wi++ ) {
        if ( Tab(wi)->_UserName  == wUName ) {
            wSt = ZS_FOUND;
            break;
        }
    }
    if (wSt!=ZS_FOUND) {
        pErrorLog->errorLog("Invalid user name <%s>",wUName.toCChar());
        return ZS_BADUSERNAME;
    }
    if (!(wPassHash ==Tab(wi)->_PasswordHash)) {
        pErrorLog->errorLog("Invalid password for user name <%s>",wUName.toCChar());
        return ZS_BADPASSWORD;
    }

    pOutUser = Tab(wi);
    pErrorLog->textWithTimeStamp(ZAIES_Info, "User name <%s> successfully logged in.",wUName.toCChar());
    return ZS_SUCCESS;
} // sessionLogin



ZStatus loadUserBase(ZUserArray& pOutUserArray,uriString& pUriBase, ZaiErrors* pErrorLog)
{
    pErrorLog->setContext("loadUserBase");
    UserArray.clear();

    utf8VaryingString wContent;
    ZStatus wSt=pUriBase.loadUtf8(wContent);
    if (wSt!=ZS_SUCCESS)
        return wSt;

    UserArray.clear();
    return UserArray.XmlLoadFromString(wContent,pErrorLog);
}


const char*
decode_UserPrivilege(UserPrivilegeBase pPriv)
{
    switch (pPriv)
    {
    case UPRIV_SingleUser:
        return "UPRIV_SingleUser";
    case UPRIV_SuperUser:
        return "UPRIV_SuperUser";
    case UPRIV_Administrator:
        return "UPRIV_Administrator";
    case UPRIV_End:
        return "UPRIV_End";
    default:
        return "Unknown user privilege";
    }

}




const char*
decode_UATTR(UserAttributeBase pUATTR)
{
    switch (pUATTR)
    {
    case UATTR_Nothing:
        return "UATTR_Nothing";
    case UATTR_Title:
        return "UATTR_Title";
    case UATTR_FirstName:
        return "UATTR_FirstName";
    case UATTR_MiddleName:
        return "UATTR_MiddleName";
    case UATTR_LastName:
        return "UATTR_LastName";
    case UATTR_Email:
        return "UATTR_Email";
    case UATTR_Phone:
        return "UATTR_Phone";
    case UATTR_MobilePhone:
        return "UATTR_MobilePhone";
    case UATTR_Address1:
        return "UATTR_Address1";
    case UATTR_Address2:
        return "UATTR_Address2";
    case UATTR_ZipCode:
        return "UATTR_ZipCode";

    case UATTR_City:
        return "UATTR_City";
    case UATTR_State:
        return "UATTR_State";
    case UATTR_Country:
        return "UATTR_Country";

    default:
        return "unknown user attribute";
    }
}



/*

utf8VaryingString decode_UATTR(uint32_t pUATTR)
{
    switch (pUATTR)
    {
    case UATTR_Nothing:
        return "UATTR_Nothing";
    case UATTR_Title:
        return "UATTR_Title";
    case UATTR_FirstName:
        return "UATTR_FirstName";
    case UATTR_MiddleName:
        return "UATTR_MiddleName";
    case UATTR_LastName:
        return "UATTR_LastName";
    case UATTR_Email:
        return "UATTR_Email";
    case UATTR_Phone:
        return "UATTR_Phone";
    case UATTR_Address1:
        return "UATTR_Address1";
    case UATTR_Address2:
        return "UATTR_Address2";
    case UATTR_ZipCode:
        return "UATTR_ZipCode";
    case UATTR_City:
        return "UATTR_City";
    case UATTR_State:
        return "UATTR_State";
    case UATTR_Country:
        return "UATTR_Country";

    default:
        return "Invalid UATTR";
    }
}

*/

} // namespace zbs
