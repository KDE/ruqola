/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "messagelistviewdelegatebase.h"
#include "messagelistdelegatebase.h"

#include <QMouseEvent>

MessageListViewDelegateBase::MessageListViewDelegateBase(QWidget *parent)
    : MessageListViewBase(parent)
{
}

MessageListViewDelegateBase::~MessageListViewDelegateBase() = default;

void MessageListViewDelegateBase::setMessageListDelegate(MessageListDelegateBase *delegate)
{
    Q_ASSERT(delegate);
    Q_ASSERT(!mMessageListDelegate);
    mMessageListDelegate = delegate;
    setItemDelegate(mMessageListDelegate);
    connect(mMessageListDelegate, &MessageListDelegateBase::updateView, this, [this](const QModelIndex &index) {
        update(index);
    });
    connect(this, &MessageListViewBase::needToClearSizeHintCache, mMessageListDelegate, &MessageListDelegateBase::clearSizeHintCache);
}

MessageListDelegateBase *MessageListViewDelegateBase::messageListDelegate() const
{
    return mMessageListDelegate;
}

const QString &MessageListViewDelegateBase::searchText() const
{
    return mMessageListDelegate->searchText();
}

void MessageListViewDelegateBase::setSearchText(const QString &newSearchText)
{
    mMessageListDelegate->setSearchText(newSearchText);
}

QString MessageListViewDelegateBase::selectedText() const
{
    return mMessageListDelegate->selectedText();
}

bool MessageListViewDelegateBase::hasSelection() const
{
    return mMessageListDelegate->hasSelection();
}

bool MessageListViewDelegateBase::maybeStartDrag(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return mMessageListDelegate->maybeStartDrag(event, option, index);
}

bool MessageListViewDelegateBase::mouseEvent(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return mMessageListDelegate->mouseEvent(event, option, index);
}

Qt::CursorShape MessageListViewDelegateBase::cursorShapeAt(QPoint pos, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    return mMessageListDelegate->cursorShapeAt(pos, option, index);
}

void MessageListViewDelegateBase::slotSelectAll(const QModelIndex &index)
{
    mMessageListDelegate->selectAll(listViewOptions(), index);
}

#include "moc_messagelistviewdelegatebase.cpp"
