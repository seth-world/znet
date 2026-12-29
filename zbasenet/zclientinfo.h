#ifndef ZZClientInfo_H
#define ZZClientInfo_H

#include <stdint.h>
#include "zthread/zthread.h"
#include "zsocket.h"

#include "zconsolecommand.h"


namespace zbs {



class ZClientDescription
{
public:
    ZClientDescription() {}
    ~ZClientDescription() {}

    ZClientDescription(const ZClientDescription& pIn) { _copyFrom(pIn); }

    ZClientDescription& _copyFrom(const ZClientDescription& pIn)
    {
        _ThreadId=pIn._ThreadId;
        _ProcessId=pIn._ProcessId;
        _Priority=pIn._Priority;
        _Type=pIn._Type;
        _State=pIn._State;
        return *this;
    }
    ZClientDescription& operator =(const ZClientDescription& pIn) { return _copyFrom(pIn); }

    bool operator ==(ZClientDescription& pOther) { return pOther._ThreadId == _ThreadId; }
    bool operator ==(ZThread_Id& pId) { return pId==_ThreadId; }



    /** @brief URFexport export is done for whole class content : ZType : ZType_CClientDesc.
     *  Numeric values packed without urf header.
     *  values are reversed but not with leading sign(not in universal format)
     */
    void URFexport(ZDataBuffer& pURFData);
    void URFexport_Ptr(uint8_t*& pURFPtr);
    size_t URFgetsize();

    ZStatus URFimport(const uint8_t *&pURFPtr, const uint8_t *pURFPtrEnd, ZaiErrors *pErrorLog);


    ZThread_Id          _ThreadId;
    pid_t               _ProcessId;
    ZThread_Priority    _Priority;
    ZThreadTypeBase     _Type= ZTH_Notype;
    ZThreadStateBase    _State= ZTHS_Nothing;
};




/** @brief ZClientInfo  Each client is being associated with one client socket and one thread */
template <typename  _ClientSocketType>
class ZClientInfo
{
public:
    ZClientInfo() {}
    ZClientInfo(_ClientSocketType* pSocket,ZThread* pThread) {_Socket=pSocket ; _Thread=pThread ; }
    ZClientInfo (_ClientSocketType* pSocket) {_Socket=pSocket ; }
    ~ZClientInfo() { }
    ZClientInfo(const ZClientInfo& pIn) {copyFrom(pIn); }

    ZClientInfo& copyFrom(const ZClientInfo& pIn) { _Socket=pIn._Socket; _Thread = pIn._Thread; return *this;}
    ZClientInfo& operator = (const ZClientInfo& pIn) { return copyFrom(pIn); }

    void setSocket(_ClientSocketType* pSocket) {_Socket=pSocket ;}
    void setThread(ZThread_Id& pId) {_Thread=pId ;}

    bool hasThread() { return _Thread != nullptr; }
    bool hasSocket() { return _Socket != nullptr; }

    _ClientSocketType* createSocketFromFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        _Socket = new _ClientSocketType;
        _Socket->AddressLen = sizeof(_Socket->AddressBulk);
        _Socket->Fd = pFd;
        return _Socket;
    }

    bool hasThreadId(ZThread_Id& pId)
    {
        if (_Thread==nullptr )
            return false;
        return pId ==_Thread->getId() ;
    }
    bool hasSocketFd (SOCKET_DESCRIPTOR_TYPE pFd)
    {
        if (_Socket==nullptr )
            return false;
        return pFd ==_Socket->Fd ;
    }
    ZThreadState_type getState()
    {
        if (_Thread==nullptr)
            return ZTHS_Nothing;
        return _Thread->getState();
    }
    void terminateRequest()
    {
        if (_Thread!=nullptr) {
            if ((_Thread->getState() == ZTHS_Terminated )||(_Thread->getState() < ZTHS_Active))
                fprintf (stderr,"ZClientInfo::terminateRequest-W Sending terminate signal to a non active ZThread. State is <%s>.\n",
                        decode_ZTHS(_Thread->getState()));
            _Thread->addTerminateEvent();
            return;
        }

        fprintf (stderr,"ZClientInfo::terminateRequest-E Sending signal to a null ZThread.\n");
    }
    void cancelRequest()
    {
        if (_Thread!=nullptr) {
            if ((_Thread->getState() == ZTHS_Terminated )||(_Thread->getState() < ZTHS_Active))
                fprintf (stderr,"ZClientInfo::cancelRequest-W Sending signal to a non active ZThread. State is <%s>.\n",
                        decode_ZTHS(_Thread->getState()));

            _Thread->cancelRequest();
            return;
        }
        fprintf (stderr,"ZClientInfo::cancelRequest-E Sending signal to a null ZThread.\n");
    }
    void wakeup()
    {
        if (_Thread==nullptr) {
            fprintf (stderr,"ZClientInfo::wakeup-E Sending wakeup signal to a null ZThread.\n");
            return ;
        }
        _Thread->wakeup();
    }
    /** @brief stopAndDelete
     *      stop thread,
     *      shutdown socket,
     *      delete thread instance,
     *      delete socket instance,
     *      delete ZClientInfo instance,
     */
    void stopAndDelete ()
    {
        if (_Thread!=nullptr) {
            _Thread->addTerminateEvent();
            int wi = 0;
            for (; (wi < 3) && (_Thread->getState()!=ZTHS_Terminated) ; wi++) {
                zsleep (500);
            }
            if (wi==3) {
                _Thread->kill(); // manages mutex lock/unlock
                if (__ZNETVERBOSE__)
                    fprintf(stdout,
                            "%s>> Client thread <%ld> <%s> was not responding before timeout. It has been killed.\n",
                            _GET_FUNCTION_NAME_,
                            _Thread->getId().get_Native_Handle(),
                            _Thread->getIdentity());

            }
            else {
                if (__ZNETVERBOSE__) {
                    fprintf(stdout, "%s>> Client thread id <%ld> identification <%s> has been normally terminated.\n",
                            _GET_FUNCTION_NAME_,
                            _Thread->getId().get_Native_Handle(),
                            _Thread->getIdentity());
                }
            }
            delete _Thread;
        } // if (_Thread!=nullptr)

        if (_Socket!=nullptr) {
            _Socket->zshutdown();
            delete _Socket;
        }
        return;
    } // stopAndDelete

    void sleepRequest(const unsigned long pMilliseconds) { _Thread->sleepRequest(pMilliseconds); }


    ZClientDescription getDescription()
    {
        ZClientDescription wRet;
        wRet._ThreadId = _Thread->getId();
        wRet._ProcessId = _Thread->getProcessId();
        wRet._Priority = _Thread->getPriority();
        wRet._State = _Thread->getState();
        wRet._Type = _Thread->getType();
        return wRet;
    }

    _ClientSocketType*  _Socket=nullptr;
    ZThread*            _Thread=nullptr;

};

template <class _ClientSocketType>
/**
 * @brief The ZClientSocketArray class this ZArray contains pointers to any non terminated client socket that are managed by the server.
 *  It contains pointers to either ZClientSocket or ZSSLClientSocket objects depending on server type
 */
class ZClientInfoArray : public ZArray<ZClientInfo<_ClientSocketType>*>
{
public:
    ZClientInfoArray() {}
    ~ZClientInfoArray()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        while (ZArray<ZClientInfo<_ClientSocketType>*>::size())
            delete ZArray<ZClientInfo<_ClientSocketType>*>::popR();
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
    }
    bool hasThread(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::hasThread-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->hasThread();
    }
    bool hasSocket(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::hasSocket-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->hasSocket();
    }

    void lockBlock()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
    }

    void unLock()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
    }

    ZClientInfo<_ClientSocketType>* getByThreadConst(const ZThread_Id& pId)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasThreadId(pId))
                return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi);
        }
        return nullptr;
    }
    ZClientInfo<_ClientSocketType>* getByThread(ZThread_Id& pId)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasThreadId(pId))
                return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi);
        }
        return nullptr;
    }
    ZClientInfo<_ClientSocketType>* getBySocketFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasSocketFd(pFd))
                return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi);
        }
        return nullptr;
    }

    int idxByThread(ZThread_Id& pId)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasThreadId(pId)) {
                return wi ;
            }
        }
        return -1;
    }

    int idxBySocketFd(SOCKET_DESCRIPTOR_TYPE pFd)
    {
        for (int wi=0; wi < ZArray<ZClientInfo<_ClientSocketType>*>::size() ; wi++) {
            if (ZArray<ZClientInfo<_ClientSocketType>*>::Tab(wi)->hasSocketFd(pFd)) {
                return wi;
            }
        }
        return -1;
    }

    long pop()
    {
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::last();
        long wRet = ZArray<ZClientInfo<_ClientSocketType>*>::pop();
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
        return wRet;
    }
    long removeAt(long pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::removeAt-E-OUTBND index %d i out of bound.n",pIdx);
            return -1;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::manualLockBlock();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::at(pIdx);
        long wRet = ZArray<ZClientInfo<_ClientSocketType>*>::erase(pIdx);
        ZArray<ZClientInfo<_ClientSocketType>*>::manualUnlock();
        return wRet;
    }

    ZThreadState_type getState(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::getState-E-OUTBND index %d out of bound.n",pIdx);
            return ZTHS_Nothing;
        }
        return ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->getState();
    }
    void cancelRequest(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::cancelRequest-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->cancelRequest();
    }

    void wakeup(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::wakeup-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->wakeup();
    }
    /** @brief deleteAndRemove
     *      stop thread,
     *      shutdown socket,
     *      delete thread instance,
     *      delete socket instance,
     *      delete ZClientInfo instance,
     *      remove rank
     */
    void deleteAndRemove(int pIdx)
    {
        if (pIdx > ZArray<ZClientInfo<_ClientSocketType>*>::size()) {
            fprintf(stderr,"ZClientInfoArray::deleteAndRemove-E-OUTBND index %d out of bound.n",pIdx);
            return ;
        }
        ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx)->stopAndDelete();
        delete ZArray<ZClientInfo<_ClientSocketType>*>::Tab(pIdx);
        ZArray<ZClientInfo<_ClientSocketType>*>::remove(pIdx);
    }
};








} // namespace zbs
#endif // ZZClientInfo_H
