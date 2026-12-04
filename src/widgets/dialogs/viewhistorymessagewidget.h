/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once
#include "libruqolawidgets_private_export.h"
#include <QWidget>
class RocketChatAccount;
class MessageListView;
class MessagesModel;
class LIBRUQOLAWIDGETS_TESTS_EXPORT ViewHistoryMessageWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ViewHistoryMessageWidget(const QByteArray &roomId, RocketChatAccount *account, QWidget *parent = nullptr);
    ~ViewHistoryMessageWidget() override;

private:
    RocketChatAccount *const mCurrentRocketChatAccount;
    MessageListView *const mHistoryListWidget;
    MessagesModel *const mMessagesModel;
};
