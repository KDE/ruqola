/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolawidgets_export.h"
#include "libruqolawidgets_private_export.h"
#include "messagedelegatehelperbase.h"

#include <QModelIndex>
#include <QRect>

class MessageAttachmentActions;
class QListView;
class QMouseEvent;
class QPainter;
class QStyleOptionViewItem;
class RocketChatAccount;
class TextSelectionImpl;

class LIBRUQOLAWIDGETS_TESTS_EXPORT MessageAttachmentDelegateHelperActions : public MessageDelegateHelperBase
{
public:
    explicit MessageAttachmentDelegateHelperActions(RocketChatAccount *account, QListView *view, TextSelectionImpl *textSelectionImpl);
    ~MessageAttachmentDelegateHelperActions() override;
    void draw(const MessageAttachmentActions &act, QPainter *painter, QRect messageRect, const QModelIndex &index, const QStyleOptionViewItem &option) const;
    [[nodiscard]] QSize sizeHint(const MessageAttachmentActions &act, const QModelIndex &index, int maxWidth, const QStyleOptionViewItem &option) const;
    [[nodiscard]] virtual bool handleMouseEvent(const MessageAttachmentActions &act,
                                                QMouseEvent *mouseEvent,
                                                QRect attachmentsRect,
                                                const QStyleOptionViewItem &option,
                                                const QModelIndex &index);
    [[nodiscard]] bool isClickableAt(const MessageAttachmentActions &act, QRect attachmentsRect, QPoint pos, const QStyleOptionViewItem &option) const;

private:
    struct ButtonLayout {
        QString text;
        QString message;
        QRectF buttonRect;
    };
    struct ActionsLayout {
        QList<ButtonLayout> buttonList;
    };
    [[nodiscard]] static LIBRUQOLAWIDGETS_NO_EXPORT ActionsLayout layoutActions(const MessageAttachmentActions &act,
                                                                                const QStyleOptionViewItem &option,
                                                                                int attachmentsWidth);
};
