/*
   SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once
#include "libruqolawidgets_private_export.h"

#include <QListWidget>

namespace ImportExportUtils
{
struct AccountImportExportInfo;
}

class LIBRUQOLAWIDGETS_TESTS_EXPORT ExportDataSelectAccountListWidget : public QListWidget
{
    Q_OBJECT
public:
    explicit ExportDataSelectAccountListWidget(QWidget *parent = nullptr);
    ~ExportDataSelectAccountListWidget() override;

    void setAccountList(const QList<ImportExportUtils::AccountImportExportInfo> &lst);

    [[nodiscard]] QList<ImportExportUtils::AccountImportExportInfo> selectedAccounts() const;

    [[nodiscard]] bool hasSelectedAccounts() const;

Q_SIGNALS:
    void selectedItemChanged();

private:
    enum DataAccountEnum {
        DataAccount = Qt::UserRole + 1,
    };
};
