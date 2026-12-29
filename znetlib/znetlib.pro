#QT += core xml
#greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

QT += core
QT -= gui

TEMPLATE += lib
CONFIG += c++17 shared dll

#CONFIG += USE_SMTP

#CONFIG += USE_LDAP

TARGET = libznet.so
DEFINES += ZNET_LIBRARY

# mandatory : define home directory, where Development directory can be found

unix: HOME = /home/gerard

# pre-processor symbols to position here
DEFINES += __USE_NET__
DEFINES += __USE_SSL__
DEFINES += __ZNETVERBOSE__

#------------Private to zbase libraries build and install-----------
#
DEVELOPMENT_BASE = $${HOME}/Development
TOOLSET_ROOT = $$DEVELOPMENT_BASE/zbasetools

#---------Necessary environment for post-build python procedure--------------
MODULE = znet
INSTALL_ACTION = CLEANCOPY
PYTHON_PROC = $$TOOLSET_ROOT/common/postlinkcopy.py
BUILD_ROOT = $${TOOLSET_ROOT}/znet

# zbase common definitions
include ($$TOOLSET_ROOT/common/zbasecommon.pri)

#---------------------------------------------------------------------


# QMAKE_CXXFLAGS += -fpermissive

#
# Warning :
# 1- do not confuse -lcrypto and -lcrypt both libraries are necessary
# 2- lcrypt must be the last in library list
#

#QMAKE_CXXFLAGS+= -std=c++17 -Wall -fno-implicit-templates -pthread
QMAKE_CXXFLAGS += -std=c++17 -Wall  -pthread -fPIC # -fpic for shared libraries
QMAKE_CXXFLAGS += -DPURIFY
#if not using ldap-lssl
QMAKE_LFLAGS +=  -shared -lpthread
#if using ldap AND dynamic linkage
#QMAKE_LFLAGS +=  -lldap

#base libs dynamic
LIBS += -ldl  -lstdc++

#LIBS +=/home/gerard/Development/zbasesystem/build-zbasesystemlib-Debug/libzbasesystem.a

#           +---------------------+
#           !  shared libraries   !
#           +---------------------+

#---------static linkage (comment out if dynamic link)-----------------
#path for static libraries to link : /usr/lib/x86_64-linux-gnu/
#QMAKE_LFLAGS += -L/usr/lib/
#QMAKE_LFLAGS +=  -L/usr/lib/x86_64-linux-gnu/


# if using ldap

#libldap static
#unix:LIBS += /usr/lib/x86_64-linux-gnu/libldap.a
#libldap dynamic
USE_LDAP {
unix:LIBS += -lldap
}
# if using libxml++  (version 2.6)
#LIBS +=/usr/lib/libxml++-2.6.a

# if using libxml2
#for libxml2 static
#LIBS +=/usr/local/lib/libxml2.a
#unix:LIBS += -L/usr/lib/x86_64-linux-gnu/ -llibxml2.a
#unix:LIBS += /usr/lib/x86_64-linux-gnu/libxml2.a

#for libxml2 dynamic
unix:LIBS +=  -lxml2


#for icu static
#LIBS += -L$$ICU_BASE/lib
#LIBS += $$ICU_BASE/lib/libicuuc.a
#LIBS += $$ICU_BASE/lib/libicudata.a
#LIBS += $$ICU_BASE/lib/libicui18n.a
#LIBS += $$ICU_BASE/lib/libicuio.a
#LIBS += $$ICU_BASE/lib/libicutu.a
#LIBS += $$ICU_BASE/lib/libicutest.a

#for icu dynamic
#LIBS+= -Wl,-Bdynamic -L/usr/lib/x86_64-linux-gnu -licuuc -licudata -licui18n -licuio -licutu -licutest
LIBS+= -licuuc -licudata -licui18n -licuio -licutu -licutest


#LIBS += /usr/lib/libicuuc.so
#LIBS += /usr/lib/libicui18n.so
#LIBS += /usr/lib/libicuio.so
#LIBS += /usr/lib/libicutu.so
#LIBS += /usr/lib/libicutest.so

#for ssl and cryto static
#LIBS += /usr/lib/x86_64-linux-gnu/libssl.a
#LIBS += /usr/lib/x86_64-linux-gnu/libcrypto.a


LIBS += -L$${LIBRARY_REPOSITORY}  -lzbase

#for ssl and crypto dynamic
LIBS += -lssl
LIBS += -lcrypto -lcrypt

#------------end static linkage ------------------

#-----------dynamic linkage ----------------------------

#if using lssl
# QMAKE_LFLAGS +=   -lssl
# LIBS += -ldl -lstdc++
#QMAKE_LFLAGS += -lxml2
#in any cases and should remain after lssl
#QMAKE_LFLAGS += -lcrypto -lcrypt

INCLUDEPATH += /usr/include

INCLUDEPATH += \
                $$TOOLSET_ROOT \
                $$TOOLSET_BASE \
                $$TOOLSET_INCLUDE \
                $$TOOLSET_INC_ZBASE  \
                $$TOOLSET_NET
#/usr/include/c++/8 \
#                /usr/lib/x86_64-linux-gnu/glib-2.0/include \
 #               $$ICU_BASE/usr/include \
#                /usr/include \
#                /usr/include/openssl \
#                /home/gerard/Development/usr/include \
#                /usr/local/include/c++/8.2.0 \
#                /usr/local/include \
#                /usr/include/c++ \
#                /usr/include/c++/7 \
#                /usr/include/glib-2.0 \
#if using ICU
#INCLUDEPATH +=  $$ICU_SRC \
#                $$ICU_SRCi18n

# if using libxml2
INCLUDEPATH +=  /usr/include/libxml2
                $$(TOOLSET_ROOT)
                $$(HOME)/$$(TOOLSET_ROOT)/zcontent

# if using libxml++ (version 2.6)  : uncomment
#-----------------------------------
#INCLUDEPATH +=  /usr/include/libxml++-2.6 \
#                /usr/include/libxml++-2.6/libxml++ \
#                /usr/lib/libxml++-2.6/include \
#                /usr/include/glibmm-2.4 \
#                /usr/lib/x86_64-linux-gnu/glibmm-2.4/include

HEADERS += $$(HOME)/$$(TOOLSET_ROOT)/zconfig_general.h \
    ../../config/zconfig_network.h  \
    ../../config/zgeneralparameters.h \
    ../../config/znetparameters.h \
    ../zbasenet/authid.h \
    ../zbasenet/zauthorizations.h \
    ../zbasenet/zclientinfo.h \
    ../zbasenet/zcmdapplication.h \
    ../zbasenet/zconsoleclient.h \
    ../zbasenet/zconsolecommand.h   \
    ../zbasenet/zconsoleepoll.h     \
    ../zbasenet/zhost.h             \
#    ../zbasenet/znetparameters.h \
    ../zbasenet/znetserver.h        \
    ../zbasenet/zpresence.h         \
    ../zbasenet/ztypenet.h \
    ../zconfig_network.h            \
    ../zbasenet/znetcommon.h        \
    ../zbasenet/znetexception.h     \
    ../zmail/zmailabstract.h        \
    ../zrpc/zrpc.h                  \
    ../zbasenet/zsocket.h           \
    ../zbasenet/zbasesocket.h       \
    ../zbasenet/zclientsocket.h     \
    ../zbasenet/znetauthenticate.h  \
    ../zbasenet/znetpms.h           \
    ../zbasenet/zserversocket.h     \
    ../zbasenet/zserverepoll.h      \
    ../zbasenet/zserverepollabstract.h \
\
    ../zmail/zmailabstract.h          \
    ../zmail/zmailcommon.h





SOURCES +=    ../zrpc/zrpc.cpp          \
    ../../config/zgeneralparameters.cpp \
    ../../config/znetparameters.cpp \
    ../zbasenet/authid.cpp \
    ../zbasenet/zauthorizations.cpp \
    ../zbasenet/zclientinfo.cpp \
    ../zbasenet/zcmdapplication.cpp \
    ../zbasenet/zconsoleclient.cpp \
    ../zbasenet/zconsolecommand.cpp     \
    ../zbasenet/zconsoleepoll.cpp       \
    ../zbasenet/zhost.cpp               \
#    ../zbasenet/znetparameters.cpp \
    ../zbasenet/znetserver.cpp          \
    ../zbasenet/zpresence.cpp           \
    ../zbasenet/zserverepollabstract.cpp \
    ../zbasenet/zsocket.cpp             \
    ../zbasenet/znetcommon.cpp          \
    ../zbasenet/zclientsocket.cpp       \
    ../zbasenet/znetexception.cpp       \
    ../zbasenet/zbasesocket.cpp         \
    ../zbasenet/znetauthenticate.cpp    \
    ../zbasenet/znetpms.cpp             \
    ../zbasenet/zserverepoll.cpp        \
    ../zbasenet/zserversocket.cpp       \
    ../zbasenet/zsslabstract.cpp \
    \
    ../zmail/zmailabstract.cpp          \
    ../zmail/zmailcommon.cpp


HEADERS_OLD += $$(HOME)/$$(TOOLSET_ROOT)/zconfig_general.h \
    ../../config/zconfig_network.h  \
    ../zbasenet/zconsolecommand.h   \
    ../zbasenet/zconsoleepoll.h     \
#    ../zbasenet/zconsole.h          \
#    ../zbasenet/zserverselectabstract.h \
#    ../zbasenet/zsslconsole.h       \
    ../zbasenet/zhost.h             \
    ../zbasenet/znetserver.h        \
    ../zbasenet/zpresence.h         \
#    ../zbasenet/zsslserverselectabstract.h \
#    ../zbasenet/zsslserverepoll.h \
    ../zconfig_network.h            \
    ../zbasenet/znetcommon.h        \
    ../zbasenet/znetexception.h     \
    ../zmail/zmailabstract.h        \
    ../zrpc/zrpc.h                  \
    ../zbasenet/zsocket.h           \
    ../zbasenet/zbasesocket.h       \
    ../zbasenet/zclientsocket.h     \
    ../zbasenet/znetauthenticate.h  \
    ../zbasenet/znetpms.h           \
##    ../zbasenet/zserverselect.h     \
##    ../zbasenet/zserverselectabstract.h \
    ../zbasenet/zserversocket.h     \
    ../zbasenet/zsocketselect.h     \
    ../zbasenet/zserverepoll.h      \
    ../zbasenet/zserverepollabstract.h \
#    ../zbasenet/zsslclientsocket.h  \
#    ../zbasenet/zsslabstract.h      \
#    ../zbasenet/zsslexception.h     \
#    ../zbasenet/zsslfunctions.h     \
##    ../zbasenet/zsslserverselect.h  \
#    ../zbasenet/zsslserversocket.h  \
#    ../zbasenet/zsslsocketselect.h  \
\
    ../zmail/zmailabstract.h          \
    ../zmail/zmailcommon.h



SOURCES_OLD +=    ../zrpc/zrpc.cpp \
#    $$TOOLSET_NET/zbasenet/zserver.cpp \
    ../zbasenet/zconsolecommand.cpp     \
    ../zbasenet/zconsoleepoll.cpp            \
#    ../zbasenet/zsslconsole.cpp         \
    ../zbasenet/zhost.cpp               \
    ../zbasenet/znetserver.cpp          \
    ../zbasenet/zpresence.cpp           \
    ../zbasenet/zsocket.cpp             \
    ../zbasenet/znetcommon.cpp          \
    ../zbasenet/zclientsocket.cpp       \
    ../zbasenet/znetexception.cpp       \
    ../zbasenet/zbasesocket.cpp         \
    ../zbasenet/znetauthenticate.cpp    \
    ../zbasenet/znetpms.cpp             \
#    ../zbasenet/zserverselectbase.cpp   \
#    ../zbasenet/zserverselect.cpp       \
    ../zbasenet/zserverepoll.cpp        \
    ../zbasenet/zserversocket.cpp       \
    ../zbasenet/zsocketselect.cpp       \
    \
#    ../zbasenet/zsslclientsocket.cpp    \
#    ../zbasenet/zsslabstract.cpp        \
#    ../zbasenet/zsslfunctions.cpp       \
#    ../zbasenet/zsslexception.cpp       \
##    ../zbasenet/zsslserverselect.cpp    \
#    ../zbasenet/zsslserverepoll.cpp \
#    ../zbasenet/zsslserversocket.cpp    \
#    ../zbasenet/zsslsocketselect.cpp    \
    \
    ../zmail/zmailabstract.cpp          \
    ../zmail/zmailcommon.cpp


USE_SMTP {
    HEADERS += ../zmail/zsmtp.h

    SOURCES += ../zmail/zsmtp.cpp
}


#SUBDIRS += \
#    ../zbaselib_test/zbselib_test.pro

DISTFILES += \
    $$TOOLSET_ROOT/common/postlinkcopy.py \
    $$TOOLSET_ROOT/common/zbasecommon.pri

# need to resolve local files path : QMake runs in a different directory and needs absolute paths
HEADERS2PY=""
for(wH , HEADERS) : HEADERS2PY += $$absolute_path($${wH})

message(PROFILE Building library <$$TARGET> module <$$MODULE> for installing within <$$LIBRARY_REPOSITORY> from <$$DESTDIR>)

wLaunch="$${PYTHON} "$$quote($${PYTHON_PROC})
wLaunch+=" "
wLaunch+=$$INSTALL_ACTION
wLaunch+=" "
wLaunch+=$$quote($${MODULE})
wLaunch+=" "
wLaunch+="'$$quote($${BUILD_ROOT})'"
wLaunch+=" "
wLaunch+="'$$quote($${TOOLSET_INCLUDE})'"
wLaunch+=" "
wLaunch+="'$$quote($${HEADERS2PY})'"
wLaunch+=" "
wLaunch+="'$$quote($${LIBRARY_REPOSITORY})'"
wLaunch+=" "
#wLaunch+="'$$quote(lib$${TARGET}.so)'"
wLaunch+="'$$quote($${TARGET})'"

QMAKE_POST_LINK +="$$wLaunch"
#system($$wLaunch)

