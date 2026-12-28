/*
   SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once
#include "libruqolawidgets_private_export.h"
#include <QWizardPage>

namespace ImportExportUtils
{
struct AccountImportExportInfo;
}
class ExportDataSelectAccountListWidget;
class LIBRUQOLAWIDGETS_TESTS_EXPORT ExportDataSelectAccountPage : public QWizardPage
{
    Q_OBJECT
public:
    explicit ExportDataSelectAccountPage(QWidget *parent = nullptr);
    ~ExportDataSelectAccountPage() override;

    void setAccountList(const QList<ImportExportUtils::AccountImportExportInfo> &lst);

    [[nodiscard]] QList<ImportExportUtils::AccountImportExportInfo> selectedAccounts() const;

    [[nodiscard]] bool validatePage() override;

    [[nodiscard]] bool isComplete() const override;

private:
    ExportDataSelectAccountListWidget *const mExportDataSelectAccountListWidget;
};
