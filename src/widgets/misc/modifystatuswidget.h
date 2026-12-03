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
    struct StatusInfo {
        User::PresenceStatus status = User::PresenceStatus::Unknown;
        QString messageStatus;
        qint64 messageStatusExpireAt = -1;
        [[nodiscard]] bool operator==(const StatusInfo &info) const;
        [[nodiscard]] bool isValid() const;
    };

    explicit ModifyStatusWidget(QWidget *parent = nullptr);
    ~ModifyStatusWidget() override;

    [[nodiscard]] StatusInfo statusInfo() const;
    void setStatusInfo(const StatusInfo &info);

    [[nodiscard]] StatusInfo originalStatusInfo() const;

    [[nodiscard]] bool wasChanged() const;

private:
    StatusInfo mOriginalStatusInfo;
    StatusCombobox *const mStatusCombobox;
    QLineEdit *const mStatusLineEdit;
    ClearAfterCombobox *const mClearAfterCombobox;
    QDateTimeEdit *const mDateTimeEdit;
};
