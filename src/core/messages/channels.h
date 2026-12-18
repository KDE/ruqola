/*
   SPDX-FileCopyrightText: 2018-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolacore_export.h"
#include <QList>
#include <QMetaType>
#include <QSharedData>
#include <memory>
class QDebug;
class QJsonArray;
class LIBRUQOLACORE_EXPORT Channels : public QSharedData
{
public:
    explicit Channels(const Channels &other);
    Channels();
    ~Channels();

    struct LIBRUQOLACORE_EXPORT ChannelInfo {
        QString fname;
        QString name;
        QByteArray identifier;
        [[nodiscard]] bool operator==(const ChannelInfo &other) const = default;
    };

    void setChannels(const QList<ChannelInfo> &channels);
    [[nodiscard]] const QList<ChannelInfo> &channels() const;

    void parseChannels(const QJsonArray &array);

    [[nodiscard]] bool operator==(const Channels &other) const;

    [[nodiscard]] static QJsonArray serialize(const Channels &channels);
    [[nodiscard]] static std::unique_ptr<Channels> deserialize(const QJsonArray &o);

    [[nodiscard]] bool isEmpty() const;

private:
    QList<ChannelInfo> mChannels;
};
QT_DECL_METATYPE_EXTERN_TAGGED(Channels, Ruqola_Channels, LIBRUQOLACORE_EXPORT)
Q_DECLARE_TYPEINFO(Channels::ChannelInfo, Q_RELOCATABLE_TYPE);
LIBRUQOLACORE_EXPORT QDebug operator<<(QDebug d, const Channels &t);
LIBRUQOLACORE_EXPORT QDebug operator<<(QDebug d, const Channels::ChannelInfo &t);
