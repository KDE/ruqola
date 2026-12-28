/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolawidgets_private_export.h"
#include "misc/messagelistviewbase.h"

class MessageListDelegateBase;
// Base class for the views whose delegate is a MessageListDelegateBase.
class LIBRUQOLAWIDGETS_TESTS_EXPORT MessageListViewDelegateBase : public MessageListViewBase
{
    Q_OBJECT
public:
    explicit MessageListViewDelegateBase(QWidget *parent = nullptr);
    ~MessageListViewDelegateBase() override;

    [[nodiscard]] const QString &searchText() const;
    virtual void setSearchText(const QString &newSearchText);

    [[nodiscard]] QString selectedText() const;

protected:
    using MessageListViewBase::selectedText;

    // Must be called from the constructor of the derived class.
    void setMessageListDelegate(MessageListDelegateBase *delegate);
    [[nodiscard]] MessageListDelegateBase *messageListDelegate() const;

    [[nodiscard]] bool maybeStartDrag(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index) override;
    [[nodiscard]] bool mouseEvent(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index) override;
    [[nodiscard]] bool hasSelection() const override;
    [[nodiscard]] Qt::CursorShape cursorShapeAt(QPoint pos, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    void slotSelectAll(const QModelIndex &index);

private:
    MessageListDelegateBase *mMessageListDelegate = nullptr;
};
