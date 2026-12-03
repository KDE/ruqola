/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "viewhistorymessagewidget.h"
#include "room/messagelistview.h"
#include <QVBoxLayout>
using namespace Qt::Literals::StringLiterals;
ViewHistoryMessageWidget::ViewHistoryMessageWidget(RocketChatAccount *account, QWidget *parent)
    : QWidget{parent}
    , mCurrentRocketChatAccount(account)
    , mHistoryListWidget(new MessageListView(account, MessageListView::Mode::Viewing, this))
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mHistoryListWidget->setObjectName(u"mHistoryListWidget"_s);
    mainLayout->addWidget(mHistoryListWidget);
}

ViewHistoryMessageWidget::~ViewHistoryMessageWidget() = default;

#include "moc_viewhistorymessagewidget.cpp"
