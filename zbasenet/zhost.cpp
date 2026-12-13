#include "zhost.h"

#include <zbasenet/zsocket.h>

ZHost::ZHost()
{

}

bool ZHost::isIpAddress()
{
  return strchr('.')!= nullptr;
}
bool ZHost::isLocalHost()
{
  if ((isEmpty()) || (compareV<char>("127.0.0.1")==0) || (compareV<char>("::1")) || (compareV<char>("localhost")))
      return true;
  if ((compareV<char>("ip6-localhost")==0) || (compareV<char>("ip6-loopback")))
      return true;


    hostent* wHEnt = gethostbyname(toCChar());
    const char* wName=wHEnt->h_name;

    if (compareV<char>(wName)==0)
      return true;
    char** wAliases=wHEnt->h_aliases;
    if (wAliases!=nullptr)
      {
        int wi=0;
        while  (wAliases[wi]!=nullptr)
        {
          if (compareV<char>(wAliases[wi])==0)
            return true;
          wi++;
        }
      }// if wAliases

  return false;
}//isLocalHost

ZArray<utf8VaryingString> ZHost::getHostList()
{
  ZArray<utf8VaryingString> wReturn;
  sethostent(1);
  hostent* wHEnt =nullptr;
  while ((wHEnt=gethostent())!=nullptr)
    wReturn.push(wHEnt->h_name);
  endhostent();
  return wReturn;
}

#include <ztoolset/utfvaryingstring.h>
#include <netdb.h>

ZHost
ZHost::getCurrentHostName()
{
  ZHost wReturn;
  char wHostName[256];
  char *wAddress;
  struct hostent *host_entry;
  int wRet;
  wRet = gethostname(wHostName, sizeof(wHostName)); //find the host name
  host_entry = gethostbyname(wHostName); //find host information
  wAddress = inet_ntoa(*((struct in_addr*) host_entry->h_addr_list[0])); //Convert into IP string

  wReturn=wHostName;
  return wReturn;
}
utf8VaryingString
ZHost::getCurrentHostAddress()
{
  utf8VaryingString wReturn;
  char wHostName[256];
  char *wAddress;
  struct hostent *host_entry;
  int wRet;
  wRet = gethostname(wHostName, sizeof(wHostName)); //find the host name
  host_entry = gethostbyname(wHostName); //find host information
  wAddress = inet_ntoa(*((struct in_addr*) host_entry->h_addr_list[0])); //Convert into IP string

  wReturn=wAddress;
  return wReturn;
}



#ifdef __USE_LINUX__
#include <net/if.h> // for if flags
#include <ifaddrs.h>

zbs::ZArray<ZHostAddress> ZHost::getHostAddresses()
{
  ZHostAddress wHostAddress;

  zbs::ZArray<ZHostAddress> wHA;

  struct ifaddrs * wifAddrs=nullptr;
  struct ifaddrs * wifA=nullptr;
  void * tmpAddrPtr=nullptr;

  getifaddrs(&wifAddrs);

  for (wifA = wifAddrs; wifA != nullptr; wifA = wifA->ifa_next)
    {
      if ((wifA->ifa_flags & IFF_LOOPBACK) ||   // if loopback
          !(wifA->ifa_flags & IFF_RUNNING) )    // or not running
              continue;                         // skip
      int wi=0;
      while ((wi<wHA.count()) && (strcmp(wHA[wi].NetAdapter.toCChar() , wifA->ifa_name)<0))
        wi++;
      if (wi==wHA.count())
        {
        wHostAddress.NetAdapter=wifA->ifa_name;
        wHostAddress.IP4Address.clear();
        wHostAddress.IP6Address.clear();
        wHA.push(wHostAddress);
//        wi=wHA.lastIdx();  // not necessary
        }
        else if (wi!=wHA.count())
          {
          wHostAddress.NetAdapter=wifA->ifa_name;
          wHostAddress.IP4Address.clear();
          wHostAddress.IP6Address.clear();
          wHA.insert(wHostAddress,wi);
          }

      if (wifA ->ifa_addr->sa_family==AF_INET)
        {
        tmpAddrPtr=&((struct sockaddr_in *)wifA->ifa_addr)->sin_addr;
        char addressBuffer[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, tmpAddrPtr, addressBuffer, INET_ADDRSTRLEN);
        wHostAddress.IP4Address=addressBuffer;
         }
      else if (wifA ->ifa_addr->sa_family==AF_INET6)
         {
           tmpAddrPtr=&((struct sockaddr_in *)wifA->ifa_addr)->sin_addr;
           char addressBuffer[INET6_ADDRSTRLEN];
           inet_ntop(AF_INET6, tmpAddrPtr, addressBuffer, INET6_ADDRSTRLEN);
           wHostAddress.IP6Address=addressBuffer;
         }
    }// for
    if (wifAddrs!=nullptr)
        freeifaddrs(wifAddrs);

  return wHA;
}
#endif // __USE_LINUX__

/* ref https://linux.die.net/man/8/ping
 *If ping does not receive any reply packets at all it will exit with code 1.
 *If a packet count and deadline are both specified, and fewer than count packets are received
 * by the time the deadline has arrived, it will also exit with code 1.
 * On other error it exits with code 2.
 * Otherwise it exits with code 0.
 */
bool ZHost::ping ()
{
  utf8VaryingString wPing ;
  wPing.sprintf("ping -c1 -s1 %s > /dev/null 2>&1",toCChar());

  int x = system(wPing.toCChar());
  return x==0;
}
