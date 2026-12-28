/*
   SPDX-FileCopyrightText: 2024-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "libruqolacore_export.h"
#include <QList>
#include <QMetaType>
#include <QSharedData>
#include <memory>

class Block;
class QDebug;
class VideoConferenceInfo;
class QJsonArray;
class LIBRUQOLACORE_EXPORT Blocks : public QSharedData
{
public:
    explicit Blocks(const Blocks &other);
    Blocks();
    ~Blocks();

    void setBlocks(const QList<Block> &blocks);
    [[nodiscard]] const QList<Block> &blocks() const;

    void parseBlocks(const QJsonArray &array);

    [[nodiscard]] bool operator==(const Blocks &other) const;

    [[nodiscard]] static QJsonArray serialize(const Blocks &reactions);
    [[nodiscard]] static std::unique_ptr<Blocks> deserialize(const QJsonArray &o);

    [[nodiscard]] bool isEmpty() const;

    void setVideoConferenceInfo(const VideoConferenceInfo &info);

private:
    QList<Block> mBlocks;
};
QT_DECL_METATYPE_EXTERN_TAGGED(Blocks, Ruqola_Blocks, LIBRUQOLACORE_EXPORT)
LIBRUQOLACORE_EXPORT QDebug operator<<(QDebug d, const Blocks &t);
