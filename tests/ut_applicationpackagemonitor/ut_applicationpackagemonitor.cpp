/***************************************************************************
**
** Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
** All rights reserved.
** Contact: Nokia Corporation (directui@nokia.com)
**
** This file is part of mhome.
**
** If you have questions regarding the use of this file, please contact
** Nokia at directui@nokia.com.
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License version 2.1 as published by the Free Software Foundation
** and appearing in the file LICENSE.LGPL included in the packaging
** of this file.
**
****************************************************************************/

#include <QtTest/QtTest>
#include <MApplication>
#include "ut_applicationpackagemonitor.h"
#include "applicationpackagemonitor.h"
#include <QtDBus>
#include "extradirwatcher.h"
#include "homefiledatastore_stub.h"

Q_DECLARE_METATYPE(QSharedPointer<MDesktopEntry>)
Q_DECLARE_METATYPE(ApplicationPackageMonitor::PackageState)


static const QString PACKAGE_MANAGER_DBUS_SERVICE = "com.nokia.package_manager";
static const QString PACKAGE_MANAGER_DBUS_PATH = "/com/nokia/package_manager";
static const QString PACKAGE_MANAGER_DBUS_INTERFACE = "com.nokia.package_manager";

static const QString OPERATION_INSTALL = "Install";
static const QString OPERATION_INSTALL_FILE = "InstallFile";
static const QString OPERATION_UNINSTALL = "Uninstall";
static const QString OPERATION_REFRESH = "Refresh";
static const QString OPERATION_UPGRADE = "Upgrade";
static const QString OPERATION_UPGRADE_ALL = "UpgradeAll";

static const QString PACKAGE_STATE_INSTALLED = "installed";
static const QString PACKAGE_STATE_INSTALLABLE = "installable";
static const QString PACKAGE_STATE_BROKEN = "broken";

static const QString INSTALLER_EXTRA = "installer-extra/";

QString QDir::homePath()
{
    return QString("/tmp/ut_applicationpackagemonitor/");
}

// MDesktopEntry stubs
QMap<const MDesktopEntry *, QString> g_desktopEntryFileName;
QMap<QString, QMap<QString, QString> > g_desktopEntryValue;

QStringList addedWatcherPathCalls;

MDesktopEntry::MDesktopEntry(const QString &fileName) :
    d_ptr(NULL)
{
    g_desktopEntryFileName.insert(this, fileName);
}

MDesktopEntry::~MDesktopEntry()
{
    g_desktopEntryFileName.remove(this);
}

QString MDesktopEntry::fileName() const
{
    return g_desktopEntryFileName[this];
}


bool MDesktopEntry::isValid() const
{
    return true;
}

QString MDesktopEntry::value(const QString &group, const QString &key) const
{
    return g_desktopEntryValue.value(g_desktopEntryFileName.value(this)).value(group+"/"+key);
}

QStringList qFileExistingPrefixes;
bool QFile::exists(const QString &filename)
{
    bool fileExists = false;
    foreach (const QString &prefix, qFileExistingPrefixes) {
        fileExists |= filename.startsWith(prefix);
        if (fileExists) {
            break;
        }
    }

    if (!fileExists) {
        FILE *file = fopen(filename.toUtf8().constData(), "r");
        bool fileExists = file != NULL;

        if (fileExists) {
            fclose(file);
        }
    }

    return fileExists;
}


const static QString INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE("/null/dev/applications/installer-extra/test_entry%1.desktop");
const static QString APPLICATIONS_ENTRY_NAME_TEMPLATE("/null/dev/applications/test_entry%1.desktop");
const static QString PACKAGE_NAME_TEMPLATE("package%1");
const static QString PACKAGE_PATH_TEMPLATE("/tmp/package%1.deb");
void Ut_ApplicationPackageMonitor::initializeEntries(int count, const QStringList &states, bool packageRemovable, bool packageHadError)
{
    for (int i = 0; i < count; i++) {
        QString entry = INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(i);
        QString packageName = PACKAGE_NAME_TEMPLATE.arg(i);
        QString packagePath = PACKAGE_PATH_TEMPLATE.arg(i);
        QString removable = packageRemovable ? "true" : "false";

        QMap<QString, QString> value;
        value["X-MeeGo/Package"] = packageName;
        value["X-MeeGo/PackagePath"] = packagePath;
        if (i < states.count()) {
            value["X-MeeGo/PackageState"] = states[i];
        } else {
            value["X-MeeGo/PackageState"] = "installed";
        }
        value["X-MeeGo/PackageRemovable"] = removable;
        if(packageHadError) {
            value["X-MeeGo/PackageHadError"] = "true";
        }
        g_desktopEntryValue[entry] = value;

        m_subject->updatePackageState(QSharedPointer<MDesktopEntry>(new MDesktopEntry(entry)));
    }
}

int pstype;

void Ut_ApplicationPackageMonitor::initTestCase()
{
    qRegisterMetaType<QSharedPointer<MDesktopEntry> >();
    qRegisterMetaType<ApplicationPackageMonitor::PackageState>();

    static int argc = 1;
    static char *app_name = (char *)"./ut_applicationpackagemonitor";
    app = new MApplication(argc, &app_name);
}

void Ut_ApplicationPackageMonitor::cleanupTestCase()
{
    delete app;
}

void Ut_ApplicationPackageMonitor::init()
{
    g_desktopEntryFileName.clear();
    g_desktopEntryValue.clear();
    qFileExistingPrefixes.clear();
    qFileExistingPrefixes.append(QDir::homePath());
    qFileExistingPrefixes.append("/null/dev/applications/");
    m_subject = new ApplicationPackageMonitor();
}

void Ut_ApplicationPackageMonitor::cleanup()
{
    delete m_subject;
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageDataWhenDesktopEntryAdded()
{
    QString entryPath = INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0);
    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(entryPath));
    QString packageName = PACKAGE_NAME_TEMPLATE.arg(0);

    QMap<QString, QString> value;
    value["X-MeeGo/Package"] = packageName;
    value["X-MeeGo/PackageState"] = PACKAGE_STATE_INSTALLED;
    g_desktopEntryValue[entryPath] = value;

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryAdded(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Installed);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChanges_data()
{
    QTest::addColumn<QString>("stateString");
    QTest::addColumn<bool>("hadError");
    QTest::addColumn<ApplicationPackageMonitor::PackageState>("stateEnum");

    QTest::newRow("Broken state") << PACKAGE_STATE_BROKEN << false << ApplicationPackageMonitor::Broken;
    QTest::newRow("Had error state") << PACKAGE_STATE_INSTALLABLE << true << ApplicationPackageMonitor::Broken;
    QTest::newRow("Installed state") << PACKAGE_STATE_INSTALLED << false << ApplicationPackageMonitor::Installed;
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChanges()
{
    QFETCH(QString, stateString);
    QFETCH(bool, hadError);
    QFETCH(ApplicationPackageMonitor::PackageState, stateEnum);

    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryChanged(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    initializeEntries(1, QStringList() << stateString, true, hadError);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));
    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), stateEnum);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChangesDuringInstallation()
{
    // Check when the desktop entry changes during installation in progress
    QString stateString = PACKAGE_STATE_BROKEN;

    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryChanged(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    initializeEntries(1, QStringList() << stateString);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->knownPackages[entry->value(ExtraDirWatcher::DESKTOP_ENTRY_GROUP_MEEGO, ExtraDirWatcher::DESKTOP_ENTRY_KEY_PACKAGE_NAME)].state = ApplicationPackageMonitor::Installing;
    m_subject->updatePackageState(entry);

    // Verify that state is not changed when desktop entry package state changes to broken during installation
    QCOMPARE(signalSpy.count(), 0);

    // Check when the desktop entry changes when installation is not in progress
    signalSpy.clear();
    m_subject->knownPackages[entry->value(ExtraDirWatcher::DESKTOP_ENTRY_GROUP_MEEGO, ExtraDirWatcher::DESKTOP_ENTRY_KEY_PACKAGE_NAME)].state = ApplicationPackageMonitor::Broken;
    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Broken);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChangesToInstalledDuringUninstallation()
{
    // Check when the desktop entry changes during uninstallation in progress
    QString stateString = PACKAGE_STATE_INSTALLED;

    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryChanged(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    initializeEntries(1, QStringList() << stateString);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->knownPackages[entry->value(ExtraDirWatcher::DESKTOP_ENTRY_GROUP_MEEGO, ExtraDirWatcher::DESKTOP_ENTRY_KEY_PACKAGE_NAME)].state = ApplicationPackageMonitor::Uninstalling;
    m_subject->updatePackageState(entry);

    // When package state changes to installed when package was uninstalling, the change should be ignored
    QCOMPARE(signalSpy.count(), 0);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChangesToBrokenDuringUninstallation()
{
    // Check when the desktop entry changes during uninstallation in progress
    QString stateString = PACKAGE_STATE_BROKEN;

    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryChanged(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    initializeEntries(1, QStringList() << stateString);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->knownPackages[entry->value(ExtraDirWatcher::DESKTOP_ENTRY_GROUP_MEEGO, ExtraDirWatcher::DESKTOP_ENTRY_KEY_PACKAGE_NAME)].state = ApplicationPackageMonitor::Uninstalling;
    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 0);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackageStateWhenDesktopEntryChangesToInstallableDuringInstallation()
{
    // Check when the desktop entry changes during installation in progress
    QString stateString = PACKAGE_STATE_INSTALLABLE;

    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryChanged(QSharedPointer<MDesktopEntry>)), m_subject, SLOT(updatePackageState(QSharedPointer<MDesktopEntry>))));
    initializeEntries(1, QStringList() << stateString);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->knownPackages[entry->value(ExtraDirWatcher::DESKTOP_ENTRY_GROUP_MEEGO, ExtraDirWatcher::DESKTOP_ENTRY_KEY_PACKAGE_NAME)].state = ApplicationPackageMonitor::Installing;
    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 0);
}

void Ut_ApplicationPackageMonitor::testUpdatingPackagePathWhenPathIsRemoved()
{
    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED, true, false);
    g_desktopEntryValue[entry->fileName()].remove("X-MeeGo/PackagePath");
    m_subject->updatePackageState(entry);

    QCOMPARE(m_subject->knownPackages[PACKAGE_NAME_TEMPLATE.arg(0)].packagePath.isEmpty(), false);
}

void Ut_ApplicationPackageMonitor::testRemovingPackageDataWhenDesktopEntryIsRemoved_data()
{
    QTest::addColumn<bool>("uninstalling");
    QTest::addColumn<bool>("knownPackage");

    QTest::newRow("Not uninstalling") << false << false;
    QTest::newRow("Uninstalling") << true << true;
}

void Ut_ApplicationPackageMonitor::testRemovingPackageDataWhenDesktopEntryIsRemoved()
{
    QFETCH(bool, uninstalling);
    QFETCH(bool, knownPackage);

    QSignalSpy signalSpy(m_subject, SIGNAL(installExtraEntryRemoved(QString)));
    initializeEntries(1, QStringList() << "installed");
    QString entryPath = INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0);

    if (uninstalling) {
        m_subject->packageOperationStarted(OPERATION_UNINSTALL, PACKAGE_NAME_TEMPLATE.arg(0), "");
    }

    QVERIFY(disconnect(m_subject->extraDirWatcher.data(), SIGNAL(desktopEntryRemoved(QString)), m_subject, SLOT(packageRemoved(QString))));
    m_subject->packageRemoved(entryPath);

    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).toString(), QString(entryPath));

    QCOMPARE(m_subject->knownPackages.contains(PACKAGE_NAME_TEMPLATE.arg(0)), knownPackage);
}

void Ut_ApplicationPackageMonitor::testDownloadProgressSignal_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
    QTest::newRow("Upgrading") << QString(OPERATION_UPGRADE);
    QTest::newRow("Upgrading all") << QString(OPERATION_UPGRADE_ALL);
}

void Ut_ApplicationPackageMonitor::testDownloadProgressSignal()
{
    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "download_progress",
                    m_subject, SLOT(packageDownloadProgress(const QString&, const QString&, const QString&, int, int))));

    QFETCH(QString, operation);

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLABLE, false);

    QSignalSpy stateSignalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));
    QSignalSpy downloadSignalSpy(m_subject, SIGNAL(downloadProgressUpdated(QString, int, int)));

    if (operation == OPERATION_INSTALL_FILE) {
        m_subject->packageDownloadProgress(operation, PACKAGE_PATH_TEMPLATE.arg(0), "", 20, 100);
        m_subject->packageDownloadProgress(operation, PACKAGE_PATH_TEMPLATE.arg(0), "", 50, 100);
    } else {
        m_subject->packageDownloadProgress(operation, PACKAGE_NAME_TEMPLATE.arg(0), "", 20, 100);
        m_subject->packageDownloadProgress(operation, PACKAGE_NAME_TEMPLATE.arg(0), "", 50, 100);
    }

    // Only one packageStateUpdated signal should have been emitted
    QCOMPARE(stateSignalSpy.count(), 1);
    QCOMPARE(stateSignalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(stateSignalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(stateSignalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Downloading);

    // Number of download progress update signals should match the number of messages received from the package manager
    QCOMPARE(downloadSignalSpy.count(), 2);

    QCOMPARE(downloadSignalSpy.at(0).at(0).toString(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(downloadSignalSpy.at(0).at(1).toInt(), 20);
    QCOMPARE(downloadSignalSpy.at(0).at(2).toInt(), 100);

    QCOMPARE(downloadSignalSpy.at(1).at(0).toString(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(downloadSignalSpy.at(1).at(1).toInt(), 50);
    QCOMPARE(downloadSignalSpy.at(1).at(2).toInt(), 100);
}

void Ut_ApplicationPackageMonitor::testOperationProgressSignal_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
    QTest::newRow("Upgrading") << QString(OPERATION_UPGRADE);
    QTest::newRow("Upgrading all") << QString(OPERATION_UPGRADE_ALL);
}

void Ut_ApplicationPackageMonitor::testOperationProgressSignal()
{
    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "operation_progress",
                    m_subject, SLOT(packageOperationProgress(const QString&, const QString &, const QString&, int))));

    QFETCH(QString, operation);

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLABLE, true);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    // Update the progress thrice
    if (operation == OPERATION_INSTALL_FILE) {
        m_subject->packageOperationProgress(operation, PACKAGE_PATH_TEMPLATE.arg(0), "", 10);
        m_subject->packageOperationProgress(operation, PACKAGE_PATH_TEMPLATE.arg(0), "", 30);
        m_subject->packageOperationProgress(operation, PACKAGE_PATH_TEMPLATE.arg(0), "", 60);
    } else {
        m_subject->packageOperationProgress(operation, PACKAGE_NAME_TEMPLATE.arg(0), "", 10);
        m_subject->packageOperationProgress(operation, PACKAGE_NAME_TEMPLATE.arg(0), "", 30);
        m_subject->packageOperationProgress(operation, PACKAGE_NAME_TEMPLATE.arg(0), "", 60);
    }

    // Only one packageStateUpdated signal should have been emitted
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Installing);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignal_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignal()
{
    QFETCH(QString, operation);

    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "operation_complete",
                    m_subject, SLOT(packageOperationComplete(const QString&, const QString&, const QString&, const QString&, bool))));

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->packageOperationComplete(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "", "", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Installed);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndPackageBroken_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndPackageBroken()
{
    QFETCH(QString, operation);

    initializeEntries(1, QStringList() << PACKAGE_STATE_BROKEN);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->packageOperationComplete(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "", "BAR_ERROR", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Broken);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndPackageNotBroken_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndPackageNotBroken()
{
    QFETCH(QString, operation);

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    // Check when error is empty
    m_subject->packageOperationComplete(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "", "", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Installed);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);

    // Check when there is error
    signalSpy.clear();
    m_subject->packageOperationComplete(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "", "BAR_ERROR", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Installed);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndDesktopFileRemoved_data()
{
    QTest::addColumn<QString>("operation");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL);
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE);
}

void Ut_ApplicationPackageMonitor::testInstallSuccessSignalWithErrorAndDesktopFileRemoved()
{
    QFETCH(QString, operation);

    initializeEntries(1, QStringList() << PACKAGE_STATE_BROKEN);
    qFileExistingPrefixes.removeAll("/null/dev/applications/");

    QSignalSpy updatedSignalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));
    QSignalSpy removedSignalSpy(m_subject, SIGNAL(installExtraEntryRemoved(QString)));

    m_subject->packageOperationComplete(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "", "BAR_ERROR", false);
    QCOMPARE(updatedSignalSpy.count(), 0);
    QCOMPARE(removedSignalSpy.count(), 1);
    QCOMPARE(removedSignalSpy.at(0).at(0).toString(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(m_subject->knownPackages.contains(PACKAGE_NAME_TEMPLATE.arg(0)), false);
}

void Ut_ApplicationPackageMonitor::testOperationStartedSignal_data()
{
    QTest::addColumn<QString>("operation");
    QTest::addColumn<int>("signalCount");
    QTest::addColumn<ApplicationPackageMonitor::PackageState>("packageState");

    QTest::newRow("Installing") << QString(OPERATION_INSTALL) << 0 << ApplicationPackageMonitor::Missing;
    QTest::newRow("Installing file") << QString(OPERATION_INSTALL_FILE) << 0 << ApplicationPackageMonitor::Missing;
    QTest::newRow("Upgrading") << QString(OPERATION_UPGRADE) << 0 << ApplicationPackageMonitor::Missing;
    QTest::newRow("Upgrading all") << QString(OPERATION_UPGRADE_ALL) << 0 << ApplicationPackageMonitor::Missing;
    QTest::newRow("Uninstalling") << QString(OPERATION_UNINSTALL) << 1 << ApplicationPackageMonitor::Uninstalling;
    QTest::newRow("Refresh") << QString(OPERATION_REFRESH) << 0 << ApplicationPackageMonitor::Missing;
}

void Ut_ApplicationPackageMonitor::testOperationStartedSignal()
{
    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "operation_started",
                    m_subject, SLOT(packageOperationStarted(const QString&, const QString&, const QString&))));

    QFETCH(QString, operation);
    QFETCH(int, signalCount);
    QFETCH(ApplicationPackageMonitor::PackageState, packageState);

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->packageOperationStarted(operation, (operation == OPERATION_INSTALL_FILE ? PACKAGE_PATH_TEMPLATE : PACKAGE_NAME_TEMPLATE).arg(0), "");
    QCOMPARE(signalSpy.count(), signalCount);
    if (signalCount > 0) {
        QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
        QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
        QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), packageState);
        QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
    }
}

void Ut_ApplicationPackageMonitor::testUninstallSuccessSignal()
{
    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "operation_complete",
                    m_subject, SLOT(packageOperationComplete(const QString&, const QString&, const QString&, const QString&, bool))));

    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED);

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->packageOperationComplete(OPERATION_UNINSTALL, PACKAGE_NAME_TEMPLATE.arg(0), "", "", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Uninstalled);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
    QCOMPARE(m_subject->knownPackages.contains(PACKAGE_NAME_TEMPLATE.arg(0)), false);
}

void Ut_ApplicationPackageMonitor::testUninstallPackageBrokenSignal()
{
    QVERIFY(m_subject->con.disconnect(QString(),PACKAGE_MANAGER_DBUS_PATH, PACKAGE_MANAGER_DBUS_INTERFACE, "operation_complete",
                    m_subject, SLOT(packageOperationComplete(const QString&, const QString&, const QString&, const QString&, bool))));

    initializeEntries(1, QStringList() << PACKAGE_STATE_BROKEN);

    // Start uninstall operation for a package
    m_subject->packageOperationStarted(OPERATION_UNINSTALL, PACKAGE_NAME_TEMPLATE.arg(0), "");

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    m_subject->packageOperationComplete(OPERATION_UNINSTALL, PACKAGE_NAME_TEMPLATE.arg(0), "", "BAR_ERROR", false);
    QCOMPARE(signalSpy.count(), 1);
    QCOMPARE(signalSpy.at(0).at(0).value<QSharedPointer<MDesktopEntry> >()->fileName(), QString(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(1).toString(), QString(PACKAGE_NAME_TEMPLATE.arg(0)));
    QCOMPARE(signalSpy.at(0).at(2).value<ApplicationPackageMonitor::PackageState>(), ApplicationPackageMonitor::Broken);
    QCOMPARE(signalSpy.at(0).at(3).toBool(), true);
    QCOMPARE(m_subject->knownPackages.contains(PACKAGE_NAME_TEMPLATE.arg(0)), true);
}


void Ut_ApplicationPackageMonitor::testDesktopEntryStateChangeWhileUninstalling()
{
    initializeEntries(1, QStringList() << PACKAGE_STATE_INSTALLED);

    // Start uninstall operation for a package
    m_subject->packageOperationStarted(OPERATION_UNINSTALL, PACKAGE_NAME_TEMPLATE.arg(0), "");

    QSignalSpy signalSpy(m_subject, SIGNAL(packageStateUpdated(QSharedPointer<MDesktopEntry>, QString, ApplicationPackageMonitor::PackageState, bool)));

    initializeEntries(1, QStringList() << PACKAGE_STATE_BROKEN);
    QSharedPointer<MDesktopEntry> entry(new MDesktopEntry(INSTALLER_EXTRA_ENTRY_NAME_TEMPLATE.arg(0)));
    m_subject->updatePackageState(entry);

    QCOMPARE(signalSpy.count(), 0);
}

void Ut_ApplicationPackageMonitor::testIsInstallerExtraEntry()
{
    QVERIFY(ApplicationPackageMonitor::isInstallerExtraEntry("/dev/null/installer-extra/entry.desktop"));
    QVERIFY(!ApplicationPackageMonitor::isInstallerExtraEntry("/dev/null/entry.desktop"));
}

QTEST_APPLESS_MAIN(Ut_ApplicationPackageMonitor)
