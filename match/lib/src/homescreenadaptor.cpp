/*
 * automatically generated with the command line :
 * /usr/bin/m-servicefwgen -a com.meego.core.HomeScreen
 *
 * /usr/bin/m-servicefwgen is Copyright (C) 2015 The Qt Company Ltd.
 *
 * This is an auto-generated file.
 * Do not edit! All changes made to it will be lost.
 */

#include "homescreenadaptor.h"
#include <QtCore/QMetaObject>
#include <QtCore/QByteArray>
#include <QtCore/QList>
#include <QtCore/QMap>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVariant>

/*
 * Implementation of adaptor class HomeScreenAdaptor
 */

HomeScreenAdaptor::HomeScreenAdaptor(QObject *parent)
    : QDBusAbstractAdaptor(parent)
{
    // constructor
    setAutoRelaySignals(true);
}

HomeScreenAdaptor::~HomeScreenAdaptor()
{
    // destructor
}

void HomeScreenAdaptor::showLauncher(const QString &desktopFileEntry)
{
    // handle method call com.meego.core.HomeScreen.showLauncher
    QMetaObject::invokeMethod(parent(), "showLauncher", Q_ARG(QString, desktopFileEntry));
}

