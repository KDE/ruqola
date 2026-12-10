/*
   SPDX-FileCopyrightText: 2021-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolacore_export.h"
#include <QByteArray>
#include <QMetaType>
#include <QString>
class QJsonObject;

class QDebug;
class LIBRUQOLACORE_EXPORT TeamCompleter
{
public:
    TeamCompleter();
    [[nodiscard]] bool operator==(const TeamCompleter &other) const = default;

    [[nodiscard]] QString name() const;
    void setName(const QString &name);

    [[nodiscard]] QString fname() const;
    void setFname(const QString &fname);

    [[nodiscard]] QByteArray teamId() const;
    void setTeamId(const QByteArray &identifier);

    void parse(const QJsonObject &obj);

private:
    QString mName;
    QString mFname;
    QByteArray mTeamId;
};
LIBRUQOLACORE_EXPORT QDebug operator<<(QDebug d, const TeamCompleter &t);
QT_DECL_METATYPE_EXTERN_TAGGED(TeamCompleter, Ruqola_TeamCompleter, LIBRUQOLACORE_EXPORT)
Q_DECLARE_TYPEINFO(TeamCompleter, Q_RELOCATABLE_TYPE);
