/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "messagelistview.h"

#include "actionbuttons/actionbuttonsmanager.h"
#include "actionbuttons/actionbuttonutil.h"
#include "administratordialog/moderationconsole/moderationmessageinfodialog.h"
#include "chat/deletemessagejob.h"
#include "chat/followmessagejob.h"
#include "chat/pinmessagejob.h"
#include "chat/postmessagejob.h"
#include "chat/reportmessagejob.h"
#include "chat/starmessagejob.h"
#include "chat/unfollowmessagejob.h"

#include "dialogs/showreadreceiptsdialog.h"
#include "forwardmessage/forwardmessagedialog.h"
#include "misc/emoticonmenuwidget.h"
#include "moderation/moderationdismissreportsjob.h"
#include "moderation/moderationreportinfos.h"

#include "connection.h"
#include "delegate/messagelistdelegate.h"
#include "dialogs/directchannelinfodialog.h"
#include "dialogs/reportmessagedialog.h"
#include "moderation/moderationreportsjob.h"
#include "rocketchataccount.h"
#include "room.h"
#include "room/actionbuttonsgenerator.h"
#include "room/debugdialog/showdebugdialog.h"
#include "roomutil.h"
#include "ruqola.h"
#include "ruqola_translatemessage_debug.h"
#include "ruqolawidgets_debug.h"
#include "selectedmessagebackgroundanimation.h"
#include "subscriptions/markroomasunreadjob.h"
#include "texttospeech/texttospeechenqueueinfo.h"
#include "texttospeech/texttospeechenqueuemanager.h"
#include "threadwidget/threadmessagedialog.h"

#include "actionbuttons/actionbutton.h"

#include <KLocalizedString>
#include <KMessageBox>
#include <TextUtils/TextUtilsBlockCodeManager>
#include <TextUtils/TextUtilsSyntaxHighlighter>

#include <QApplication>
#include <QClipboard>
#include <QIcon>
#include <QKeyEvent>
#include <QMenu>
#include <QPainter>
#include <QScrollBar>

#include "newmessageindicator.h"
#include "ruqola_newmessageindicator_debug.h"

#include "config-ruqola.h"
#if HAVE_TEXT_TRANSLATOR
#include "translatetext/translatorenginemanager.h"
#include <TextTranslator/TranslatorMenu>
#endif
#include <TextEmoticonsWidgets/EmoticonWidgetAction>

using namespace Qt::Literals::StringLiterals;

MessageListView::MessageListView(RocketChatAccount *account, Mode mode, QWidget *parent)
    : MessageListViewBase(parent)
    , mMode(mode)
    , mMessageListDelegate(new MessageListDelegate(account, this))
    , mCurrentRocketChatAccount(account)
    , mActionButtonsGenerator(new ActionButtonsGenerator(this))
    , mNewMessageIndicator(new NewMessageIndicator(viewport()))
    , mEncryptedRoomBackground(QPixmap(u":/messages_icons/icons/encrypt-background.png"_s))
{
    if (mCurrentRocketChatAccount) {
        mMessageListDelegate->setRocketChatAccount(mCurrentRocketChatAccount);
        mActionButtonsGenerator->setCurrentRocketChatAccount(mCurrentRocketChatAccount);
    }
    connect(mActionButtonsGenerator, &ActionButtonsGenerator::uiInteractionRequested, this, &MessageListView::uiInteractionRequested);

    mNewMessageIndicator->hide();

    mMessageListDelegate->setShowThreadContext(mMode != Mode::ThreadEditing);
    mMessageListDelegate->setEnableEmojiMenu(mMode != Mode::Moderation);
    setItemDelegate(mMessageListDelegate);

    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &MessageListView::slotVerticalScrollbarChanged);
    connect(mNewMessageIndicator, &NewMessageIndicator::moveToBottom, this, &MessageListView::maybeScrollToBottom);

    // ensure the scrolling behavior isn't jumpy
    // we always single step by roughly one line
    const auto lineHeight = fontMetrics().height() + 10;
    verticalScrollBar()->setSingleStep(lineHeight);
    // the page step depends on the height of the viewport and needs to be reset when the range changes
    // as Qt would otherwise overwrite it internally. We apparently need a queued connection too to ensure our value is set
    connect(verticalScrollBar(), &QScrollBar::rangeChanged, this, &MessageListView::updateVerticalPageStep, Qt::QueuedConnection);
    updateVerticalPageStep();
    connect(mMessageListDelegate, &MessageListDelegate::showUserInfo, this, &MessageListView::slotShowUserInfo);
    connect(mMessageListDelegate, &MessageListDelegate::startPrivateConversation, this, &MessageListView::slotStartPrivateConversation);
    connect(mMessageListDelegate, &MessageListDelegate::updateView, this, &MessageListView::slotUpdateView);
    connect(mMessageListDelegate, &MessageListDelegate::replyToThread, this, &MessageListView::replyInThreadRequested);
    connect(this, &MessageListView::needToClearSizeHintCache, mMessageListDelegate, &MessageListDelegate::clearSizeHintCache);
    connect(mMessageListDelegate, &MessageListDelegate::translateMessage, this, &MessageListView::slotTranslateMessage);
#if HAVE_TEXT_TO_SPEECH
    connect(mMessageListDelegate, &MessageListDelegate::textToSpeech, this, &MessageListView::slotTextToSpeech);
    connect(mMessageListDelegate, &MessageListDelegate::stopTextToSpeech, this, &MessageListView::slotStopTextToSpeech);
#endif
#if HAVE_TEXT_TRANSLATOR
    // TranslatorEngineManager is a singleton and every MessageListView is connected to it,
    // so only react when the translated message is one of ours.
    connect(TranslatorEngineManager::self(), &TranslatorEngineManager::translateDone, this, [this](const QByteArray &messageId, const QString &result) {
        if (auto messageModel = qobject_cast<MessagesModel *>(model()); messageModel && messageModel->indexForMessage(messageId).isValid()) {
            messageModel->changeLocalTranslation(messageId, result);
        }
    });
    connect(TranslatorEngineManager::self(), &TranslatorEngineManager::translateFailed, this, [this](const QByteArray &messageId, const QString &errorStr) {
        if (const auto messageModel = qobject_cast<MessagesModel *>(model()); messageModel && messageModel->indexForMessage(messageId).isValid()) {
            KMessageBox::error(this, errorStr, i18nc("@title:window", "Translator Error"));
        }
    });
#endif
}

MessageListView::~MessageListView() = default;

void MessageListView::wheelEvent(QWheelEvent *e)
{
    const int y = e->angleDelta().y();
    if (y > 0) {
        if (verticalScrollBar()->value() <= 1) {
            Q_EMIT loadHistoryRequested();
        }
    }
    MessageListViewBase::wheelEvent(e);
}

void MessageListView::resizeEvent(QResizeEvent *e)
{
    MessageListViewBase::resizeEvent(e);
    repositionNewMessageIndicator();
}

void MessageListView::paintEvent(QPaintEvent *e)
{
    QPainter p(viewport());
    if (mRoom && mRoom->encrypted()) {
        p.drawPixmap(width() - mEncryptedRoomBackground.width(), height() - mEncryptedRoomBackground.height(), mEncryptedRoomBackground);
    }
    // "msgs" can be missing or stale (e.g. a room restored from the local database), so trust the model
    // when it already has messages.
    if (mRoom && (mRoom->numberMessages() == 0) && (!model() || model()->rowCount() == 0)) {
        QFont font = p.font();
        font.setItalic(true);
        p.setFont(font);
        if (mRoom->channelType() == Room::RoomType::Direct) {
            p.drawText(QRect(0, 0, width(), height()), Qt::AlignHCenter | Qt::AlignTop, i18n("You have joined a new direct message"));
        } else {
            p.drawText(QRect(0, 0, width(), height()), Qt::AlignHCenter | Qt::AlignTop, i18n("Start of conversation"));
        }
    } else {
        QListView::paintEvent(e);
    }
}

void MessageListView::slotUpdateView()
{
    // A message-style switch (Compact/Normal/Cozy) recreates the layout and clears the delegate's
    // size-hint cache in switchMessageLayout(), but without a relayout the view keeps the previous
    // style's row geometry until an unrelated event (scroll/resize/new message) triggers one.
    // Remeasure here so the switch takes effect immediately. (A colour-scheme refresh also arrives
    // via this slot and harmlessly relayouts.)
    scheduleDelayedItemsLayout();
    viewport()->update();
}

void MessageListView::slotLastSeenChanged()
{
    // The "unread messages" marker reserves a band of vertical space at the top of the row it
    // precedes, and that extra height is baked into the delegate's per-message size-hint cache
    // (keyed by message id only). When the room is marked read the marker disappears
    // (DisplayLastSeenMessage flips to false), but a plain repaint would keep the cached row
    // height and leave the band as dead space — the row stays tall. Drop the now-stale sizes and
    // relayout so the affected row shrinks back. Mark-as-read is infrequent, so clearing the
    // whole cache (rather than hunting the single boundary row) is a fine trade-off.
    mMessageListDelegate->clearSizeHintCache();
    scheduleDelayedItemsLayout();
}

void MessageListView::setRoom(Room *room)
{
    if (mRoom) {
        disconnect(mRoom, &Room::lastSeenChanged, this, &MessageListView::slotLastSeenChanged);
        disconnect(mRoom, &Room::unreadChanged, this, &MessageListView::updateNewMessageIndicatorVisibility);
        mMessageListDelegate->clearSelection();
    }
    mRoom = room;
    if (mRoom) {
        connect(mRoom, &Room::lastSeenChanged, this, &MessageListView::slotLastSeenChanged);
        connect(mRoom, &Room::unreadChanged, this, &MessageListView::updateNewMessageIndicatorVisibility);
    }
    updateNewMessageIndicatorVisibility();
}

void MessageListView::slotVerticalScrollbarChanged(int value)
{
    if (value == 0) {
        Q_EMIT loadHistoryRequested();
        // Perhaps finding a better method.
        verticalScrollBar()->setValue(1); // If we are at 0 we can't continue to load history
    }
    updateNewMessageIndicatorVisibility();
    if (mNewMessageIndicator->isVisible()) {
        repositionNewMessageIndicator();
    }
}

void MessageListView::updateNewMessageIndicatorVisibility()
{
    return; // TODO reactivate when all is ok

    const auto *vbar = verticalScrollBar();
    const bool notAtBottom = vbar->value() < vbar->maximum();
    const bool hasUnread = mRoom && (mRoom->unread() > 0);
    qCDebug(RUQOLA_NEWMESSAGEINDICATOR_WIDGETS_LOG) << "MessageListView::updateNewMessageIndicatorVisibility" << " hasUnread " << hasUnread << " notAtBottom"
                                                    << notAtBottom;
    const bool shouldShow = notAtBottom && hasUnread;
    if (shouldShow && !mNewMessageIndicator->isVisible()) {
        repositionNewMessageIndicator();
        mNewMessageIndicator->showNewMessageIndicator(true);
        mNewMessageIndicator->raise();
    } else if (!shouldShow && mNewMessageIndicator->isVisible()) {
        mNewMessageIndicator->showNewMessageIndicator(false);
    }
}

void MessageListView::repositionNewMessageIndicator()
{
    qCDebug(RUQOLA_NEWMESSAGEINDICATOR_WIDGETS_LOG) << "MessageListView::repositionNewMessageIndicator";
    mNewMessageIndicator->adjustSize();
    const QSize vSize = viewport()->size();
    const QSize iSize = mNewMessageIndicator->sizeHint();
    const int margin = 8;
    const int x = (vSize.width() - iSize.width()) / 2;
    const int y = vSize.height() - iSize.height() - margin;
    mNewMessageIndicator->move(x, y);
}

void MessageListView::goToMessage(const QByteArray &messageId)
{
    auto messageModel = qobject_cast<MessagesModel *>(model());
    Q_ASSERT(messageModel);
    const QModelIndex index = messageModel->indexForMessage(messageId);
    if (index.isValid()) {
        scrollTo(index);
    } else {
        qCWarning(RUQOLAWIDGETS_LOG) << "Message not found:" << messageId;
    }
}

void MessageListView::setChannelSelected(Room *room)
{
    auto oldModel = qobject_cast<MessagesModel *>(model());
    if (oldModel) {
        oldModel->deactivate();
    }
    if (!room || !mCurrentRocketChatAccount) {
        setRoom(nullptr);
        QListView::setModel(nullptr);
        return;
    }
    setRoom(room);
    TextUtils::TextUtilsBlockCodeManager::self()->clear();
    const QByteArray roomId = room->roomId();
    mCurrentRocketChatAccount->switchingToRoom(roomId);
    MessagesModel *model = mCurrentRocketChatAccount->messageModelForRoom(roomId);
    if (!model) {
        qCWarning(RUQOLAWIDGETS_LOG) << "No model for room" << roomId;
        QListView::setModel(nullptr);
        return;
    }
    setModel(model);
    model->activate();
}

void MessageListView::setModel(QAbstractItemModel *newModel)
{
    const QAbstractItemModel *oldModel = QListView::model();
    if (newModel == oldModel) {
        return;
    }
    if (oldModel) {
        disconnect(oldModel, nullptr, this, nullptr);
    }
    QListView::setModel(newModel);
    if (!newModel) {
        return;
    }
    connect(newModel, &QAbstractItemModel::rowsAboutToBeInserted, this, &MessageListView::checkIfAtBottom);
    connect(newModel, &QAbstractItemModel::rowsAboutToBeRemoved, this, &MessageListView::checkIfAtBottom);
    connect(newModel, &QAbstractItemModel::modelAboutToBeReset, this, &MessageListView::checkIfAtBottom);
    // Connect to rangeChanged rather than rowsInserted/rowsRemoved/modelReset.
    // This way it also catches the case of an item changing height (e.g. after async image loading)
    disconnect(verticalScrollBar(), &QScrollBar::rangeChanged, this, &MessageListView::maybeScrollToBottom);
    connect(verticalScrollBar(), &QScrollBar::rangeChanged, this, &MessageListView::maybeScrollToBottom);

    connect(newModel, &QAbstractItemModel::rowsInserted, this, &MessageListView::modelChanged);
    connect(newModel, &QAbstractItemModel::rowsRemoved, this, &MessageListView::modelChanged);
    connect(newModel, &QAbstractItemModel::modelReset, this, &MessageListView::modelChanged);
    // Clear document cache when message is updated otherwise image description is not up to date
    connect(newModel, &QAbstractItemModel::dataChanged, this, [this](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
        if (roles.contains(MessagesModel::OriginalMessageOrAttachmentDescription) || roles.contains(MessagesModel::LocalTranslation)
            || roles.contains(MessagesModel::ShowTranslatedMessage)) {
            const Message *message = topLeft.data(MessagesModel::MessagePointer).value<Message *>();
            if (message) {
                mMessageListDelegate->removeMessageCache(message);
                if (roles.contains(MessagesModel::LocalTranslation) || roles.contains(MessagesModel::ShowTranslatedMessage)) {
                    mCurrentRocketChatAccount->addMessageToDataBase(mRoom->roomId(), *message);
                }
            }
        } else if (roles.contains(MessagesModel::DisplayUrlPreview) || roles.contains(MessagesModel::DisplayAttachment)) {
            const Message *message = topLeft.data(MessagesModel::MessagePointer).value<Message *>();
            if (message) {
                mMessageListDelegate->removeSizeHintCache(message->messageId());
                mCurrentRocketChatAccount->addMessageToDataBase(mRoom->roomId(), *message);
            }
        } else if (roles.contains(MessagesModel::Attachments) || roles.contains(MessagesModel::Urls)) {
            // An attachment or url-preview image was downloaded asynchronously: its size is now known, so
            // the cached size hint (computed while the image was still downloading) is stale and must be dropped.
            const Message *message = topLeft.data(MessagesModel::MessagePointer).value<Message *>();
            if (message) {
                mMessageListDelegate->removeSizeHintCache(message->messageId());
            }
        }
    });

    scrollToBottom();
}

void MessageListView::handleKeyPressEvent(QKeyEvent *ev)
{
    const int key = ev->key();
    if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_PageDown || key == Qt::Key_PageUp) {
        // QListView/QAIV PageUp/PageDown moves the current item, first inside visible bounds
        // before it triggers scrolling around. Let's just let the scrollarea handle it,
        // since we don't show the current item.
        QAbstractScrollArea::keyPressEvent(ev);
        ev->accept();
    } else if (ev->modifiers() & Qt::ControlModifier) {
        if (key == Qt::Key_Home) {
            scrollToTop();
            ev->accept();
        } else if (key == Qt::Key_End) {
            scrollToBottom();
            ev->accept();
        }
    }
}

void MessageListView::createTranslorMenu()
{
#if HAVE_TEXT_TRANSLATOR
    if (!mTranslatorMenu) {
        mTranslatorMenu = new TextTranslator::TranslatorMenu(this);
        connect(mTranslatorMenu, &TextTranslator::TranslatorMenu::translate, this, &MessageListView::slotTranslate);
        connect(Ruqola::self(), &Ruqola::translatorMenuChanged, this, [this]() {
            TranslatorEngineManager::self()->translatorConfigChanged();
            mTranslatorMenu->updateMenu();
        });
    }
#endif
}

void MessageListView::createEmojiWidgetAction(QMenu *menu, const QModelIndex &index)
{
    auto emojiWidgetAction = new TextEmoticonsWidgets::EmoticonWidgetAction(menu);
    const Message *message = index.data(MessagesModel::MessagePointer).value<Message *>();
    const QByteArray messageId = message->messageId();
    connect(emojiWidgetAction, &TextEmoticonsWidgets::EmoticonWidgetAction::insertEmojiIdentifier, this, [this, messageId](const QString &identifier) {
        mCurrentRocketChatAccount->reactOnMessage(messageId, identifier, true /*add*/);
    });
    connect(emojiWidgetAction, &TextEmoticonsWidgets::EmoticonWidgetAction::selectEmoji, this, [this, messageId]() {
        auto emoticonMenuWidget = new EmoticonMenuWidget(this);
        emoticonMenuWidget->setWindowFlag(Qt::Popup);
        emoticonMenuWidget->setAttribute(Qt::WA_DeleteOnClose);
        emoticonMenuWidget->setCurrentRocketChatAccount(mCurrentRocketChatAccount);
        emoticonMenuWidget->forceLineEditFocus();
        RoomUtil::positionPopup(QCursor::pos(), this, emoticonMenuWidget);
        emoticonMenuWidget->show();
        connect(emoticonMenuWidget, &EmoticonMenuWidget::insertEmojiIdentifier, this, [this, messageId](const QString &id) {
            mCurrentRocketChatAccount->reactOnMessage(messageId, id, true /*add*/);
        });
    });
    menu->addAction(emojiWidgetAction);
    menu->addSeparator();
}

void MessageListView::contextMenuEvent(QContextMenuEvent *event)
{
    const QModelIndex index = indexAt(event->pos());
    if (!index.isValid()) {
        if (Ruqola::self()->debug()) {
            QMenu menu(this);
            addDebugMenu(menu, index);
            menu.exec(event->globalPos());
        }
        return;
    }

    auto options = listViewOptions();
    options.rect = visualRect(index);
    options.index = index;
    MessageListDelegate::MenuInfo info;
    info.editMode = (mMode == Mode::Editing);
    info.globalPos = event->globalPos();
    info.pos = viewport()->mapFromGlobal(event->globalPos());
    info.roomType = mRoom ? mRoom->channelType() : Room::RoomType::Unknown;
    if (mMessageListDelegate->contextMenu(options, index, info)) {
        return;
    }
    const Message *message = index.data(MessagesModel::MessagePointer).value<Message *>();
    if (!message || !mCurrentRocketChatAccount) {
        return;
    }

    const auto messageType = index.data(MessagesModel::MessageType).value<Message::MessageType>();
    const bool isSystemMessage = (messageType == Message::EncryptedText && !message->hasDescriptedContent()) || (messageType == Message::System)
        || (messageType == Message::Information);
    QMenu menu(this);
    if (isSystemMessage) {
        if (Ruqola::self()->debug()) {
            addDebugMenu(menu, index);
            menu.exec(event->globalPos());
        }
        return;
    }
    const bool offline = mCurrentRocketChatAccount ? mCurrentRocketChatAccount->offlineMode() : false;
    if ((mMode == Mode::ThreadEditing || mMode == Mode::Editing) && !offline) {
        createEmojiWidgetAction(&menu, index);
    }

    const bool isVideoConferenceMessage = messageType == Message::VideoConference;
    mMessageListDelegate->attachmentContextMenu(options, index, info, &menu);
    const bool isNotOwnerOfMessage = (index.data(MessagesModel::UserId).toByteArray() != mCurrentRocketChatAccount->userId());

    auto copyAction = new QAction(&menu);
    copyAction->setIcon(QIcon::fromTheme(u"edit-copy"_s));
    if (hasSelection()) {
        copyAction->setText(i18nc("@action", "Copy Selection"));
    } else {
        copyAction->setText(i18nc("@action", "Copy Message"));
    }
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, this, [this, index]() {
        copyMessageToClipboard(index);
    });
    QAction *setPinnedMessage = nullptr;
    if (!offline && mCurrentRocketChatAccount->ruqolaServerConfig()->allowMessagePinningEnabled() && mRoom && mRoom->allowToPinMessage()) {
        const bool isPinned = index.data(MessagesModel::Pinned).toBool();
        setPinnedMessage = new QAction(QIcon::fromTheme(u"pin"_s), isPinned ? i18nc("@action", "Unpin Message") : i18nc("@action", "Pin Message"), &menu);
        connect(setPinnedMessage, &QAction::triggered, this, [this, isPinned, index]() {
            slotSetPinnedMessage(index, isPinned);
        });
    }
    QAction *setAsFavoriteAction = nullptr;
    if (!offline && mCurrentRocketChatAccount->ruqolaServerConfig()->allowMessageStarringEnabled()) {
        const bool isStarred = index.data(MessagesModel::Starred).toBool();
        setAsFavoriteAction =
            new QAction(QIcon::fromTheme(u"favorite"_s), isStarred ? i18nc("@action", "Remove as Favorite") : i18nc("@action", "Set as Favorite"), &menu);
        connect(setAsFavoriteAction, &QAction::triggered, this, [this, isStarred, index]() {
            slotSetAsFavorite(index, isStarred);
        });
    }
    QAction *deleteAction = nullptr;
    if (!offline && index.data(MessagesModel::CanDeleteMessage).toBool()) {
        deleteAction = new QAction(QIcon::fromTheme(u"edit-delete"_s), i18nc("@action", "Delete"), &menu);
        connect(deleteAction, &QAction::triggered, this, [this, index]() {
            slotDeleteMessage(index);
        });
    }
#if 0
    auto selectAllAction = new QAction(QIcon::fromTheme(u"edit-select-all"_s), i18nc("@action", "Select All"), &menu);
    selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(selectAllAction, &QAction::triggered, this, [this, index]() {
        slotSelectAll(index);
    });
#endif

    auto markMessageAsUnReadAction = new QAction(QIcon::fromTheme(u"checkmark-symbolic"_s), i18nc("@action", "Mark Message As Unread"), &menu);
    connect(markMessageAsUnReadAction, &QAction::triggered, this, [this, index]() {
        slotMarkMessageAsUnread(index);
    });

    auto showFullThreadAction = new QAction(i18nc("@action", "Show Full Thread"), &menu);
    connect(showFullThreadAction, &QAction::triggered, this, [this, index]() {
        slotShowFullThread(index);
    });

    auto editAction = new QAction(QIcon::fromTheme(u"document-edit"_s), i18nc("@action", "Edit"), &menu);
    connect(editAction, &QAction::triggered, this, [this, index]() {
        slotEditMessage(index);
    });

    auto quoteAction = new QAction(QIcon::fromTheme(u"format-text-blockquote"_s), i18nc("@action", "Quote"), &menu);
    connect(quoteAction, &QAction::triggered, this, [this, index]() {
        slotQuoteMessage(index);
    });

    auto readReceiptAction = new QAction(i18nc("@action", "Read Receipts"), &menu);
    connect(readReceiptAction, &QAction::triggered, this, [this, index]() {
        slotReadReceiptsMessage(index);
    });

    auto copyLinkToMessageAction = new QAction(QIcon::fromTheme(u"edit-copy"_s), i18nc("@action", "Copy Link To Message"), &menu);
    connect(copyLinkToMessageAction, &QAction::triggered, this, [this, index]() {
        slotCopyLinkToMessage(index);
    });

    auto forwardMessageAction = new QAction(QIcon::fromTheme(u"mail-forward-symbolic"_s), i18nc("@action", "Forward Message"), &menu);
    connect(forwardMessageAction, &QAction::triggered, this, [this, index]() {
        slotForwardMessage(index);
    });

    const QString threadMessageId = index.data(MessagesModel::ThreadMessageId).toString();
    const bool messageIsFollowing = threadMessageId.isEmpty()
        ? (message->replies() && message->replies()->replies().contains(mCurrentRocketChatAccount->userId()))
        : index.data(MessagesModel::ThreadMessageFollowed).toBool();

    const auto followingToMessageAction = new QAction(messageIsFollowing ? QIcon::fromTheme(u"notifications-disabled"_s) : QIcon::fromTheme(u"notifications"_s),
                                                      messageIsFollowing ? i18nc("@action", "Unfollow Message") : i18nc("@action", "Follow Message"),
                                                      &menu);
    connect(followingToMessageAction, &QAction::triggered, this, [this, index, messageIsFollowing]() {
        slotFollowMessage(index, messageIsFollowing);
    });

    auto copyUrlAction = [&]() -> QAction * {
        auto options = listViewOptions();
        options.rect = visualRect(index);
        options.index = index;
        const QString url = mMessageListDelegate->urlAt(options, index, viewport()->mapFromGlobal(event->globalPos()));
        if (url.isEmpty() || url.startsWith("ruqola:/"_L1) || url.startsWith(TextUtils::TextUtilsSyntaxHighlighter::copyHref())) {
            return nullptr;
        }
        auto action = new QAction(QIcon::fromTheme(u"edit-copy"_s), i18nc("@action", "Copy URL"), &menu);
        connect(action, &QAction::triggered, this, [url]() {
            QGuiApplication::clipboard()->setText(url);
        });
        return action;
    }();

    auto userInfoActions = [&]() -> QList<QAction *> {
        QList<QAction *> listActions;
        auto options = listViewOptions();
        options.rect = visualRect(index);
        options.index = index;
        QString url = mMessageListDelegate->urlAt(options, index, viewport()->mapFromGlobal(event->globalPos()));
        if (url.isEmpty()) {
            return {};
        }
        if (url.startsWith("ruqola:/user/"_L1)) {
            url.remove("ruqola:/user/"_L1);
            if (!Utils::validUser(url)) {
                return {};
            }
        } else {
            return {};
        }
        auto action = new QAction(QIcon::fromTheme(u"documentinfo"_s), i18nc("@action", "User Info"), &menu);
        connect(action, &QAction::triggered, this, [url, this]() {
            slotShowUserInfo(url);
        });
        listActions.append(action);
        if (info.editMode) {
            if (info.roomType != Room::RoomType::Direct) {
                if (mCurrentRocketChatAccount->hasPermission(u"create-d")) {
                    auto startPrivateConversationAction =
                        new QAction(QIcon::fromTheme(u"document-send-symbolic"_s), i18nc("@action", "Start a Private Conversation"), &menu);
                    connect(startPrivateConversationAction, &QAction::triggered, this, [this, url]() {
                        slotStartPrivateConversation(url);
                    });
                    auto separator = new QAction(&menu);
                    separator->setSeparator(true);
                    listActions.append(separator);
                    listActions.append(startPrivateConversationAction);
                }
            }
        }
        return listActions;
    }();

    auto threadInfoActions = [&]() -> QList<QAction *> {
        QList<QAction *> listActions;
        if (mCurrentRocketChatAccount->ruqolaServerConfig()->threadsEnabled()) {
            const QString threadMessageId = index.data(MessagesModel::ThreadMessageId).toString();
            const int threadMessageCount = index.data(MessagesModel::ThreadCount).toInt();
            if (!threadMessageId.isEmpty() || threadMessageCount > 0) {
                auto separator = new QAction(&menu);
                separator->setSeparator(true);
                listActions.append(separator);
                listActions.append(showFullThreadAction);
            }
            if (!listActions.isEmpty()) {
                auto separator = new QAction(&menu);
                separator->setSeparator(true);
                listActions.append(separator);
            }
        }

        return listActions;
    }();

    switch (mMode) {
    case Mode::Editing: {
        if (!offline) {
            auto startDiscussion = new QAction(i18nc("@action", "Start a Discussion"), &menu);
            connect(startDiscussion, &QAction::triggered, this, [this, index]() {
                slotStartDiscussion(index);
            });
            menu.addAction(startDiscussion);
            menu.addSeparator();
            if (!message->isEncryptedMessage()) {
                auto replyInThreadAction = new QAction(QIcon::fromTheme(u"mail-replied-symbolic"_s), i18nc("@action", "Reply in Thread"), &menu);
                connect(replyInThreadAction, &QAction::triggered, this, [this, index]() {
                    slotReplyInThread(index);
                });
                menu.addAction(replyInThreadAction);
                for (auto action : std::as_const(threadInfoActions)) {
                    menu.addAction(action);
                }
            }

            if (!isVideoConferenceMessage) {
                menu.addAction(quoteAction);
            }
            menu.addSeparator();
            if (setPinnedMessage) {
                menu.addAction(setPinnedMessage);
            }
            if (setAsFavoriteAction) {
                menu.addAction(setAsFavoriteAction);
            }
            menu.addSeparator();

            if (!isVideoConferenceMessage && index.data(MessagesModel::CanEditMessage).toBool()) {
                menu.addAction(editAction);
                menu.addSeparator();
            }
            menu.addAction(copyAction);
            if (copyUrlAction) {
                menu.addAction(copyUrlAction);
            }
            if (!message->isEncryptedMessage()) {
                menu.addAction(copyLinkToMessageAction);
            }
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()) {
                menu.addAction(forwardMessageAction);
                menu.addSeparator();
                // menu.addAction(selectAllAction);
            }

            menu.addSeparator();
            if (isNotOwnerOfMessage) {
                menu.addAction(markMessageAsUnReadAction);
            }

            menu.addSeparator();
            menu.addAction(followingToMessageAction);

#if HAVE_TEXT_TRANSLATOR
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()) {
                createTranslorMenu();
                if (!mTranslatorMenu->isEmpty()) {
                    menu.addSeparator();
                    mTranslatorMenu->setModelIndex(index);
                    menu.addMenu(mTranslatorMenu->menu());
                }
            }
#endif

            if (deleteAction) {
                menu.addSeparator();
                menu.addAction(deleteAction);
            }
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()
                && ((mCurrentRocketChatAccount->hasAutotranslateSupport() && mRoom && mRoom->autoTranslate() && !mRoom->autoTranslateLanguage().isEmpty())
                    || !message->localTranslation().isEmpty())) {
                createSeparator(menu);
                const bool isTranslated = message->showTranslatedMessage();
                auto translateAction = new QAction(isTranslated ? i18nc("@action", "Show Original Message") : i18nc("@action", "Translate Message"), &menu);
                connect(translateAction, &QAction::triggered, this, [index, isTranslated]() {
                    slotTranslateMessage(index, !isTranslated);
                });
                menu.addAction(translateAction);
            }
        }
        break;
    }
    case Mode::ThreadEditing: {
        if (!offline) {
            if (setPinnedMessage) {
                menu.addAction(setPinnedMessage);
            }
            if (setAsFavoriteAction) {
                menu.addAction(setAsFavoriteAction);
            }

            if (!isVideoConferenceMessage) {
                menu.addSeparator();
                menu.addAction(quoteAction);
            }
            menu.addSeparator();
            menu.addAction(copyAction);
            if (copyUrlAction) {
                menu.addAction(copyUrlAction);
            }
            if (!message->isEncryptedMessage()) {
                menu.addAction(copyLinkToMessageAction);
            }
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()) {
                menu.addAction(forwardMessageAction);
                menu.addSeparator();
                // menu.addAction(selectAllAction);
            }
            if (isNotOwnerOfMessage) {
                menu.addAction(markMessageAsUnReadAction);
                menu.addSeparator();
            }
            if (!isVideoConferenceMessage && index.data(MessagesModel::CanEditMessage).toBool()) {
                menu.addSeparator();
                menu.addAction(editAction);
            }
#if HAVE_TEXT_TRANSLATOR
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()) {
                createTranslorMenu();
                if (!mTranslatorMenu->isEmpty()) {
                    menu.addSeparator();
                    mTranslatorMenu->setModelIndex(index);
                    menu.addMenu(mTranslatorMenu->menu());
                }
            }
#endif
            if (deleteAction) {
                menu.addSeparator();
                menu.addAction(deleteAction);
            }
            if (!isVideoConferenceMessage && !message->isEncryptedMessage()
                && ((mCurrentRocketChatAccount->hasAutotranslateSupport() && mRoom && mRoom->autoTranslate() && !mRoom->autoTranslateLanguage().isEmpty())
                    || !message->localTranslation().isEmpty())) {
                createSeparator(menu);
                const bool isTranslated = message->showTranslatedMessage();
                auto translateAction = new QAction(isTranslated ? i18nc("@action", "Show Original Message") : i18nc("@action", "Translate Message"), &menu);
                connect(translateAction, &QAction::triggered, this, [index, isTranslated]() {
                    slotTranslateMessage(index, !isTranslated);
                });
                menu.addAction(translateAction);
            }
        }
        break;
    }
    case Mode::Moderation: {
        auto showReportInfo = new QAction(i18nc("@action", "View Reports"), &menu); // Add icon
        const QByteArray messageId = message->messageId();
        connect(showReportInfo, &QAction::triggered, this, [this, messageId]() {
            const auto job = new RocketChatRestApi::ModerationReportsJob(this);
            job->setMessageId(messageId);
            mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
            connect(job, &RocketChatRestApi::ModerationReportsJob::moderationReportsDone, this, [this](const QJsonObject &obj) {
                ModerationReportInfos infos;
                infos.parseModerationReportInfos(obj);
                slotShowReportInfo(infos);
            });
            if (!job->start()) {
                qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start ModerationReportsJob job";
            }
        });
        menu.addAction(showReportInfo);
        menu.addSeparator();
        if (copyUrlAction) {
            menu.addAction(copyUrlAction);
        }
        menu.addSeparator();
        // menu.addAction(selectAllAction);
        // menu.addSeparator();
        auto dismissReports = new QAction(i18nc("@action", "Dismiss Reports"), &menu); // Add icon

        connect(dismissReports, &QAction::triggered, this, [this, messageId]() {
            const auto job = new RocketChatRestApi::ModerationDismissReportsJob(this);
            job->setMessageId(messageId);
            mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
            connect(job, &RocketChatRestApi::ModerationDismissReportsJob::moderationDismissReportsDone, this, []() {
                // TODO
                qDebug() << " RocketChatRestApi::ModerationDismissReportsJob::moderationDismissReportsDone ";
                // TODO update element!
            });
            if (!job->start()) {
                qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start ModerationDismissReportsJob job";
            }
        });
        menu.addAction(dismissReports);

        break;
    }
    case Mode::Viewing: {
#if 0
        if (setPinnedMessage) {
            menu.addAction(setPinnedMessage);
        }
#endif

        if (!offline && setAsFavoriteAction) {
            menu.addAction(setAsFavoriteAction);
            menu.addSeparator();
        }

        if (!threadInfoActions.isEmpty()) {
            menu.addSeparator();
            for (auto action : std::as_const(threadInfoActions)) {
                menu.addAction(action);
            }
        }

        menu.addAction(copyAction);
        if (copyUrlAction) {
            menu.addAction(copyUrlAction);
        }
        if (!message->isEncryptedMessage()) {
            menu.addAction(copyLinkToMessageAction);
        }

        if (!isVideoConferenceMessage && !message->isEncryptedMessage()) {
            menu.addAction(forwardMessageAction);
            menu.addSeparator();
            // menu.addAction(selectAllAction);
        }
#if 0
        createTranslorMenu();
        if (!mTranslatorMenu->isEmpty()) {
            menu.addSeparator();
            mTranslatorMenu->setModelIndex(index);
            menu.addMenu(mTranslatorMenu->menu());
        }
#endif
        menu.addSeparator();
        auto goToMessageAction = new QAction(i18nc("@action", "Go to Message"), &menu); // Add icon
        const QByteArray messageId = message->messageId();
        const QString messageDateTimeUtc = index.data(MessagesModel::DateTimeUtc).toString();
        connect(goToMessageAction, &QAction::triggered, this, [this, messageId, messageDateTimeUtc]() {
            Q_EMIT goToMessageRequested(messageId, messageDateTimeUtc);
        });
        menu.addAction(goToMessageAction);
        break;
    }
    }

    if (mMessageListDelegate->hasSelection()) {
        addTextPlugins(&menu, mMessageListDelegate->selectedText());
    }

    if (!offline && mMode != Mode::Moderation && isNotOwnerOfMessage) {
        createSeparator(menu);
        auto reportMessageAction = new QAction(QIcon::fromTheme(u"messagebox_warning"_s), i18nc("@action", "Report Message"), &menu);
        connect(reportMessageAction, &QAction::triggered, this, [this, index]() {
            slotReportMessage(index);
        });
        menu.addAction(reportMessageAction);
    }
    if (!userInfoActions.isEmpty()) {
        menu.addSeparator();
        for (auto action : std::as_const(userInfoActions)) {
            menu.addAction(action);
        }
    }
    if (mCurrentRocketChatAccount && mCurrentRocketChatAccount->hasMessageReadReceiptActiveModule()) {
        createSeparator(menu);
        menu.addAction(readReceiptAction);
    }
    if (Ruqola::self()->debug()) {
        addDebugMenu(menu, index);
    }
    if (!offline && mCurrentRocketChatAccount && mRoom) {
        ActionButton::FilterActionInfo filterInfo;
        filterInfo.buttonContext = ActionButton::ButtonContext::MessageAction;
        filterInfo.roomTypeFilter = ActionButtonUtil::convertRoomTypeToActionButtonRoomTypeFilter(mRoom);
        // TODO use roles too.
        const QList<ActionButton> actionButtons = mCurrentRocketChatAccount->actionButtonsManager()->actionButtonsFromFilterActionInfo(filterInfo);
        const QByteArray roomId = mRoom->roomId();
        mActionButtonsGenerator->generateMessageActionButtons(actionButtons, &menu, roomId, message->messageId());
    }

    if (!menu.actions().isEmpty()) {
        menu.exec(event->globalPos());
    }
}

void MessageListView::addDebugMenu(QMenu &menu, const QModelIndex &index)
{
    if (!mRoom) {
        return;
    }
    createSeparator(menu);
    if (index.isValid()) {
        auto debugMessageAction = new QAction(u"Dump Message"_s, &menu); // Don't translate it.
        connect(debugMessageAction, &QAction::triggered, this, [this, index]() {
            slotDebugMessage(index);
        });
        menu.addAction(debugMessageAction);
        createSeparator(menu);
        auto debugGeneratedTextMessageAction = new QAction(u"Show Generated Text"_s, &menu); // Don't translate it.
        connect(debugGeneratedTextMessageAction, &QAction::triggered, this, [this, index]() {
            slotShowGeneratedMessage(index);
        });
        menu.addAction(debugGeneratedTextMessageAction);
        createSeparator(menu);
    }
    auto debugRoomAction = new QAction(u"Dump Room"_s, &menu); // Don't translate it.
    connect(debugRoomAction, &QAction::triggered, this, [this]() {
        ShowDebugDialog d(this);
        d.setPlainText(QString::fromUtf8(Room::serialize(mRoom, false)));
        d.exec();
    });
    menu.addAction(debugRoomAction);
}

bool MessageListView::maybeStartDrag(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return mMessageListDelegate->maybeStartDrag(event, option, index);
}

bool MessageListView::mouseEvent(QMouseEvent *event, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    return mMessageListDelegate->mouseEvent(event, option, index);
}

void MessageListView::createSeparator(QMenu &menu)
{
    if (!menu.isEmpty()) {
        menu.addSeparator();
    }
}

void MessageListView::slotSelectAll(const QModelIndex &index)
{
    mMessageListDelegate->selectAll(listViewOptions(), index);
}

void MessageListView::slotTranslateMessage(const QModelIndex &index, bool checked)
{
    if (!index.isValid() || !index.model()) {
        return;
    }
    auto model = const_cast<QAbstractItemModel *>(index.model());
    model->setData(index, checked, MessagesModel::ShowTranslatedMessage);
}

void MessageListView::slotDebugMessage(const QModelIndex &index)
{
    const Message *message = index.data(MessagesModel::MessagePointer).value<Message *>();
    if (!message) {
        return;
    }
    ShowDebugDialog d(this);
    d.setPlainText(QString::fromUtf8(Message::serialize(*message, false)));
    d.exec();
}

void MessageListView::slotShowGeneratedMessage(const QModelIndex &index)
{
    const QString str = index.data(MessagesModel::MessageConvertedText).toString();
    ShowDebugDialog d(this);
    d.setPlainText(str);
    d.exec();
}

void MessageListView::setCurrentRocketChatAccount(RocketChatAccount *currentRocketChatAccount)
{
    mCurrentRocketChatAccount = currentRocketChatAccount;
    mMessageListDelegate->setRocketChatAccount(mCurrentRocketChatAccount);
    mActionButtonsGenerator->setCurrentRocketChatAccount(mCurrentRocketChatAccount);
}

void MessageListView::slotFollowMessage(const QModelIndex &index, bool messageIsFollowing)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    if (messageIsFollowing) {
        auto job = new RocketChatRestApi::UnFollowMessageJob(this);
        job->setMessageId(messageId);
        mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
        if (!job->start()) {
            qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start UnFollowMessageJob job";
        }
    } else {
        auto job = new RocketChatRestApi::FollowMessageJob(this);
        job->setMessageId(messageId);
        mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
        if (!job->start()) {
            qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start FollowMessageJob job";
        }
    }
}

void MessageListView::slotCopyLinkToMessage(const QModelIndex &index)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    const QString permalink = generatePermalink(QString::fromLatin1(messageId));
    QClipboard *clip = QApplication::clipboard();
    clip->setText(permalink, QClipboard::Clipboard);
}

void MessageListView::slotForwardMessage(const QModelIndex &index)
{
    const QPointer<ForwardMessageDialog> dlg = new ForwardMessageDialog(mCurrentRocketChatAccount, this);
    if (dlg->exec()) {
        const QList<QByteArray> identifiers = dlg->channelIdentifiers();
        const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
        auto job = new RocketChatRestApi::PostMessageJob(this);
        job->setText(u"[ ](%1)\n"_s.arg(generatePermalink(QString::fromLatin1(messageId))));
        job->setRoomIds(identifiers);
        mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
        if (!job->start()) {
            qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start PostMessageJob job";
        }
    }
    delete dlg;
}

QString MessageListView::generatePermalink(const QString &messageId) const
{
    if (!mRoom) {
        return {};
    }
    QString permalink = mCurrentRocketChatAccount->serverUrl() + u'/' + RoomUtil::generatePermalink(messageId, mRoom->name(), mRoom->channelType());
    if (!permalink.startsWith("https://"_L1)) {
        permalink.prepend("https://"_L1);
    }
    return permalink;
}

void MessageListView::slotReadReceiptsMessage(const QModelIndex &index)
{
    if (!mCurrentRocketChatAccount) {
        return;
    }
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    ShowReadReceiptsDialog dlg(mCurrentRocketChatAccount, this);
    dlg.setMessageId(messageId);
    dlg.exec();
}

void MessageListView::slotQuoteMessage(const QModelIndex &index)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    QString text = index.data(MessagesModel::OriginalMessage).toString();
    const QString permalink = generatePermalink(QString::fromLatin1(messageId));
    // qDebug() << " permalink " << permalink;
    if (text.length() > 80) {
        text = text.left(80) + u"..."_s;
    }
    Q_EMIT quoteMessageRequested(permalink, text);
}

void MessageListView::slotEditMessage(const QModelIndex &index)
{
    const QString text = index.data(MessagesModel::OriginalMessageOrAttachmentDescription).toString();
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    Q_EMIT editMessageRequested(messageId, text);
}

void MessageListView::slotShowFullThread(const QModelIndex &index)
{
    const Message *message = index.data(MessagesModel::MessagePointer).value<Message *>();
    if (!message || !mCurrentRocketChatAccount) {
        return;
    }
    const QByteArray threadMessageId = message->threadMessageId();
    QString threadMessagePreview = index.data(MessagesModel::ThreadMessagePreview).toString();
    const bool threadIsFollowing = threadMessageId.isEmpty()
        ? (message->replies() && message->replies()->replies().contains(mCurrentRocketChatAccount->userId()))
        : index.data(MessagesModel::ThreadMessageFollowed).toBool();
    QByteArray messageId = threadMessageId;
    if (threadMessageId.isEmpty()) {
        messageId = message->messageId();
        if (threadMessagePreview.isEmpty()) {
            threadMessagePreview = index.data(MessagesModel::MessageConvertedText).toString();
        }
    }
    auto dlg = new ThreadMessageDialog(mCurrentRocketChatAccount, Ruqola::self()->parentWidget());
    ThreadMessageWidget::ThreadMessageInfo info;
    info.threadMessageId = std::move(messageId);
    info.threadMessagePreview = std::move(threadMessagePreview);
    info.threadIsFollowing = threadIsFollowing;
    info.room = mRoom;
    const Message tm = index.data(MessagesModel::ThreadMessage).value<Message>();
    info.messageThread = tm;
    dlg->setThreadMessageInfo(info);
    dlg->show();
}

void MessageListView::slotMarkMessageAsUnread(const QModelIndex &index)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();

    auto job = new RocketChatRestApi::MarkRoomAsUnReadJob(this);
    job->setObjectId(messageId);
    job->setUnReadObject(RocketChatRestApi::MarkRoomAsUnReadJob::MarkAsUnReadObject::FromMessage);
    mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
    if (!job->start()) {
        qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start markMessageAsUnReadFrom job";
    }
}

void MessageListView::slotDeleteMessage(const QModelIndex &index)
{
    if (KMessageBox::ButtonCode::PrimaryAction
        == KMessageBox::questionTwoActions(this,
                                           i18n("Do you want to delete this message?"),
                                           i18nc("@title", "Delete Message"),
                                           KStandardGuiItem::del(),
                                           KStandardGuiItem::cancel())) {
        const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();

        auto job = new RocketChatRestApi::DeleteMessageJob(this);
        mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
        job->setRoomId(mRoom->roomId());
        job->setMessageId(messageId);
        if (!job->start()) {
            qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start deleteMessage job";
        }
    }
}

void MessageListView::slotTextToSpeech(const QModelIndex &index)
{
#if HAVE_TEXT_TO_SPEECH
    if (!mCurrentRocketChatAccount || !mRoom) {
        return;
    }
    const auto messageType = index.data(MessagesModel::MessageType).value<Message::MessageType>();
    if (messageType != Message::VideoConference) {
        QString message = mMessageListDelegate->selectedText();
        if (message.isEmpty()) {
            message = index.data(MessagesModel::OriginalMessage).toString();
        }
        if (!message.isEmpty()) {
            const QString accountName = mCurrentRocketChatAccount->accountName();
            TextToSpeechEnqueueInfo info;
            info.setAccountName(accountName);
            info.setMessageId(index.data(MessagesModel::MessageId).toByteArray());
            info.setRoomId(mRoom->roomId());

            // The info is stored by the widget which owns the speech synthesizer,
            // as it must be done for each enqueued text (see TextToSpeechEnqueueUtils).
            if (!Ruqola::self()->accountManager()->textToSpeechEnqueueManager()->contains(info)) {
                Q_EMIT textToSpeech(message, info);
            }
        }
    }
#endif
}

void MessageListView::slotReportMessage(const QModelIndex &index)
{
    const QPointer<ReportMessageDialog> dlg = new ReportMessageDialog(this);
    const QString message = index.data(MessagesModel::OriginalMessage).toString();
    dlg->setPreviewMessage(message);
    if (dlg->exec()) {
        const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
        auto job = new RocketChatRestApi::ReportMessageJob(this);
        mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
        job->setMessageId(messageId);
        job->setReportMessage(dlg->message());
        if (!job->start()) {
            qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start reportMessage job";
        }
    }
    delete dlg;
}

void MessageListView::slotSetAsFavorite(const QModelIndex &index, bool isStarred)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();

    auto job = new RocketChatRestApi::StarMessageJob(this);
    mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
    job->setMessageId(messageId);
    job->setStarMessage(!isStarred);
    if (!job->start()) {
        qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start starMessage job";
    }
}

void MessageListView::slotSetPinnedMessage(const QModelIndex &index, bool isPinned)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();

    auto job = new RocketChatRestApi::PinMessageJob(this);
    mCurrentRocketChatAccount->restApi()->initializeRestApiJob(job);
    job->setMessageId(messageId);
    job->setPinMessage(!isPinned);
    if (!job->start()) {
        qCDebug(RUQOLAWIDGETS_LOG) << "Impossible to start PinMessageJob";
    }
}

void MessageListView::slotStartPrivateConversation(const QString &userName)
{
    Q_EMIT createPrivateConversation(userName);
}

void MessageListView::slotStartDiscussion(const QModelIndex &index)
{
    const QString message = index.data(MessagesModel::OriginalMessage).toString();
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    Q_EMIT createNewDiscussion(messageId, message);
}

bool MessageListView::hasSelection() const
{
    return mMessageListDelegate->hasSelection();
}

QString MessageListView::selectedText(const QModelIndex &index)
{
    QString message = mMessageListDelegate->selectedText();
    if (message.isEmpty()) {
        if (!index.isValid()) {
            return {};
        }
        message = index.data(MessagesModel::OriginalMessage).toString();
    }
    return message;
}

void MessageListView::clearTextDocumentCache()
{
    mMessageListDelegate->clearTextDocumentCache();
}

void MessageListView::scrollTo(const QModelIndex &index, QAbstractItemView::ScrollHint hint)
{
    disconnect(verticalScrollBar(), &QScrollBar::valueChanged, this, &MessageListView::slotVerticalScrollbarChanged);
    QListView::scrollTo(index, hint);
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &MessageListView::slotVerticalScrollbarChanged);
    addSelectedMessageBackgroundAnimation(index);
}

void MessageListView::addSelectedMessageBackgroundAnimation(const QModelIndex &index)
{
    auto animation = new SelectedMessageBackgroundAnimation(this);
    animation->setModelIndex(index);
    connect(animation, &SelectedMessageBackgroundAnimation::backgroundColorChanged, this, [this, animation]() {
        mMessageListDelegate->needUpdateIndexBackground(animation->modelIndex(), animation->backgroundColor());
        update(animation->modelIndex());
    });
    connect(animation, &SelectedMessageBackgroundAnimation::animationFinished, this, [this, animation]() {
        mMessageListDelegate->removeNeedUpdateIndexBackground(animation->modelIndex());
        update(animation->modelIndex());
    });
    animation->start();
}

void MessageListView::setSearchText(const QString &str)
{
    mMessageListDelegate->setSearchText(str);
}

MessageListView::Mode MessageListView::mode() const
{
    return mMode;
}

void MessageListView::slotReplyInThread(const QModelIndex &index)
{
    const QByteArray messageId = index.data(MessagesModel::MessageId).toByteArray();
    const QString threadPreview = index.data(MessagesModel::OriginalMessage).toString();
    Q_EMIT replyInThreadRequested(messageId, threadPreview);
}

void MessageListView::slotShowUserInfo(const QString &userName)
{
    DirectChannelInfoDialog dlg(mCurrentRocketChatAccount, this);
    const DirectChannelInfoWidget::DirectChannelInfo info{
        .userName = userName,
        .roles = mCurrentRocketChatAccount->roleInfo(),
        .room = mRoom,
    };
    dlg.setDirectChannelInfo(info);
    dlg.exec();
}

void MessageListView::slotTranslate([[maybe_unused]] const QString &from,
                                    [[maybe_unused]] const QString &to,
                                    [[maybe_unused]] const QPersistentModelIndex &modelIndex)
{
#if HAVE_TEXT_TRANSLATOR
    if (modelIndex.isValid()) {
        const QString originalMessage = modelIndex.data(MessagesModel::OriginalMessage).toString();
        if (!originalMessage.isEmpty()) {
            const QByteArray messageId = modelIndex.data(MessagesModel::MessageId).toByteArray();
            qCDebug(RUQOLA_TRANSLATEMESSAGE_LOG) << " originalMessage " << originalMessage;
            qCDebug(RUQOLA_TRANSLATEMESSAGE_LOG) << " from " << from << " to " << to;
            TranslatorEngineManager::TranslateRequest info{
                .from = from,
                .to = to,
                .inputText = originalMessage,
                .messageId = messageId,
            };
            if (info.isValid()) {
                TranslatorEngineManager::self()->addPendingTranslation(std::move(info));
            }
        }
    }
#endif
}

void MessageListView::slotShowReportInfo(const ModerationReportInfos &info)
{
    ModerationMessageInfoDialog dlg(mCurrentRocketChatAccount, this);
    dlg.setReportInfos(info);
    dlg.exec();
}

Qt::CursorShape MessageListView::cursorShapeAt(QPoint pos, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    return mMessageListDelegate->isClickableAt(option, index, pos) ? Qt::PointingHandCursor : Qt::ArrowCursor;
}

#include "moc_messagelistview.cpp"
