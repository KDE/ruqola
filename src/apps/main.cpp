/*
 * SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "config-ruqola.h"
#include "localdatabase/localdatabaseutils.h"
#include "managerdatapaths.h"
#include "ruqola.h"
#include "ruqolacommandlineparser.h"
#include "ruqolaglobalconfig.h"
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
#include "mcpserver/mcpservermanager.h"
#endif
#include <KCrash>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>

#include "ruqolamainwindow.h"

#if HAVE_KUSERFEEDBACK
#include "userfeedback/ruqolauserfeedbackprovider.h"
#endif

#include <QTextStream>

#include <KAboutData>
#include <QDirIterator>
#include <QIcon>

#include <KIconTheme>

#include <KStyleManager>

#if WITH_DBUS
#include <KDBusService>
#else
#include <KWindowSystem>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <kdsingleapplication.h>
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS) && !defined(Q_OS_HAIKU)
#include <private/qtx11extras_p.h>
#endif
#endif
using namespace Qt::Literals::StringLiterals;
int main(int argc, char *argv[])
{
    KIconTheme::initTheme();
    const QApplication app(argc, argv);
    app.setWindowIcon(QIcon(u":/ruqola/ruqola.svg"_s));
    app.setDesktopFileName(u"org.kde.ruqola"_s);
    KStyleManager::initStyle();
#if !WITH_DBUS
    KDSingleApplication sapp;
#endif
    KLocalizedString::setApplicationDomain("ruqola"_ba);

    KAboutData aboutData = KAboutData::fromAppStreamForApplication();
    aboutData.setCopyrightStatement(i18n("Copyright © 2020-2026 Ruqola authors"));
    aboutData.setVersion(RUQOLA_VERSION);
    aboutData.setComponentName(u"ruqola"_s);

    aboutData.addAuthor(i18nc("@info:credit", "Laurent Montel"), i18n("Maintainer"), u"montel@kde.org"_s);
    aboutData.addAuthor(i18nc("@info:credit", "Riccardo Iaconelli"), i18n("Original Author"), u"riccardo@kde.org"_s);

    aboutData.setOrganizationDomain("kde.org"_ba);
    aboutData.setProductName("ruqola"_ba);
    aboutData.addCredit(i18nc("@info:credit", "David Faure"), i18n("Bug fixing, delegates etc."), u"faure@kde.org"_s);
    aboutData.addCredit(i18nc("@info:credit", "Kevin Funk"), i18n("Bug fixing"), u"kfunk@kde.org"_s);
    aboutData.addCredit(i18nc("@info:credit", "Olivier JG"), i18n("Bug fixing"), u"olivier.de.gaalon@kdab.com"_s);
    aboutData.addCredit(i18nc("@info:credit", "Milian Wolff"), i18n("Bug fixing"), u"mail@milianw.de"_s);
    aboutData.addCredit(i18nc("@info:credit", "Till Adam"), i18n("Windows compile bug fixing"), u"adam@kde.org"_s);
    aboutData.addCredit(i18nc("@info:credit", "Shantanu Tushar"), i18n("Bug fixing"), u"shantanu@kde.org"_s);
    aboutData.addCredit(i18nc("@info:credit", "Alessandro Ambrosano"), i18n("Bug fixing"), u"alessandro.ambrosano@gmail.com"_s);
    aboutData.addCredit(i18nc("@info:credit", "Hannah von Reth"), i18n("Bug fixing for Windows/Mac"), u"vonreth@kde.org"_s);
    aboutData.addCredit(i18nc("@info:credit", "Allen Winter"), i18n("Packaging"), u"allen.winter@kdab.com"_s);
    aboutData.addCredit(i18nc("@info:credit", "Waqar Ahmed"), i18n("Bug fixing (compile, network crash...)"), u"waqar.17a@gmail.com"_s);
    aboutData.addCredit(i18nc("@info:credit", "Nicolas Fella"), i18n("Optimization, fix windows/mac support"), u"nicolas.fella@gmx.de"_s);
    aboutData.addCredit(i18nc("@info:credit", "Daniele E. Domenichelli"), i18n("New feature"), u"daniele.domenichelli@kdab.com"_s);
    aboutData.setProgramLogo(QIcon(u":/ruqola/ruqola.svg"_s));

    KAboutData::setApplicationData(aboutData);

    KCrash::initialize();
    QCommandLineParser parser;
    const RuqolaCommandLineParser commandLineParser(&parser);

    aboutData.setupCommandLine(&parser);
    parser.process(app);
    aboutData.processCommandLine(&parser);
#if HAVE_KUSERFEEDBACK
    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::FeedBack))) {
        const RuqolaUserFeedbackProvider userFeedback;
        QTextStream(stdout) << userFeedback.describeDataSources() << '\n';
        return 0;
    }
#endif

    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListAccount))) {
        const QString configPath = ManagerDataPaths::self()->path(ManagerDataPaths::Config, QString());
        QDirIterator it(configPath, QStringList{u"ruqola.conf"_s}, QDir::AllEntries | QDir::NoSymLinks | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        QTextStream out(stdout);
        out << i18n("The following accounts are available:") << '\n';
        while (it.hasNext()) {
            QString result = it.next();
            result.remove(configPath + u'/');
            result.remove("/ruqola.conf"_L1);
            out << "   " << result << '\n';
        }
        return 0;
    }

    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::CleanDatabase))) {
        const QStringList lst = {LocalDatabaseUtils::localDatabasePath()};
        qWarning() << " Delete database : " << lst;
        for (const QString &path : std::as_const(lst)) {
            QDir dir(path);
            if (dir.exists()) {
                if (!dir.removeRecursively()) {
                    qWarning() << "Impossible to remove database from " << dir.absolutePath();
                }
            }
        }

        qWarning() << " Delete database was deleted. Quit";
        return 0;
    }
#if HAVE_MCP_COMMAND_LINE_PARSER
    if (commandLineParser.toolsOptionRequested()) {
        const McpServerManager manager(nullptr);
        commandLineParser.printRequestedTools(manager.tools());
        return 0;
    }
#endif
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL && !HAVE_MCP_COMMAND_LINE_PARSER
    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListTools))) {
        const McpServerManager manager(nullptr);
        RuqolaCommandLineParser::printTools(manager.tools());
        return 0;
    }
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS && !HAVE_MCP_COMMAND_LINE_PARSER
    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListToolsWithArguments))) {
        const McpServerManager manager(nullptr);
        RuqolaCommandLineParser::printToolsWithArguments(manager.tools());
        return 0;
    }
#endif
#if HAVE_MCP_TOOL_INFO && !HAVE_MCP_COMMAND_LINE_PARSER
    if (const QString toolInfoOption = RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ToolInfo);
        parser.isSet(toolInfoOption)) {
        const McpServerManager manager(nullptr);
        RuqolaCommandLineParser::printToolWithArguments(manager.tools(), parser.value(toolInfoOption));
        return 0;
    }
#endif
    (void)Ruqola::self();
#if HAVE_MCP_NO_STATELESS
    if (commandLineParser.noStateless()) {
        Ruqola::self()->accountManager()->setMcpStatelessProtocolEnabled(false);
    }
#endif

#if ADD_OFFLINE_SUPPORT
    if (parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Offline))) {
        Ruqola::self()->setOfflineMode(true);
    }
#endif

    if (RuqolaGlobalConfig::self()->useCustomFont()) {
        qApp->setFont(RuqolaGlobalConfig::self()->generalFont());
    } else {
#ifdef Q_OS_WIN
        qApp->setFont(QFont(u"Segoe UI Emoji"_s));
#endif
    }
#if WITH_DBUS
    const bool replace = parser.isSet(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Replace));
    const KDBusService service(KDBusService::Unique | (replace ? KDBusService::Replace : KDBusService::StartupOptions{}));
#else
    if (!sapp.isPrimaryInstance()) {
        QJsonDocument doc;

        QJsonObject obj;
        obj["working_dir"_L1] = QDir::currentPath();
        obj["args"_L1] = QJsonArray::fromStringList(app.arguments());
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS) && !defined(Q_OS_HAIKU)
        if (KWindowSystem::isPlatformWayland()) {
            obj["xdg_activation_token"_L1] = qEnvironmentVariable("XDG_ACTIVATION_TOKEN");
        } else if (KWindowSystem::isPlatformX11()) {
            obj["startup_id"_L1] = QString::fromUtf8(QX11Info::nextStartupId());
        }
#endif

        doc.setObject(obj);

        sapp.sendMessage(doc.toJson(QJsonDocument::Compact));
        return 0;
    }
#endif

    auto mw = new RuqolaMainWindow(aboutData.releases());
#if WITH_DBUS
    QObject::connect(&service, &KDBusService::activateRequested, mw, &RuqolaMainWindow::slotActivateRequested);
#else
    QApplication::connect(&sapp, &KDSingleApplication::messageReceived, &app, [mw](const QByteArray &messageData) {
        QJsonDocument doc = QJsonDocument::fromJson(messageData);
        QJsonObject message = doc.object();

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS) && !defined(Q_OS_HAIKU)
        if (KWindowSystem::isPlatformWayland()) {
            qputenv("XDG_ACTIVATION_TOKEN", message["xdg_activation_token"_L1].toString().toUtf8());
        } else if (KWindowSystem::isPlatformX11()) {
            QX11Info::setNextStartupId(message["startup_id"_L1].toString().toUtf8());
        }
#endif
        QStringList arguments;

        const auto argumentsJson = message["args"_L1].toArray();
        for (const QJsonValue &val : argumentsJson) {
            arguments << val.toString();
        }

        mw->slotActivateRequested(arguments, message["working_dir"_L1].toString());
    });
#endif
    mw->parseCommandLine(&parser);

    mw->show();
    const int val = app.exec();
    return val;
}
