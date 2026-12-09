/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once
#include "config-ruqola.h"
#include "libruqolacore_export.h"
#include <QCommandLineParser>
#include <QString>
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
#include <QList>
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolTool;
}
#endif

class LIBRUQOLACORE_EXPORT RuqolaCommandLineParser
{
public:
    enum class CommandLineName : uint8_t {
        ListAccount,
        Account,
        MessageUrl,
#if HAVE_KUSERFEEDBACK
        FeedBack,
#endif
#if ADD_OFFLINE_SUPPORT
        Offline,
#endif
        CleanDatabase,
        Debug,
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
        ListTools,
#endif
#if WITH_DBUS
        Replace,
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS
        ListToolsWithArguments,
#endif
#if HAVE_MCP_TOOL_INFO
        ToolInfo,
#endif
    };

    explicit RuqolaCommandLineParser(QCommandLineParser *parser);

    [[nodiscard]] static QString commandLineFromEnum(CommandLineName e);
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
    static void printTools(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst);
#endif
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS
    static void printToolsWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst);
#endif
#if HAVE_MCP_TOOL_INFO
    static void printToolWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst, const QString &toolName);
#endif

private:
    static LIBRUQOLACORE_NO_EXPORT void initializeCommandLine(QCommandLineParser *parser);
};
