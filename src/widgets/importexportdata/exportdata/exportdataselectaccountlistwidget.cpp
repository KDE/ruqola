/*
   SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "exportdataselectaccountlistwidget.h"
#include "importexportdata/importexportutils.h"
#include <QListWidgetItem>

ExportDataSelectAccountListWidget::ExportDataSelectAccountListWidget(QWidget *parent)
    : QListWidget(parent)
{
    setAlternatingRowColors(true);
    connect(this, &ExportDataSelectAccountListWidget::itemChanged, this, &ExportDataSelectAccountListWidget::selectedItemChanged);
}

ExportDataSelectAccountListWidget::~ExportDataSelectAccountListWidget() = default;

void ExportDataSelectAccountListWidget::setAccountList(const QList<ImportExportUtils::AccountImportExportInfo> &lst)
{
    clear();
    for (const auto &accountName : lst) {
        auto item = new QListWidgetItem(this);
        item->setText(accountName.accountName);
        item->setCheckState(Qt::Unchecked);
        item->setData(ExportDataSelectAccountListWidget::DataAccount, QVariant::fromValue(accountName));
    }
}

QList<ImportExportUtils::AccountImportExportInfo> ExportDataSelectAccountListWidget::selectedAccounts() const
{
    QList<ImportExportUtils::AccountImportExportInfo> selectAccountsList;
    const int numberOfItems(count());
    for (int i = 0; i < numberOfItems; ++i) {
        QListWidgetItem *it = item(i);
        if (it->checkState() == Qt::Checked) {
            selectAccountsList.append(it->data(ExportDataSelectAccountListWidget::DataAccount).value<ImportExportUtils::AccountImportExportInfo>());
        }
    }
    return selectAccountsList;
}

bool ExportDataSelectAccountListWidget::hasSelectedAccounts() const
{
    const int numberOfItems(count());
    for (int i = 0; i < numberOfItems; ++i) {
        QListWidgetItem *it = item(i);
        if (it->checkState() == Qt::Checked) {
            return true;
        }
    }
    return false;
}

#include "moc_exportdataselectaccountlistwidget.cpp"
