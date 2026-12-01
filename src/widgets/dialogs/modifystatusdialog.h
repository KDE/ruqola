/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolawidgets_private_export.h"
#include "misc/modifystatuswidget.h"
#include <QDialog>
class LIBRUQOLAWIDGETS_TESTS_EXPORT ModifyStatusDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ModifyStatusDialog(QWidget *parent = nullptr);
    ~ModifyStatusDialog() override;

    [[nodiscard]] ModifyStatusWidget::StatusInfo statusInfo() const;
    void setStatusInfo(const ModifyStatusWidget::StatusInfo &info);

private:
    ModifyStatusWidget *const mModifyStatusWidget;
};
