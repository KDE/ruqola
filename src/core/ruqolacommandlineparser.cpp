/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "ruqolacommandlineparser.h"

#include <KLocalizedString>
#if HAVE_MCP_COMMAND_LINE_PARSER
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerCommandLineParser>
#elif HAVE_MCP_TOOL_LIST
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerUtils>
#else
#include <QTextStream>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolTool>
#include <algorithm>
#endif

using namespace Qt::Literals::StringLiterals;
#if HAVE_MCP_COMMAND_LINE_PARSER
namespace
{
TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser::Options mcpCommandLineOptions()
{
#if HAVE_MCP_NO_STATELESS
    return TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser::Option::NoStateless;
#else
    return TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser::Option::None;
#endif
}
}
#endif

RuqolaCommandLineParser::RuqolaCommandLineParser(QCommandLineParser *parser)
#if HAVE_MCP_COMMAND_LINE_PARSER
    : mMcpCommandLineParser(std::make_unique<TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser>(parser, mcpCommandLineOptions()))
#endif
{
    initializeCommandLine(parser);
}

RuqolaCommandLineParser::~RuqolaCommandLineParser() = default;

QString RuqolaCommandLineParser::commandLineFromEnum(CommandLineName e)
{
    switch (e) {
    case CommandLineName::ListAccount:
        return u"list-accounts"_s;
    case CommandLineName::Account:
        return u"account"_s;
    case CommandLineName::MessageUrl:
        return u"messageurl"_s;
#if HAVE_KUSERFEEDBACK
    case CommandLineName::FeedBack:
        return u"feedback"_s;
#endif
#if ADD_OFFLINE_SUPPORT
    case CommandLineName::Offline:
        return u"offline"_s;
#endif
    case CommandLineName::Debug:
        return u"debug"_s;
    case CommandLineName::CleanDatabase:
        return u"clean-database"_s;
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL && !HAVE_MCP_COMMAND_LINE_PARSER
    case CommandLineName::ListTools:
        return u"list-tools"_s;
#endif
#if WITH_DBUS
    case CommandLineName::Replace:
        return u"replace"_s;
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS && !HAVE_MCP_COMMAND_LINE_PARSER
    case CommandLineName::ListToolsWithArguments:
        return u"list-tools-with-arguments"_s;
#endif
#if HAVE_MCP_TOOL_INFO && !HAVE_MCP_COMMAND_LINE_PARSER
    case CommandLineName::ToolInfo:
        return u"tool-info"_s;
#endif
    }
    return {};
}

void RuqolaCommandLineParser::initializeCommandLine(QCommandLineParser *parser)
{
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::ListAccount), i18nc("@info:shell", "Return lists of accounts")));
    parser->addOption(
        QCommandLineOption(commandLineFromEnum(CommandLineName::Account), i18nc("@info:shell", "Start with specific account"), i18n("Account Name")));
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::MessageUrl), i18nc("@info:shell", "Show Message"), i18n("Message Url")));
#if HAVE_KUSERFEEDBACK
    parser->addOption(
        QCommandLineOption(commandLineFromEnum(CommandLineName::FeedBack), i18nc("@info:shell", "Lists the available options for user feedback")));
#endif
#if ADD_OFFLINE_SUPPORT
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::Offline), i18nc("@info:shell", "Start as Offline")));
#endif
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::Debug), i18nc("@info:shell", "Activate Debug Mode")));
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::CleanDatabase), i18nc("@info:shell", "Clean Database (Use with caution)")));
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL && !HAVE_MCP_COMMAND_LINE_PARSER
    parser->addOption(
        QCommandLineOption(QStringList() << commandLineFromEnum(CommandLineName::ListTools), i18nc("@info:shell", "List supported MCP tools and exit.")));
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS && !HAVE_MCP_COMMAND_LINE_PARSER
    parser->addOption(QCommandLineOption(QStringList() << commandLineFromEnum(CommandLineName::ListToolsWithArguments),
                                         i18nc("@info:shell", "List supported MCP tools with their arguments and exit.")));
#endif
#if HAVE_MCP_TOOL_INFO && !HAVE_MCP_COMMAND_LINE_PARSER
    parser->addOption(QCommandLineOption(QStringList() << commandLineFromEnum(CommandLineName::ToolInfo),
                                         i18nc("@info:shell", "Show the description and arguments of the given MCP tool and exit."),
                                         i18n("Tool Name")));
#endif
#if WITH_DBUS
    parser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::Replace), i18nc("@info:shell", "Replace an existing instance.")));
#endif
}

#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL && !HAVE_MCP_COMMAND_LINE_PARSER
void RuqolaCommandLineParser::printTools(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst)
{
#if HAVE_MCP_TOOL_LIST
    TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printTools(lst);
#else
    qsizetype nameWidth = 0;
    for (const auto &tool : lst) {
        nameWidth = std::max(nameWidth, tool.name().size());
    }
    QTextStream out(stdout);
    out << i18n("List of Tools:") << '\n';
    for (const auto &tool : lst) {
        out << "   " << tool.name().leftJustified(nameWidth) << "   " << tool.description().value_or(tool.title().value_or(QString())) << '\n';
    }
#endif
}
#endif

#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS && !HAVE_MCP_COMMAND_LINE_PARSER
void RuqolaCommandLineParser::printToolsWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst)
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printToolsWithArguments(lst);
}
#endif

#if HAVE_MCP_TOOL_INFO && !HAVE_MCP_COMMAND_LINE_PARSER
void RuqolaCommandLineParser::printToolWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst, const QString &toolName)
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printToolWithArguments(lst, toolName);
}
#endif

#if HAVE_MCP_COMMAND_LINE_PARSER
bool RuqolaCommandLineParser::toolsOptionRequested() const
{
    return mMcpCommandLineParser->toolsOptionRequested();
}

void RuqolaCommandLineParser::printRequestedTools(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst) const
{
    mMcpCommandLineParser->printRequestedTools(lst);
}
#endif

#if HAVE_MCP_NO_STATELESS
bool RuqolaCommandLineParser::noStateless() const
{
    return mMcpCommandLineParser->noStateless();
}
#endif
