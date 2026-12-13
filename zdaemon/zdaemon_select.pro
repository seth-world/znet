unix:DEVELOPMENT_BASE = /home/gerard/Development
unix:TOOLSET_BASE = /home/gerard/Development/zbasesystem
unix:OPENSSL_BASE="/home/gerard/Development/openssl"
unix:OPENSSL_LIBPATH="/home/gerard/Development/openssl/lib"
unix:OPENSSL_INCLUDEPATH="/home/gerard/Development/openssl/include"

win32:ZBASESYSTEM_BASE = D:\Development\zbasesystem
win32:DEVELOPMENT_BASE = D:\Development
win32:OPENSSL_BASE=$$DEVELOPEMENT_BASE\openssl
win32:OPENSSL_LIBPATH=$$OPENSSL_BASE\lib


QT += core gui xml
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = zdaemon
CONFIG += console
#CONFIG += staticlib
#CONFIG -= app_bundle

CONFIG += c++14

# QMAKE_CXXFLAGS += -fpermissive

#
# Warning :
# 1- do not confuse -lcrypto and -lcrypt both libraries are necessary
# 2- lcrypt must be the last in library list
#

QMAKE_CXXFLAGS+= -std=c++14 -Wall -pthread

#if not using ldap-lssl
QMAKE_LFLAGS +=  -std=c++14 -lpthread
#if using ldap
QMAKE_LFLAGS +=  -lldap
#if using lssl
QMAKE_LFLAGS +=   -lssl
#in any cases
QMAKE_LFLAGS += -lcrypto -lcrypt

LIBS += -ldl -static-libstdc++
LIBS += /home/gerard/Development/zbasesystem/libzbs_debug/libzbasesystem.a
#LIBS += /home/gerard/Development/openssl-1.0.2d/libssl.a
#LIBS += /home/gerard/Development/openssl-1.0.2d/libcrypto.a
#LIBS += /usr/local/ssl/lib/libssl.a
#LIBS += /usr/local/ssl/lib/libcrypto.a



#TEMPLATE = lib
TEMPLATE = app

#INCLUDEPATH +=  /usr/local/include      /home/gerard/Development/zbasesystem
INCLUDEPATH +=  /usr/local/include \
                /usr/include/libxml++-2.6 \
                /usr/include/glibmm-2.4 \
                /usr/lib/x86_64-linux-gnu/glibmm-2.4/include \
                /usr/include/glib-2.0 \
                /usr/lib/x86_64-linux-gnu/glib-2.0/include \
#                /usr/include/x86_64-linux-gnu/sys \
                $$TOOLSET_BASE  \
                $$DEVELOPMENT_BASE

HEADERS += \
    zconfig.h \
    ../ztoolset/zarray.h \
    ../ztoolset/ztoolset_common.h \
    ../ztoolset/zerror.h \
    ../zthread/zthread.h \
    ../zrandomfile/zrandomfiletypes.h \
    ../zrandomfile/zrandomfile.h \
    ../ztoolset/zexceptionmin.h \
    ../ztoolset/ztemplatestring.h \
    ../ztoolset/zbasedatatypes.h \
    ../zindexedfile/zifgeneric.h \
    ../zindexedfile/zmasterfile.h \
    ../zindexedfile/zindexfile.h \
    ../zindexedfile/zindextype.h \
    ../zrandomfile/zrandomfile_doc.h \
    ../zindexedfile/zmasterfile_doc.h \
    ../zindexedfile/zindexfile_doc.h \
    ../ztoolset/ztoolset_doc.h \
    ../zindexedfile/zkey.h \
    ../zindexedfile/zmasterfile_quickstart_doc.h \
    ../zindexedfile/zicm_todo_test.h \
    ../zindexedfile/zicmmain_doc.h \
    ../zindexedfile/zjournal.h \
    ../zxml/qxmlutilities.h \
    ../zrandomfile/zrfcollection.h \
    ../zrandomfile/zrandomfile_quickstart_doc.h \
    ../zindexedfile/zindexcollection.h \
    ../zrandomfile/zsearchargument.h \
    ../zindexedfile/zjournal_doc.h \
    ../ztoolset/zdatabuffer.h \
    ../ztoolset/zdate.h \
    ../ztoolset/uristring.h \
    ../ztoolset/ztime.h \
    ../ztoolset/checksum.h \
    ../zremote/zrpc/zrpc.h \
    ../ztoolset/zstrings.h \
    ../zremote/zserver.h \
    ../zremote/zbasenet/zsocket.h \
    ../zremote/znetcommon.h \
    ../zremote/zconfig_network.h \
    ../zconfig_general.h \
    ../zremote/zbasenet/zsslfunctions.h \
    ../zremote/zbasenet/zsslclientsocket.h \
    ../zremote/zbasenet/zsslbase.h \
    ../zremote/zbasenet/zclientsocket.h \
    ../zremote/zbasenet/zserverselect.h \
    ../zremote/zbasenet/zsslserverselect.h \
    ../zio/zdir.h \
    ../ztoolset/exceptionstring.h \
    ../zrandomfile/zrfconfig.h \
    ../zindexedfile/zmfconfig.h \
#    ../zthread/zmutex.h \
#    ../zthread/zmutex_pthread.h \
#    ../zthread/zmutex_std.h \
    ../zthread/zmutex.h \
    ../ztoolset/ztimer.h \
    ../ztoolset/zfunctions.h \
    ../ztoolset/cescapedstring.h \
    ../zthread/zthreadexithandler.h \
    ../zthread/zarglist.h \
    ../zremote/zbasenet/zsslserversocket.h \
    ../zremote/zbasenet/zsslsocketselect.h \
    ../zremote/zbasenet/zserverselectbase.h \
    ../zremote/zbasenet/zsocketselect.h \
    ../zremote/zbasenet/zserversocket.h \
    ../zremote/zbasenet/zauthenticate.h \
    ../ztoolset/znetexception.h \
    ../zremote/zbasenet/zconsole.h \
    ../zremote/zbasenet/znetpms.h \
    ../zremote/zbasenet/zconsolecommand.h \
    ../zremote/zbasenet/zsslconsole.h \
    ../ztoolset/zlimit.h \
    ../zio/dirent_win.h \
    ../ztoolset/ztypes.h \
    ../ztoolset/zuser.h \
    ../ztoolset/zmodulestack.h

SOURCES += main.cpp \
    ../ztoolset/zfunctions.cpp \
    ../ztoolset/zbasedatatypes.cpp \
    ../zrandomfile/zrandomfile.cpp \
    ../ztoolset/zexceptionmin.cpp \
    ../zindexedfile/zmasterfile.cpp \
    ../zindexedfile/zindexfile.cpp \
    ../zindexedfile/zindextype.cpp \
    ../zindexedfile/zkey.cpp \
    ../zindexedfile/zjournal.cpp \
    ../zxml/qxmlutilities.cpp \
    ../zrandomfile/zrfcollection.cpp \
    ../zindexedfile/zindexcollection.cpp \
    ../zrandomfile/zsearchargument.cpp \
    ../zthread/zthread.cpp \
    ../ztoolset/zdatabuffer.cpp \
    ../ztoolset/zdate.cpp \
    ../ztoolset/uristring.cpp \
    ../ztoolset/ztemplatestring.cpp \
    ../ztoolset/ztime.cpp \
    ../ztoolset/checksum.cpp \
    ../zremote/zrpc/zrpc.cpp \
    ../ztoolset/zstrings.cpp \
    ../zremote/zserver.cpp \
    ../zremote/zbasenet/zsocket.cpp \
    ../zremote/znetcommon.cpp \
    ../ztoolset/zerror.cpp \
    ../zremote/zbasenet/zsslfunctions.cpp \
    ../zremote/zbasenet/zsslclientsocket.cpp \
    ../zremote/zbasenet/zsslbase.cpp \
    ../zremote/zbasenet/zclientsocket.cpp \
    ../zremote/zbasenet/zserverselect.cpp \
    ../zremote/zbasenet/zsslserverselect.cpp \
    ../zio/zdir.cpp \
    ../ztoolset/exceptionstring.cpp \
    ../zthread/zmutex.cpp \
    ../ztoolset/ztimer.cpp \
    ../ztoolset/cescapedstring.cpp \
    ../zthread/zthreadexithandler.cpp \
    ../zremote/zbasenet/zsslserversocket.cpp \
    ../zremote/zbasenet/zsslsocketselect.cpp \
    ../zremote/zbasenet/zserverselectbase.cpp \
    ../zremote/zbasenet/zsocketselect.cpp \
    ../zremote/zbasenet/zserversocket.cpp \
    ../ztoolset/znetexception.cpp \
    ../zremote/zbasenet/zauthenticate.cpp \
    ../zremote/zbasenet/zconsole.cpp \
    ../zremote/zbasenet/znetpms.cpp \
    ../zremote/zbasenet/zconsolecommand.cpp \
    ../ztoolset/ztokenizer.cpp \
    ../zremote/zbasenet/zsslconsole.cpp \
    ../zio/dirent_win.cpp \
    ../ztoolset/ztypes.cpp \
    ../ztoolset/zuser.cpp \
    ../ztoolset/zmodulestack.cpp

