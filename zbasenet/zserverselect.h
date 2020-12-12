#ifndef ZSERVERSELECT_H
#define ZSERVERSELECT_H

#include <znet/zbasenet/zsocketselect.h>
#include <znet/zbasenet/zserversocket.h>
#include <znet/zbasenet/zserverselectabstract.h>
#include <zthread/zthread.h>



class ZServerSelect:public ZServerSelectAbstract<ZSocketSelect,ZServerSocket>
{
public:
    typedef ZServerSelectAbstract<ZSocketSelect,ZServerSocket> _Base;
/*    ZStatus handleNewConnection();
    void manageEndedClients ();
    ZStatus zstartServer();

    static ZStatus runCore(ZServerSelect* wServer);
    static ZStatus runServerThread(ZArgList *pArglist);
    ZStatus run_mainProcess(void);
    static ZStatus runClientThread(ZArgList *pArgList);
    ZStatus zserverClose(void) ;*/
    void zserverShutdown(void);

    char* getPMSreportAll(ZDataBuffer &pOutput);
    char* getPMSreportClient(long pRank,ZDataBuffer& pOutput);

private:


};


/**
 * @brief ZServerSocketBase::run  listen to incoming connections. accept connection, verify authentication, create a socket for incoming connection create a thread
 * @param pMaxConnections maximum number of allowed connections. If negative, then accepted connection number is set to minimum value 1
 *
 *  Server connection and client authentication scheme
 *
 *  Server receive connection request from client
 *
 *  server creates a thread with argument : pointer to a structure containing
 *  - a pointer to the ZSocket object
 *  - an authentication routine
 *
 *  Authentication routine reads from socket
 *  - user name B64 coded
 *  - password B64 coded
 *
 *  Then call appropriate Authentication base routine (ZAuthentication_baseLinux) that check credentials and returns
 *  - ZS_SUCCESS if authentication is OK
 *  - error status with ZException set with appropriate message if not : either invalid username, invalid password or access right problem
 *
 *  Authentication routine then send returned status to client
 *
 *  If status is not ZS_SUCCESS (not authenticated) connection is closed.
 *
 *
 *
 *
 *  per read level   client thread waits for a conditionnal mutex.
 *      Once unlocked by server main process, a socket read is possible on the socket.
 *
 *      User routine has to read from the socket, process data, write if necessary to the socket and exit
 *      Thread will wait for another read from the socket
 *
 *
 *
 *  per thread level : the whole is managed
 *
 *
 *
 * @return
 */




/*================Functions and globals======================*/

//static ZServerSelect* ActiveServer = nullptr;
//void serverCancellationHandler(int pSignal);
//void clientCancellationHandler(int pSignal);

//ZStatus ZAuthenticate_baseS_Select(ZSocketSelect *pSocket);

timeval setTimevalFromMicroSeconds(uint32_t pMicroseconds);

#endif // ZSERVERSELECT_H
