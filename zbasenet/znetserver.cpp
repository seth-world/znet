#include "znetserver.h"

#include <zxml/zxmlprimitives.h>
#include <ztoolset/zaierrors.h>


utf8VaryingString ZNetServer::toXml(int pLevel)
{
  utf8VaryingString wReturn = fmtXMLnode("znetserver", pLevel);
  wReturn += fmtXMLchar("hostname", Host.toCChar(), pLevel + 1);
  wReturn += fmtXMLint("port", Port, pLevel + 1);
  wReturn += fmtXMLendnode("znetserver", pLevel);
  return wReturn;
} // ZNetServer::toXml


int ZNetServer::fromXml(zxmlElement *pRootNode, ZaiErrors *pErrorlog)
{
  zxmlElement *wRootNode;
  utf8VaryingString wXmlHexaId;
  utf8VaryingString wValue;
  utf8VaryingString wCValue;
  ZStatus wSt = pRootNode->getChildByName((zxmlNode *&) wRootNode, "znetserver");
  if (wSt != ZS_SUCCESS) {
    pErrorlog->logZStatus(
        ZAIES_Error,
        wSt,
        "ZNetServer::fromXml-E-CNTFINDND Error cannot find node element with name <%s> status "
        "<%s>",
        "zserver",
        decode_ZStatus(wSt));
    return -1;
  }

  if (XMLgetChildInt(wRootNode, "port", Port, pErrorlog) < 0) {
    fprintf(stderr,
        "ZNetServer::fromXml-E-CNTFINDPAR Cannot find parameter %s. It will stay to its "
        "default.",
        "port");
  }

  if (XMLgetChildText(wRootNode, "hostname", wValue, pErrorlog) < 0) {
    fprintf(stderr,
        "ZNetServer::fromXml-E-CNTFINDPAR Cannot find parameter %s. It will stay to its "
        "default.",
        "hostname");
  } else
    Host = wValue.toUtf();

  return 0;
} // ZNetServer::fromXml
