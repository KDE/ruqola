/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "modifystatusdialogtest.h"

#include "dialogs/modifystatusdialog.h"
#include "misc/modifystatuswidget.h"
#include <QDialogButtonBox>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

QTEST_MAIN(ModifyStatusDialogTest)
ModifyStatusDialogTest::ModifyStatusDialogTest(QObject *parent)
    : QObject(parent)
{
    QStandardPaths::setTestModeEnabled(true);
}

void ModifyStatusDialogTest::shouldHaveDefaultValues()
{
    const ModifyStatusDialog w;
    QVERIFY(!w.windowTitle().isEmpty());

    auto mainLayout = w.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);

    auto mModifyStatusWidget = w.findChild<ModifyStatusWidget *>(u"mModifyStatusWidget"_s);
    QVERIFY(mModifyStatusWidget);

    auto button = w.findChild<QDialogButtonBox *>(u"button"_s);
    QVERIFY(button);

    QVERIFY(w.statusInfo().messageStatus.isEmpty());
}

#include "moc_modifystatusdialogtest.cpp"
