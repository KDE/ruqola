/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "libruqolawidgets_private_export.h"
#include "misc/messagelistviewdelegatebase.h"

class LIBRUQOLAWIDGETS_TESTS_EXPORT NotificationHistoryListView : public MessageListViewDelegateBase
{
    Q_OBJECT
public:
    explicit NotificationHistoryListView(QWidget *parent = nullptr);
    ~NotificationHistoryListView() override;

    void setSearchText(const QString &newSearchText) override;

    using MessageListViewDelegateBase::selectedText;

    // The size hint depends on the previous row (account/room grouping) and on which
    // row is the last one, so the cache must be dropped whenever the set of displayed
    // rows changes, not only when the view is resized.
    void clearSizeHintCache();

Q_SIGNALS:
    void showMessage(const QModelIndex &index);
    void switchToRoom(const QModelIndex &index);

private:
    LIBRUQOLAWIDGETS_NO_EXPORT void clearCache();
    [[nodiscard]] LIBRUQOLAWIDGETS_NO_EXPORT QString selectedText(const QModelIndex &index) override;
    LIBRUQOLAWIDGETS_NO_EXPORT void slotTextToSpeech(const QModelIndex &index);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotCustomContextMenuRequested(const QPoint &pos);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotClearList();
};
