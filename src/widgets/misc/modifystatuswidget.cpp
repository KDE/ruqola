/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "modifystatuswidget.h"

#include "misc/clearaftercombobox.h"
#include "misc/statuscombobox.h"
#include <KLineEditEventHandler>
#include <KLocalizedString>
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QLineEdit>

using namespace Qt::Literals::StringLiterals;
ModifyStatusWidget::ModifyStatusWidget(QWidget *parent)
    : QWidget(parent)
    , mStatusCombobox(new StatusCombobox(this))
    , mStatusLineEdit(new QLineEdit(this))
    , mClearAfterCombobox(new ClearAfterCombobox(this))
    , mDateTimeEdit(new QDateTimeEdit(this))
{
    auto mainLayout = new QFormLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mStatusCombobox->setObjectName(u"mStatusCombobox"_s);
    mClearAfterCombobox->setObjectName(u"mClearAfterCombobox"_s);
    mClearAfterCombobox->setEnabled(false);

    mDateTimeEdit->setObjectName(u"mDateTimeEdit"_s);
    mDateTimeEdit->setVisible(false);
    constexpr int minutes = 60 * 60;
    mDateTimeEdit->setDateTime(QDateTime::currentDateTime().addSecs(minutes));

    mStatusCombobox->setUseOnlyStandardStatus();

    mStatusLineEdit->setObjectName(u"mStatusLineEdit"_s);
    mStatusLineEdit->setClearButtonEnabled(true);
    KLineEditEventHandler::catchReturnKey(mStatusLineEdit);
    connect(mStatusLineEdit, &QLineEdit::textChanged, this, [this](const QString &str) {
        mClearAfterCombobox->setEnabled(!str.isEmpty());
    });

    mainLayout->addRow(i18n("Status:"), mStatusCombobox);
    mainLayout->addRow(i18n("Message Status:"), mStatusLineEdit);
    mainLayout->addRow(i18n("Clear Status After:"), mClearAfterCombobox);
    mainLayout->addRow(mDateTimeEdit);
    connect(mClearAfterCombobox, &ClearAfterCombobox::customRequested, mDateTimeEdit, &QDateTimeEdit::setVisible);
}

ModifyStatusWidget::~ModifyStatusWidget() = default;

ModifyStatusWidget::StatusInfo ModifyStatusWidget::statusInfo() const
{
    return {
        .status = mStatusCombobox->status(),
        .messageStatus = mStatusLineEdit->text(),
        .messageStatusExpireAt = mDateTimeEdit->dateTime().toMSecsSinceEpoch(),
    };
}

void ModifyStatusWidget::setStatusInfo(const StatusInfo &info)
{
    mOriginalStatusInfo = info;
    mStatusCombobox->setStatus(info.status);
    mStatusLineEdit->setText(info.messageStatus);
    if (info.messageStatusExpireAt >= 0) {
        mDateTimeEdit->setDateTime(QDateTime::fromMSecsSinceEpoch(info.messageStatusExpireAt, QTimeZone::utc()));
    }
}

ModifyStatusWidget::StatusInfo ModifyStatusWidget::originalStatusInfo() const
{
    return mOriginalStatusInfo;
}

bool ModifyStatusWidget::StatusInfo::operator==(const StatusInfo &info) const = default;

bool ModifyStatusWidget::StatusInfo::isValid() const
{
    return status != User::PresenceStatus::Unknown;
}

bool ModifyStatusWidget::wasChanged() const
{
    return statusInfo() != mOriginalStatusInfo;
}

#include "moc_modifystatuswidget.cpp"
