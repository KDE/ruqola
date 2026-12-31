/*
   SPDX-FileCopyrightText: 2020 David Faure <faure@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "messagelistdelegatetest.h"

#include "messagecache.h"
#include "messages/message.h"
#include "messages/messageattachment.h"
#include "rocketchataccount.h"
#include "room/delegate/messagedelegatehelpertext.h"
#include "room/delegate/messagelistdelegate.h"
#include "room/messagelistview.h"
#include "ruqola.h"
#include "ruqolaglobalconfig.h"
#include "testdata.h"

#include <QListView>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QStyleOptionViewItem>
#include <QTest>
#include <QTextDocument>

QTEST_MAIN(MessageListDelegateTest)

using namespace Qt::Literals::StringLiterals;
MessageListDelegateTest::MessageListDelegateTest(QObject *parent)
    : QObject(parent)
{
    initTestAccount();

    const QString userId = u"dfaureUserId"_s;
    Ruqola::self()->rocketChatAccount()->insertAvatarUrl(userId, avatarLink());
}

void MessageListDelegateTest::layoutChecks_data()
{
    QTest::addColumn<Message>("message");
    QTest::addColumn<bool>("withDateHeader");
    QTest::addColumn<bool>("normalLayout");

    Message message;
    message.setMessageId("someNonEmptyId"_ba);
    message.setUserId("dfaureUserId"_ba);
    message.setUsername(u"dfaure"_s);
    message.setTimeStamp(QDateTime(QDate(2020, 2, 1), QTime(4, 7, 15)).toMSecsSinceEpoch());
    message.setMessageType(Message::NormalText);

    QTest::newRow("text_no_date") << message << false << false;
    QTest::newRow("text_with_date") << message << true << false;

    Message messageWithLargeEmoji = message;
    messageWithLargeEmoji.setText(uR"(<span style="font: x-large NotoColorEmoji">💰</span> Text)"_s);
    QTest::newRow("large_emoji_no_date") << messageWithLargeEmoji << false << true;

    message.setMessageType(Message::NormalText);
    MessageAttachment msgAttach = testAttachment();
    msgAttach.setAttachmentType(MessageAttachment::AttachmentType::Image);

    MessageAttachments attachments;
    QList<MessageAttachment> attachmentInfos;
    attachmentInfos.append(msgAttach);
    attachments.setMessageAttachments(attachmentInfos);

    message.setAttachments(attachments);

    QTest::newRow("attachment_no_text_no_date") << message << false << false;
    QTest::newRow("attachment_no_text_with_date") << message << true << false;

    message.setText(u"The <b>text</b>"_s);

    QTest::newRow("attachment_with_text_no_date") << message << false << false;
    QTest::newRow("attachment_with_text_with_date") << message << true << false;

    message.setEditedByUsername(message.username());

    QTest::newRow("edited_with_attachment_with_text_with_date") << message << true << false;

    // TODO tests with reactions
}

void MessageListDelegateTest::layoutChecks()
{
    QFETCH(Message, message);
    QFETCH(bool, withDateHeader);
    QFETCH(bool, normalLayout);

    // GIVEN a delegate and an index pointing to a message
    const auto previousMessageStyle = RuqolaGlobalConfig::self()->messageStyle();
    if (normalLayout) {
        RuqolaGlobalConfig::self()->setMessageStyle(RuqolaGlobalConfig::EnumMessageStyle::Normal);
    }
    MessageListDelegate delegate(Ruqola::self()->rocketChatAccount(), nullptr);
    delegate.setRocketChatAccount(Ruqola::self()->rocketChatAccount());
    RuqolaGlobalConfig::self()->setMessageStyle(previousMessageStyle);
    QStyleOptionViewItem option;
    const QWidget fakeWidget;
    option.widget = &fakeWidget;
    option.rect = QRect(normalLayout ? 0 : 100, 100, 500, 500);

    QStandardItemModel model;
    auto item = new QStandardItem;
    item->setData(message.username(), MessagesModel::Username);
    item->setData(message.userId(), MessagesModel::UserId);
    item->setData(withDateHeader, MessagesModel::DateDiffersFromPrevious);
    item->setData(message.displayTime(), MessagesModel::Timestamp);
    item->setData(QVariant::fromValue(&message), MessagesModel::MessagePointer);
    item->setData(message.text(), MessagesModel::OriginalMessage);
    item->setData(message.text(), MessagesModel::MessageConvertedText);
    model.setItem(0, 0, item);
    // Ensure it's not last, that's a special case in sizeHint
    auto item2 = new QStandardItem;
    model.setItem(1, 0, item2);

    const QModelIndex index = model.index(0, 0);

    // WHEN calculating sizehint
    const QSize sizeHint = delegate.sizeHint(option, index);
    QVERIFY(sizeHint.isValid());
    option.rect.setSize(sizeHint);

    // ... and redoing layout while painting
    const MessageListLayoutBase::Layout layout = delegate.doLayout(option, index);

    // THEN
    QCOMPARE(layout.senderText, u"dfaure"_s);
    QCOMPARE(layout.timeStampText, normalLayout ? u"·  04:07"_s : u"04:07"_s);
    QVERIFY(option.rect.contains(layout.usableRect));
    if (normalLayout) {
        QCOMPARE(qRound(layout.senderRect.top()), layout.usableRect.top());
    }

    // Text
    if (message.text().isEmpty()) {
        QVERIFY(!layout.textRect.isValid());
    } else {
        QVERIFY(option.rect.contains(layout.textRect));
        QCOMPARE(layout.usableRect.left(), layout.textRect.left());
        QVERIFY(layout.textRect.top() >= layout.usableRect.top());
        QVERIFY(!layout.senderRect.intersects(layout.textRect));
    }

#if 0 // Need to reactivate it
    const int bottom = layout.usableRect.y() + layout.usableRect.height();
    // Avatar
    QCOMPARE(qRound(layout.avatarPixmap.height() / layout.avatarPixmap.devicePixelRatioF()), layout.senderRect.height());
    QCOMPARE(layout.avatarPixmap.devicePixelRatioF(), fakeWidget.devicePixelRatioF());
    // qDebug() << layout.avatarPos.y() << "+" << layout.avatarPixmap.height() << "must be <=" << bottom;
    QVERIFY(layout.avatarPos.y() + layout.avatarPixmap.height() / layout.avatarPixmap.devicePixelRatioF() <= bottom);
    // Reactions
    auto react = message.reactions();
    if (react && react->isEmpty()) {
        QCOMPARE(layout.reactionsHeight, 0);
    } else {
        QVERIFY(layout.reactionsHeight > 15);
        QVERIFY(layout.reactionsY + layout.reactionsHeight <= bottom);
    }
#endif

    // Edited
    if (message.wasEdited()) {
        QVERIFY(option.rect.contains(layout.editedIconRect));
        QVERIFY(!layout.editedIconRect.intersects(layout.textRect));
        QVERIFY(!layout.editedIconRect.intersects(layout.senderRect.toRect()));
    }
}

void MessageListDelegateTest::shouldIgnoreUpdatesForInvalidatedMessage_data()
{
    QTest::addColumn<bool>("threadModel");
    QTest::addColumn<int>("invalidation");
    QTest::newRow("message-valid") << false << 0;
    QTest::newRow("thread-valid") << true << 0;
    QTest::newRow("message-removed") << false << 1;
    QTest::newRow("message-reset") << false << 2;
    QTest::newRow("thread-removed") << true << 1;
    QTest::newRow("thread-reset") << true << 2;
}

void MessageListDelegateTest::shouldIgnoreUpdatesForInvalidatedMessage()
{
    QFETCH(bool, threadModel);
    QFETCH(int, invalidation);
    auto *account = Ruqola::self()->rocketChatAccount();
    QListView view;
    MessageListDelegate delegate(account, &view);
    QStandardItemModel model;
    Message message;
    message.setMessageId("delayed-update"_ba);
    auto *item = new QStandardItem;
    item->setData(QVariant::fromValue(&message), MessagesModel::MessagePointer);
    item->setData(u"Updated text"_s, MessagesModel::MessageConvertedText);
    model.appendRow(item);
    const QPersistentModelIndex index(model.index(0, 0));
    QTextDocument document;
    document.setPlainText(u"Original text"_s);
    MessageDelegateHelperText::MessageTextInfo info;
    info.pendingThreadModel = threadModel;
    if (!threadModel) {
        info.pendingMessageIds.append("pending-context"_ba);
    }
    delegate.helperText()->connectToMessageUpdates(info, index, &document);
    if (invalidation == 2) {
        model.clear();
    } else if (invalidation == 1) {
        model.removeRow(0);
    }
    QCOMPARE(index.isValid(), invalidation == 0);
    if (threadModel) {
        Q_EMIT account->messageCache()->modelLoaded();
    } else {
        Q_EMIT account->messageCache()->messageLoaded("pending-context"_ba);
    }
    QCOMPARE(document.toPlainText(), invalidation == 0 ? u"Updated text"_s : u"Original text"_s);
}

void MessageListDelegateTest::shouldShowPointingHandOverLinks()
{
    // GIVEN a view with a message starting with a link, followed by plain text
    Message message;
    message.setMessageId("cursorShapeId"_ba);
    message.setUserId("dfaureUserId"_ba);
    message.setUsername(u"dfaure"_s);
    message.setTimeStamp(QDateTime(QDate(2020, 2, 1), QTime(4, 7, 15)).toMSecsSinceEpoch());
    message.setMessageType(Message::NormalText);
    const QString text = u"<a href=\"https://www.kde.org\">a link to kde</a> followed by some plain text"_s;
    message.setText(text);

    QStandardItemModel model;
    auto item = new QStandardItem;
    item->setData(message.username(), MessagesModel::Username);
    item->setData(message.userId(), MessagesModel::UserId);
    item->setData(message.displayTime(), MessagesModel::Timestamp);
    item->setData(QVariant::fromValue(&message), MessagesModel::MessagePointer);
    item->setData(text, MessagesModel::OriginalMessage);
    item->setData(text, MessagesModel::MessageConvertedText);
    model.appendRow(item);

    MessageListView view(Ruqola::self()->rocketChatAccount(), MessageListView::Mode::Viewing);
    view.setModel(&model);
    view.resize(800, 300);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    const QModelIndex index = model.index(0, 0);
    auto delegate = qobject_cast<MessageListDelegate *>(view.itemDelegate());
    QVERIFY(delegate);
    QStyleOptionViewItem option;
    option.initFrom(&view);
    option.widget = &view;
    option.rect = view.visualRect(index);
    const QRect textRect = delegate->doLayout(option, index).textRect;
    const QPoint linkPos(textRect.left() + 5, textRect.center().y());
    const QTextDocument *doc = delegate->helperText()->documentForIndex(index);
    QVERIFY(doc);
    const QPoint plainTextPos(textRect.left() + qRound(doc->idealWidth()) - 5, textRect.center().y());

    // WHEN hovering the link
    QTest::mouseMove(view.viewport(), linkPos);
    // THEN
    QTRY_COMPARE(view.viewport()->cursor().shape(), Qt::PointingHandCursor);

    // WHEN hovering the plain text
    QTest::mouseMove(view.viewport(), plainTextPos);
    // THEN
    QTRY_COMPARE(view.viewport()->cursor().shape(), Qt::ArrowCursor);
}

void MessageListDelegateTest::shouldDetectClickableAreas()
{
    // GIVEN a message with plain text, a thread and a text attachment whose title is a link
    Message message;
    message.setMessageId("clickableAreasId"_ba);
    message.setUserId("dfaureUserId"_ba);
    message.setUsername(u"dfaure"_s);
    message.setTimeStamp(QDateTime(QDate(2020, 2, 1), QTime(4, 7, 15)).toMSecsSinceEpoch());
    message.setMessageType(Message::NormalText);
    message.setText(u"plain text"_s);
    message.setThreadCount(2);

    MessageAttachment attachment;
    attachment.setAttachmentId("clickableAttachmentId"_ba);
    attachment.setAttachmentType(MessageAttachment::AttachmentType::NormalText);
    attachment.setTitle(u"title"_s);
    attachment.generateTitle();
    attachment.setLink(u"https://www.kde.org"_s);
    attachment.setText(u"attachment text"_s);
    attachment.setShowAttachment(true);
    MessageAttachments attachments;
    attachments.setMessageAttachments({attachment});
    message.setAttachments(attachments);

    QStandardItemModel model;
    auto item = new QStandardItem;
    item->setData(message.username(), MessagesModel::Username);
    item->setData(message.userId(), MessagesModel::UserId);
    item->setData(message.displayTime(), MessagesModel::Timestamp);
    item->setData(QVariant::fromValue(&message), MessagesModel::MessagePointer);
    item->setData(message.text(), MessagesModel::OriginalMessage);
    item->setData(message.text(), MessagesModel::MessageConvertedText);
    model.appendRow(item);
    const QModelIndex index = model.index(0, 0);

    MessageListDelegate delegate(Ruqola::self()->rocketChatAccount(), nullptr);
    delegate.setRocketChatAccount(Ruqola::self()->rocketChatAccount());
    const QWidget fakeWidget;
    QStyleOptionViewItem option;
    option.widget = &fakeWidget;
    option.rect = QRect(100, 100, 500, 500);

    // WHEN
    const MessageListLayoutBase::Layout layout = delegate.doLayout(option, index);
    const QRect attachmentRect = layout.attachmentsRectList.at(0);

    // THEN
    QVERIFY(delegate.isClickableAt(option, index, layout.addReactionRect.center()));
    QVERIFY(delegate.isClickableAt(option, index, layout.replyToThreadRect.center()));
    QVERIFY(delegate.isClickableAt(option, index, QPoint(layout.usableRect.left() + 3, qRound(layout.repliesY + layout.repliesHeight / 2))));
    QVERIFY(delegate.isClickableAt(option, index, attachmentRect.topLeft() + QPoint(3, 3)));

    QVERIFY(!delegate.isClickableAt(option, index, layout.textRect.topLeft() + QPoint(3, 3)));
    QVERIFY(!delegate.isClickableAt(option, index, QPoint(attachmentRect.left() + 3, attachmentRect.bottom() - 6)));
}

void MessageListDelegateTest::shouldHighlightHoveredButton()
{
    // GIVEN a view with a message having two action buttons
    MessageAttachmentAction action1;
    action1.setText(u"first"_s);
    MessageAttachmentAction action2;
    action2.setText(u"second"_s);
    MessageAttachmentActions actions;
    actions.setAlignment(MessageAttachmentActions::AlignmentButton::Horizontal);
    actions.setActions({action1, action2});
    MessageAttachment attachment;
    attachment.setAttachmentId("hoveredButtonAttachmentId"_ba);
    attachment.setAttachmentType(MessageAttachment::AttachmentType::NormalText);
    attachment.setText(u"attachment text"_s);
    attachment.setMessageAttachmentActions(actions);
    MessageAttachments attachments;
    attachments.setMessageAttachments({attachment});

    Message message;
    message.setMessageId("hoveredButtonId"_ba);
    message.setUserId("dfaureUserId"_ba);
    message.setUsername(u"dfaure"_s);
    message.setTimeStamp(QDateTime(QDate(2020, 2, 1), QTime(4, 7, 15)).toMSecsSinceEpoch());
    message.setMessageType(Message::NormalText);
    message.setText(u"plain text"_s);
    message.setAttachments(attachments);

    QStandardItemModel model;
    auto item = new QStandardItem;
    item->setData(message.username(), MessagesModel::Username);
    item->setData(message.userId(), MessagesModel::UserId);
    item->setData(message.displayTime(), MessagesModel::Timestamp);
    item->setData(QVariant::fromValue(&message), MessagesModel::MessagePointer);
    item->setData(message.text(), MessagesModel::OriginalMessage);
    item->setData(message.text(), MessagesModel::MessageConvertedText);
    model.appendRow(item);

    MessageListView view(Ruqola::self()->rocketChatAccount(), MessageListView::Mode::Viewing);
    view.setModel(&model);
    view.resize(800, 300);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    auto delegate = qobject_cast<MessageListDelegate *>(view.itemDelegate());
    QVERIFY(delegate);
    QStyleOptionViewItem option;
    option.initFrom(&view);
    option.widget = &view;
    option.rect = view.visualRect(model.index(0, 0));
    const MessageListLayoutBase::Layout layout = delegate->doLayout(option, model.index(0, 0));
    const QRect actionsRect = layout.attachmentsActionRectList.at(0);
    // Inside the horizontal padding of each button, where no text is drawn
    const int buttonMargin = 8;
    const int firstButtonWidth = option.fontMetrics.size(Qt::TextSingleLine, action1.text()).width() + 2 * buttonMargin;
    const QPoint firstPos = actionsRect.topLeft() + QPoint(4, option.fontMetrics.height() / 2);
    const QPoint secondPos = firstPos + QPoint(firstButtonWidth + buttonMargin, 0);
    const QPoint outsidePos = layout.textRect.center();
    const auto colorAt = [&view](QPoint pos) {
        const QImage image = view.viewport()->grab().toImage();
        return image.pixelColor(pos * image.devicePixelRatio());
    };

    // WHEN hovering the message outside of the buttons
    QTest::mouseMove(view.viewport(), outsidePos);
    // THEN
    QTRY_COMPARE(view.viewport()->cursor().shape(), Qt::ArrowCursor);
    const QColor normalColor = colorAt(firstPos);
    QCOMPARE(colorAt(secondPos), normalColor);

    // WHEN hovering the first button
    QTest::mouseMove(view.viewport(), firstPos);
    // THEN only this one is highlighted
    QTRY_VERIFY(colorAt(firstPos) != normalColor);
    QCOMPARE(colorAt(secondPos), normalColor);

    // WHEN jumping to the second button
    QTest::mouseMove(view.viewport(), secondPos);
    // THEN
    QTRY_VERIFY(colorAt(secondPos) != normalColor);
    QCOMPARE(colorAt(firstPos), normalColor);

    // WHEN leaving the buttons
    QTest::mouseMove(view.viewport(), outsidePos);
    // THEN
    QTRY_COMPARE(colorAt(secondPos), normalColor);
}

#include "moc_messagelistdelegatetest.cpp"
