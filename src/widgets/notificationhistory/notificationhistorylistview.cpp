/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "notificationhistorylistview.h"

#include "model/notificationhistorymodel.h"
#include "notificationhistorydelegate.h"
#include "notificationhistorymanager.h"

#include <KLocalizedString>

#include <QMenu>
#include <QScrollBar>

#include "config-ruqola.h"
#include "notificationinfo.h"

using namespace Qt::Literals::StringLiterals;
NotificationHistoryListView::NotificationHistoryListView(QWidget *parent)
    : MessageListViewDelegateBase(parent)
{
    auto delegate = new NotificationHistoryDelegate(this, this);
    delegate->setObjectName(u"listNotificationsDelegate"_s);
    setMessageListDelegate(delegate);
    setContextMenuPolicy(Qt::CustomContextMenu);

    connect(this, &QListView::customContextMenuRequested, this, &NotificationHistoryListView::slotCustomContextMenuRequested);
    connect(verticalScrollBar(), &QScrollBar::rangeChanged, this, &MessageListViewBase::maybeScrollToBottom);
}

NotificationHistoryListView::~NotificationHistoryListView() = default;

void NotificationHistoryListView::clearCache()
{
    messageListDelegate()->clearCache();
    messageListDelegate()->clearSizeHintCache();
}

void NotificationHistoryListView::clearSizeHintCache()
{
    messageListDelegate()->clearSizeHintCache();
}

void NotificationHistoryListView::setSearchText(const QString &newSearchText)
{
    messageListDelegate()->setSearchText(newSearchText);
    clearSizeHintCache();
}

void NotificationHistoryListView::slotCustomContextMenuRequested(const QPoint &pos)
{
    if (model() && model()->rowCount() > 0) {
        QMenu menu(this);
        menu.addAction(QIcon::fromTheme(u"edit-clear-history"_s), i18nc("@action", "Clear"), this, &NotificationHistoryListView::slotClearList);
        const QModelIndex index = indexAt(pos);
        if (index.isValid()) {
            QPersistentModelIndex qmi = index;
            menu.addSeparator();
            if (index.data(NotificationHistoryModel::NotificationType).value<NotificationInfo::NotificationType>()
                == NotificationInfo::NotificationType::NewRoom) {
                menu.addAction(i18nc("@action", "Switch To New Room"), this, [this, qmi]() {
                    if (qmi.isValid()) {
                        Q_EMIT switchToRoom(qmi);
                    }
                });
            } else {
                menu.addAction(i18nc("@action", "Go to Message"), this, [this, qmi]() {
                    if (qmi.isValid()) {
                        Q_EMIT showMessage(qmi);
                    }
                });
            }
            menu.addSeparator();
            auto copyAction = new QAction(&menu);
            copyAction->setIcon(QIcon::fromTheme(u"edit-copy"_s));
            if (hasSelection()) {
                copyAction->setText(i18nc("@action", "Copy Selection"));
            } else {
                copyAction->setText(i18nc("@action", "Copy Message"));
            }
            copyAction->setShortcut(QKeySequence::Copy);
            connect(copyAction, &QAction::triggered, this, [this, qmi]() {
                if (qmi.isValid()) {
                    copyMessageToClipboard(qmi);
                }
            });
            menu.addAction(copyAction);
            if (hasSelection()) {
                addTextPlugins(&menu, selectedText());
            }
#if HAVE_TEXT_TO_SPEECH
            menu.addSeparator();
            auto speakAction = menu.addAction(QIcon::fromTheme(u"text-speak-symbolic"_s), i18nc("@action", "Speak Text"));
            connect(speakAction, &QAction::triggered, this, [this, qmi]() {
                if (qmi.isValid()) {
                    slotTextToSpeech(qmi);
                }
            });
#endif
            menu.addSeparator();
            menu.addAction(QIcon::fromTheme(u"edit-select-all"_s), i18nc("@action", "Select All"), this, [this, qmi]() {
                if (qmi.isValid()) {
                    slotSelectAll(qmi);
                }
            });
        }
        menu.exec(viewport()->mapToGlobal(pos));
    }
}

void NotificationHistoryListView::slotTextToSpeech(const QModelIndex &index)
{
    const QString messageText = selectedText(index);
    if (!messageText.isEmpty()) {
        Q_EMIT textToSpeech(messageText);
    }
}

QString NotificationHistoryListView::selectedText(const QModelIndex &index)
{
    QString messageText = selectedText();
    if (messageText.isEmpty()) {
        if (!index.isValid()) {
            return {};
        }
        messageText = index.data(NotificationHistoryModel::MessageStr).toString();
    }
    return messageText;
}

void NotificationHistoryListView::slotClearList()
{
    clearCache();
    NotificationHistoryManager::self()->notificationHistoryModel()->clear();
}

#include "moc_notificationhistorylistview.cpp"
