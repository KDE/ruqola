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
class QLabel;
class KMessageWidget;
class QTextBrowser;
class LIBRUQOLAWIDGETS_TESTS_EXPORT ExportDataFinishPage : public QWizardPage
{
    Q_OBJECT
public:
    explicit ExportDataFinishPage(QWidget *parent = nullptr);
    ~ExportDataFinishPage() override;
    void setListAccounts(const QList<ImportExportUtils::AccountImportExportInfo> &newListAccounts);
    void exportAccounts();

    [[nodiscard]] bool isComplete() const override;

private:
    [[nodiscard]] static LIBRUQOLAWIDGETS_NO_EXPORT QString generateExportZipFileName();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotExportDone();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotExportFailed(const QString &msg);
    LIBRUQOLAWIDGETS_NO_EXPORT void slotExportInfo(const QString &msg);
    QList<ImportExportUtils::AccountImportExportInfo> mListAccounts;
    QLabel *const mInfos;
    KMessageWidget *const mMessageWidget;
    QTextBrowser *const mDetails;
    bool mExportDone = false;
};
