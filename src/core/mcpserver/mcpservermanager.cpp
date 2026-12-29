/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "mcpservermanager.h"
#include "accountmanager.h"
#include "config-ruqola.h"
#include "listaccounts/listaccountstool.h"
#include "mcpserver/createdirectmessage/createdirectmessagetool.h"
#include "mcpserver/creatediscussion/creatediscussiontool.h"
#include "mcpserver/createroom/createroomtool.h"
#include "mcpserver/createteam/createteamtool.h"
#include "mcpserver/getmessage/getmessagetool.h"
#include "mcpserver/getmystatus/getmystatustool.h"
#include "mcpserver/getroominfo/getroominfotool.h"
#include "mcpserver/getroomroles/getroomrolestool.h"
#include "mcpserver/getserverinfo/getserverinfotool.h"
#include "mcpserver/getunreadsummary/getunreadsummarytool.h"
#include "mcpserver/getuserstatus/getuserstatustool.h"
#include "mcpserver/listroommembers/listroommemberstool.h"
#include "mcpserver/listrooms/listroomstool.h"
#include "mcpserver/markroomasread/markroomasreadtool.h"
#include "mcpserver/pinmessage/pinmessagetool.h"
#include "mcpserver/reactonmessage/reactonmessagetool.h"
#include "mcpserver/searchmessages/searchmessagestool.h"
#include "mcpserver/searchrooms/searchroomstool.h"
#include "mcpserver/searchusers/searchuserstool.h"
#include "mcpserver/setmystatus/setmystatustool.h"
#include "mcpserver/starmessage/starmessagetool.h"
#include "mcpserver/updateroomsettings/updateroomsettingstool.h"
#include "ruqola_mcp_server_debug.h"
#include "ruqolaglobalconfig.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerUtils>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSettings>
namespace
{
constexpr int toolsPageSize = 40;
}
using namespace Qt::Literals::StringLiterals;
McpServerManager::McpServerManager(AccountManager *accountManager, QObject *parent)
    : TextAutoGenerateTextMcpProtocolCore::McpProtocolServerProtocolManager{
          TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp,
          parent}
    , mAccountManager(accountManager)
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolImplementation serverInfo;
    serverInfo.setName(u"ruqola_mcp_protocol"_s);
    serverInfo.setVersion(QStringLiteral(RUQOLA_VERSION));
    setServerInfo(serverInfo);
    setInstructions(i18n("Manage information from Ruqola"));
    setToolsPageSize(toolsPageSize);

    addTool(std::make_unique<ListAccountsTool>(mAccountManager));
    addTool(std::make_unique<ListRoomsTool>(mAccountManager));
    addTool(std::make_unique<GetRoomInfoTool>(mAccountManager));
    addTool(std::make_unique<GetServerInfoTool>(mAccountManager));
    addTool(std::make_unique<GetUserStatusTool>(mAccountManager));
    addTool(std::make_unique<GetUnreadSummaryTool>(mAccountManager));
    addTool(std::make_unique<GetMyStatusTool>(mAccountManager));
    addTool(std::make_unique<SetMyStatusTool>(mAccountManager));
    addTool(std::make_unique<SearchRoomsTool>(mAccountManager));
    addTool(std::make_unique<SearchUsersTool>(mAccountManager));
    addTool(std::make_unique<SearchMessagesTool>(mAccountManager));
    addTool(std::make_unique<GetMessageTool>(mAccountManager));
    addTool(std::make_unique<ListRoomMembersTool>(mAccountManager));
    addTool(std::make_unique<StarMessageTool>(mAccountManager));
    addTool(std::make_unique<PinMessageTool>(mAccountManager));
    addTool(std::make_unique<MarkRoomAsReadTool>(mAccountManager));
    addTool(std::make_unique<GetRoomRolesTool>(mAccountManager));
    addTool(std::make_unique<UpdateRoomSettingsTool>(mAccountManager));
    addTool(std::make_unique<ReactOnMessageTool>(mAccountManager));
    addTool(std::make_unique<CreateDirectMessageTool>(mAccountManager));
    addTool(std::make_unique<CreateRoomTool>(mAccountManager));
    addTool(std::make_unique<CreateTeamTool>(mAccountManager));
    addTool(std::make_unique<CreateDiscussionTool>(mAccountManager));
}

McpServerManager::~McpServerManager() = default;

void McpServerManager::reloadConfig()
{
    if (isRunning()) {
        stop();
    }
    if (!RuqolaGlobalConfig::self()->enableMcpServer()) {
        return;
    }
    TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::loadSettings(KSharedConfig::openConfig(),
                                                                              this,
                                                                              [this](const TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings &settings) {
                                                                                  startServer(settings);
                                                                              });
}

void McpServerManager::startServer(const TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings &settings)
{
    if (!RuqolaGlobalConfig::self()->enableMcpServer()) {
        return;
    }
    if (isRunning()) {
        stop();
    }
    if (!settings.hasValidServerUrl()) {
        qCWarning(RUQOLA_MCP_SERVER_LOG) << "MCP server settings are invalid";
        return;
    }
    const KConfigGroup group(KSharedConfig::openConfig(), u"Local Server"_s);
    if (settings.authToken().isEmpty() && group.readEntry("HasAuthToken", false)) {
        qCWarning(RUQOLA_MCP_SERVER_LOG) << "Authentication token can not be read: MCP server is not started";
        return;
    }
    setSettings(settings);
    start();
}
#include "moc_mcpservermanager.cpp"
