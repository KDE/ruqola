/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "modifystatuswidgettest.h"

#include "misc/clearaftercombobox.h"
#include "misc/modifystatuswidget.h"
#include "misc/statuscombobox.h"
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QLineEdit>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

QTEST_MAIN(ModifyStatusWidgetTest)

ModifyStatusWidgetTest::ModifyStatusWidgetTest(QObject *parent)
    : QObject(parent)
{
}

void ModifyStatusWidgetTest::shouldHaveDefaultValues()
{
    const ModifyStatusWidget w;
    auto mainLayout = w.findChild<QFormLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto mStatusCombobox = w.findChild<StatusCombobox *>(u"mStatusCombobox"_s);
    QVERIFY(mStatusCombobox);

    auto mStatusLineEdit = w.findChild<QLineEdit *>(u"mStatusLineEdit"_s);
    QVERIFY(mStatusLineEdit);
    QVERIFY(mStatusLineEdit->isClearButtonEnabled());

    QVERIFY(w.statusInfo().messageStatus.isEmpty());

    auto mClearAfterCombobox = w.findChild<ClearAfterCombobox *>(u"mClearAfterCombobox"_s);
    QVERIFY(mClearAfterCombobox);

    auto mDateTimeEdit = w.findChild<QDateTimeEdit *>(u"mDateTimeEdit"_s);
    QVERIFY(mDateTimeEdit);
}

void ModifyStatusWidgetTest::changeStatusMessage()
{
    ModifyStatusWidget w;

    auto mClearAfterCombobox = w.findChild<ClearAfterCombobox *>(u"mClearAfterCombobox"_s);
    QVERIFY(!mClearAfterCombobox->isEnabled());
    const QString messages = u"messages"_s;
    w.setStatusInfo({.messageStatus = messages});
    QCOMPARE(w.statusInfo().messageStatus, messages);
    QVERIFY(mClearAfterCombobox->isEnabled());
}

#include "moc_modifystatuswidgettest.cpp"
