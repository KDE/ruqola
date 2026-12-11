/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolawidgets_private_export.h"
#include <QWidget>
#include <memory>

namespace Ui
{
class ConfigureAccountServerWidget;
}
class LIBRUQOLAWIDGETS_TESTS_EXPORT ConfigureAccountServerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ConfigureAccountServerWidget(QWidget *parent = nullptr);
    ~ConfigureAccountServerWidget() override;

    void load();
    void save();

private:
    LIBRUQOLAWIDGETS_NO_EXPORT void slotModifyServer();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotAddServer();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotDeleteServer();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotItemSelectionChanged();
    LIBRUQOLAWIDGETS_NO_EXPORT void slotConfigureAccountFromCurrentActivity();
    const std::unique_ptr<Ui::ConfigureAccountServerWidget> ui;
};
