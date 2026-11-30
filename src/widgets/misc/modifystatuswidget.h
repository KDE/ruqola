/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include <QWidget>

#include "libruqolawidgets_private_export.h"
#include "user.h"
class QLineEdit;
class StatusCombobox;
class ClearAfterCombobox;
class QDateTimeEdit;
class LIBRUQOLAWIDGETS_TESTS_EXPORT ModifyStatusWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ModifyStatusWidget(QWidget *parent = nullptr);
    ~ModifyStatusWidget() override;

    [[nodiscard]] QString messageStatus() const;
    [[nodiscard]] User::PresenceStatus status() const;

    void setStatus(User::PresenceStatus status);
    void setMessageStatus(const QString &statusStr);

    [[nodiscard]] qint64 messageStatusExpireAt() const;
    void setMessageStatusExpireAt(qint64 expireAt);

private:
    StatusCombobox *const mStatusCombobox;
    QLineEdit *const mStatusLineEdit;
    ClearAfterCombobox *const mClearAfterCombobox;
    QDateTimeEdit *const mDateTimeEdit;
};
