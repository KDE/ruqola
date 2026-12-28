/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "libruqolawidgets_private_export.h"
#include "misc/messagelistviewdelegatebase.h"
class RocketChatAccount;
class LIBRUQOLAWIDGETS_TESTS_EXPORT DiscussionListView : public MessageListViewDelegateBase
{
    Q_OBJECT
public:
    explicit DiscussionListView(RocketChatAccount *account, QWidget *parent = nullptr);
    ~DiscussionListView() override;

private:
    LIBRUQOLAWIDGETS_NO_EXPORT void slotOpenDiscussion(const QByteArray &roomDiscussionId);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotCustomContextMenuRequested(const QPoint &pos);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotTextToSpeech(const QModelIndex &index);
    RocketChatAccount *const mRocketChatAccount;
};
