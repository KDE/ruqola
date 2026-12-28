/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolacore_export.h"
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerProtocolManager>
class AccountManager;
class LIBRUQOLACORE_EXPORT McpServerManager : public TextAutoGenerateTextMcpProtocolCore::McpProtocolServerProtocolManager
{
    Q_OBJECT
public:
    explicit McpServerManager(AccountManager *accountManager, QObject *parent = nullptr);
    ~McpServerManager() override;

    void reloadConfig();

private:
    void startServer(const TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings &settings);
    AccountManager *const mAccountManager;
};
