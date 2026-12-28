/*
   SPDX-FileCopyrightText: 2020 David Faure <faure@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolawidgets_private_export.h"
#include "misc/pixmapcache.h"

#include "messages/reaction.h"
#include "runninganimatedimage.h"
#include <QFont>
#include <QRectF>
#include <QSize>

#include <vector>

class QWidget;
class QHelpEvent;
class QPainter;
class QRect;
class QModelIndex;
class QMouseEvent;
class QStyleOptionViewItem;
class Message;
class RocketChatAccount;

class LIBRUQOLAWIDGETS_TESTS_EXPORT MessageDelegateHelperReactions
{
public:
    explicit MessageDelegateHelperReactions(RocketChatAccount *account);
    void draw(QPainter *painter, QRect reactionsRect, const QModelIndex &index, const QStyleOptionViewItem &option) const;
    [[nodiscard]] QSize sizeHint(const QModelIndex &index, int maxWidth, const QStyleOptionViewItem &option) const;
    [[nodiscard]] bool handleMouseEvent(QMouseEvent *mouseEvent, QRect reactionsRect, const QStyleOptionViewItem &option, const Message *message);
    [[nodiscard]] bool handleHelpEvent(QHelpEvent *helpEvent, QWidget *view, QRect reactionsRect, const QStyleOptionViewItem &option, const Message *message);

    void setRocketChatAccount(RocketChatAccount *newRocketChatAccount);
    [[nodiscard]] bool isClickableAt(const QList<Reaction> &reactions, QRect reactionsRect, QPoint pos, const QStyleOptionViewItem &option) const;

private:
    Q_DISABLE_COPY(MessageDelegateHelperReactions)
    struct ReactionLayout {
        QRectF reactionRect;
        QRectF countRect;
        QString emojiString; // for unicode emojis
        QString emojiImagePath; // for custom emojis (pixmaps)
        QString countStr;
        qreal emojiOffset;
        Reaction reaction;
        bool useEmojiFont;
    };

    // A message can show several animated reactions at once, so an animation is identified by (index, reaction name).
    [[nodiscard]] LIBRUQOLAWIDGETS_NO_EXPORT std::vector<RunningAnimatedImage>::iterator findRunningAnimatedImage(const QModelIndex &index,
                                                                                                                  const QByteArray &identifier) const;
    // Removes the animations of this message whose reaction is not in identifiersToKeep, i.e. all of them by default.
    LIBRUQOLAWIDGETS_NO_EXPORT void removeRunningAnimatedImages(const QModelIndex &index, const QList<QByteArray> &identifiersToKeep = {}) const;
    [[nodiscard]] LIBRUQOLAWIDGETS_NO_EXPORT QList<ReactionLayout>
    layoutReactions(const QList<Reaction> &reactions, QRect reactionsRect, const QStyleOptionViewItem &option) const;
    const QFont mEmojiFont;
    mutable std::vector<RunningAnimatedImage> mRunningAnimatedImages; // not a hash or map, since QPersistentModelIndex changes value
    mutable PixmapCache mPixmapCache;
    RocketChatAccount *mRocketChatAccount = nullptr;
};
