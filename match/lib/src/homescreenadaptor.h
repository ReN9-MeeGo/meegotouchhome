/*
 * automatically generated with the command line :
 * /usr/bin/m-servicefwgen -a com.meego.core.HomeScreen
 *
 * /usr/bin/m-servicefwgen is Copyright (C) 2015 The Qt Company Ltd.
 *
 * This is an auto-generated file.
 * This file may have been hand-edited. Look for HAND-EDIT comments
 * before re-generating it.
 */

#ifndef HOMESCREENADAPTOR_H_1798127962
#define HOMESCREENADAPTOR_H_1798127962

#include <QtCore/QObject>
#include <QtDBus/QtDBus>
class QByteArray;
template<class T> class QList;
template<class Key, class Value> class QMap;
class QString;
class QStringList;
class QVariant;

/*
 * Adaptor class for interface com.meego.core.HomeScreen
 */
class HomeScreenAdaptor: public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.meego.core.HomeScreen")
    Q_CLASSINFO("D-Bus Introspection", ""
"  <interface name=\"com.meego.core.HomeScreen\">\n"
"    <method name=\"showLauncher\">\n"
"      <arg direction=\"in\" type=\"s\" name=\"desktopFileEntry\"/>\n"
"    </method>\n"
"  </interface>\n"
        "")
public:
    HomeScreenAdaptor(QObject *parent);
    virtual ~HomeScreenAdaptor();

public: // PROPERTIES
public Q_SLOTS: // METHODS
    void showLauncher(const QString &desktopFileEntry);
Q_SIGNALS: // SIGNALS
};

#endif
