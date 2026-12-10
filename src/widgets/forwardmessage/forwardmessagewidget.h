/*
  SPDX-FileCopyrightText: 2024-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "libruqolawidgets_private_export.h"
#include "misc/joinedchannelcompletionlineeditbase.h"
#include <QMap>
#include <QWidget>
class ForwardMessageAddChannelCompletionLineEdit;
class RocketChatAccount;
namespace TextAddonsWidgets
{
class TextAddonsWidgetFlowLayout;
}
class ClickableWidget;
class LIBRUQOLAWIDGETS_TESTS_EXPORT ForwardMessageWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ForwardMessageWidget(RocketChatAccount *account, QWidget *parent = nullptr);
    ~ForwardMessageWidget() override;

    [[nodiscard]] QList<QByteArray> channelIdentifiers() const;

Q_SIGNALS:
    void updateOkButton(bool enabled);

private:
    LIBRUQOLAWIDGETS_NO_EXPORT void slotRemoveRoom(const QByteArray &channelId);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotForwardToChannel(const JoinedChannelCompletionLineEditBase::JoinedChannelCompletionInfo &channelInfo);
    ForwardMessageAddChannelCompletionLineEdit *const mForwardMessageAddChannelCompletionLineEdit;
    TextAddonsWidgets::TextAddonsWidgetFlowLayout *const mFlowLayout;
    QMap<QByteArray, ClickableWidget *> mMap;
};
