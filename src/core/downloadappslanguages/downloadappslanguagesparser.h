/*
   SPDX-FileCopyrightText: 2020-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolacore_export.h"
#include <QMap>

class DownloadAppsLanguagesInfo;
class QJsonObject;
class LIBRUQOLACORE_EXPORT DownloadAppsLanguagesParser
{
public:
    DownloadAppsLanguagesParser();
    [[nodiscard]] static QMap<QString, DownloadAppsLanguagesInfo> parse(const QJsonObject &obj);
};
