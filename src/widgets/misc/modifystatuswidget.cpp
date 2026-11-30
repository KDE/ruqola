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
    // TODO verify
    mDateTimeEdit->setDateTime(QDateTime::currentDateTime());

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

void ModifyStatusWidget::setMessageStatus(const QString &statusStr)
{
    mStatusLineEdit->setText(statusStr);
}

QString ModifyStatusWidget::messageStatus() const
{
    return mStatusLineEdit->text();
}

User::PresenceStatus ModifyStatusWidget::status() const
{
    return mStatusCombobox->status();
}

void ModifyStatusWidget::setStatus(User::PresenceStatus status)
{
    mStatusCombobox->setStatus(status);
}

qint64 ModifyStatusWidget::messageStatusExpireAt() const
{
    return mDateTimeEdit->dateTime().toMSecsSinceEpoch();
}

void ModifyStatusWidget::setMessageStatusExpireAt(qint64 expireAt)
{
    mDateTimeEdit->setDateTime(QDateTime::fromMSecsSinceEpoch(expireAt, QTimeZone::utc()));
}

#include "moc_modifystatuswidget.cpp"
