/*
   SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "ruqolacommandlineparsertest.h"
#include "config-ruqola.h"
#include "ruqolacommandlineparser.h"
#include <QTest>
QTEST_GUILESS_MAIN(RuqolaCommandLineParserTest)
using namespace Qt::Literals::StringLiterals;
RuqolaCommandLineParserTest::RuqolaCommandLineParserTest(QObject *parent)
    : QObject{parent}
{
}
void RuqolaCommandLineParserTest::shouldVerifyCommandLineFromEnumValues()
{
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListAccount), u"list-accounts"_s);
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Account), u"account"_s);
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::MessageUrl), u"messageurl"_s);
#if HAVE_KUSERFEEDBACK
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::FeedBack), u"feedback"_s);
#endif
#if ADD_OFFLINE_SUPPORT
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Offline), u"offline"_s);
#endif
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Debug), u"debug"_s);
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::CleanDatabase), u"clean-database"_s);
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL && !HAVE_MCP_COMMAND_LINE_PARSER
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListTools), u"list-tools"_s);
#endif
#if WITH_DBUS
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::Replace), u"replace"_s);
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS && !HAVE_MCP_COMMAND_LINE_PARSER
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ListToolsWithArguments), u"list-tools-with-arguments"_s);
#endif
#if HAVE_MCP_TOOL_INFO && !HAVE_MCP_COMMAND_LINE_PARSER
    QCOMPARE(RuqolaCommandLineParser::commandLineFromEnum(RuqolaCommandLineParser::CommandLineName::ToolInfo), u"tool-info"_s);
#endif
}

#include "moc_ruqolacommandlineparsertest.cpp"
