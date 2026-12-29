TEMPLATE = app

DEVELOPMENT_BASE = /home/gerard/Development
TOOLSET_ROOT = /home/gerard/Development/zbasetools
TOOLSET_BASE = $$TOOLSET_ROOT/zbase
TOOLSET_INCLUDE = /home/gerard/Development/zbasetools/include
TOOLSET_CONFIG = /home/gerard/Development/zbasetools/config

TOOLSET_NET = /home/gerard/Development/zbasetools/znet

QT += core gui xml
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = zdaemon
CONFIG += console

greaterThan(QT_MAJOR_VERSION,5): QT += core5compat

CONFIG += c++17

include ($${TOOLSET_ROOT}/common/zbasecommon.pri)


# QMAKE_CXXFLAGS += -fpermissive

#
# Warning :
# 1- do not confuse -lcrypto and -lcrypt both libraries are necessary
# 2- lcrypt must be the last in library list
#

QMAKE_CXXFLAGS+= -std=c++17 -Wall -pthread

#if not using ldap-lssl
QMAKE_LFLAGS +=  -std=c++17 -lpthread
#if using ldap
QMAKE_LFLAGS +=  -lldap
#if using lssl
QMAKE_LFLAGS +=   -lssl
#in any cases
QMAKE_LFLAGS += -lcrypto -lcrypt

LIBS += -ldl -static-libstdc++ -lzbase -lznet
#LIBS += /home/gerard/Development/zbasesystem/libzbs_debug/libzbasesystem.a
#LIBS += /home/gerard/Development/openssl-1.0.2d/libssl.a
#LIBS += /home/gerard/Development/openssl-1.0.2d/libcrypto.a
#LIBS += /usr/local/ssl/lib/libssl.a
#LIBS += /usr/local/ssl/lib/libcrypto.a




#INCLUDEPATH += /usr/include/x86_64-linux-gnu
INCLUDEPATH += /usr/include
INCLUDEPATH +=  /usr/include/libxml2
INCLUDEPATH +=  $$(HOME)/$$TOOLSET_ROOT/include   \
                $$(HOME)/$$TOOLSET_CONTENT        \
                $$(HOME)/$$TOOLSET_INCLUDE/zbase  \
                $$(HOME)/$$TOOLSET_INCLUDE/znet   \
               $$(HOME)/$$TOOLSET_ROOT           \
               $$(HOME)/$$TOOLSET_BASE           \
               $$(HOME)/$$DEVELOPMENT_ROOT

message($$DEVELOPMENT_BASE)

message($$TOOLSET_ROOT)

message($$TOOLSET_BASE)

message($$INCLUDEPATH)

HEADERS += \
     $$(HOME)/$$TOOLSET_ROOT/config/zconfig_general.h   \
    $$(HOME)/$$TOOLSET_ROOT/config/zconfig_network.h   \
    ../zbasenet/authid.h \
    ../zbasenet/zauthorizations.h \
    ../zbasenet/zclientinfo.h \
    ../zbasenet/zcmdapplication.h \
    ../zbasenet/zconsoleclient.h \
    ../zbasenet/zmainserver.h \
    ../zbasenet/znetparameters.h \
    ../zbasenet/ztypenet.h \
    zserverpoll.h      \
    zconfig.h

message($$HEADERS)

SOURCES +=  main.cpp \
    ../zbasenet/authid.cpp \
    ../zbasenet/zauthorizations.cpp \
    ../zbasenet/zclientinfo.cpp \
    ../zbasenet/zcmdapplication.cpp \
    ../zbasenet/zconsoleclient.cpp \
    ../zbasenet/zmainserver.cpp \
    ../zbasenet/znetparameters.cpp \
    ../zbasenet/zserverepollabstract.cpp



HEADERS_OLD += \
     $$(HOME)/$$TOOLSET_ROOT/config/zconfig_general.h   \
    $$(HOME)/$$TOOLSET_ROOT/config/zconfig_network.h   \
    $$(HOME)/$$TOOLSET_NET/zserverpoll.h      \
    $$(HOME)/$$TOOLSET_NET/zrpc/zrpc.h                 \
    $$(HOME)/$$TOOLSET_NET/zsocket.h          \
    $$(HOME)/$$TOOLSET_NET/znetcommon.h                \
\
    $$(HOME)/$$TOOLSET_NET/zsslfunctions.h    \
    $$(HOME)/$$TOOLSET_NET/zsslserversocket.h \
    $$(HOME)/$$TOOLSET_NET/zsslclientsocket.h \
    $$(HOME)/$$TOOLSET_NET/zsslbase.h         \
    $$(HOME)/$$TOOLSET_NET/zserversocket.h    \
    $$(HOME)/$$TOOLSET_NET/zclientsocket.h    \
    $$(HOME)/$$TOOLSET_NET/zserverepoll.h       \
    zconfig.h

SOURCES_OLD +=  \
#    $$(HOME)/$$TOOLSET_ROOT/zbase/ztoolset/zerror.cpp \
    $$(HOME)/$$TOOLSET_NET/zrpc/zrpc.cpp \
    $$(HOME)/$$TOOLSET_NET/zserverepoll.cpp \
    $$(HOME)/$$TOOLSET_NET/zsocket.cpp \
    $$(HOME)/$$TOOLSET_NET/znetcommon.cpp \
    $$(HOME)/$$TOOLSET_NET/zsslfunctions.cpp \
    $$(HOME)/$$TOOLSET_NET/zsslserversocket.cpp \
    $$(HOME)/$$TOOLSET_NET/zsslclientsocket.cpp \
    $$(HOME)/$$TOOLSET_NET/zsslbase.cpp \
    $$(HOME)/$$TOOLSET_NET/zserversocket.cpp \
    $$(HOME)/$$TOOLSET_NET/zclientsocket.cpp \
    $$(HOME)/$$TOOLSET_NET/zserverepoll.cpp \
    main.cpp

