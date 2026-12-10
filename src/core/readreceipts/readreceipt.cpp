/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "readreceipt.h"
#include "utils.h"
#include <QDateTime>
#include <QJsonObject>
#include <QLocale>
QT_IMPL_METATYPE_EXTERN_TAGGED(ReadReceipt, Ruqola_ReadReceipt)
using namespace Qt::Literals::StringLiterals;

ReadReceipt::ReadReceipt() = default;

QByteArray ReadReceipt::userId() const
{
    return mUserId;
}

void ReadReceipt::setUserId(const QByteArray &newUserId)
{
    mUserId = newUserId;
}

QString ReadReceipt::localeDateTime() const
{
    return mLocaleDateTime;
}

qint64 ReadReceipt::timeStamp() const
{
    return mTimeStamp;
}

void ReadReceipt::setTimeStamp(qint64 newTimeStamp)
{
    mTimeStamp = newTimeStamp;
    if (mTimeStamp > 0) {
        mLocaleDateTime = QLocale().toString(QDateTime::fromMSecsSinceEpoch(mTimeStamp), QLocale::ShortFormat);
    } else {
        mLocaleDateTime.clear();
    }
}

qint64 ReadReceipt::updatedAt() const
{
    return mUpdatedAt;
}

void ReadReceipt::setUpdatedAt(qint64 newUpdatedAt)
{
    mUpdatedAt = newUpdatedAt;
}

QDebug operator<<(QDebug d, const ReadReceipt &t)
{
    d.space() << "UserId:" << t.userId();
    d.space() << "updatedAt:" << t.updatedAt();
    d.space() << "timeStamp:" << t.timeStamp();
    d.space() << "userName:" << t.userName();
    d.space() << "name:" << t.name();
    return d;
}

bool ReadReceipt::operator==(const ReadReceipt &other) const = default;

void ReadReceipt::parseReadReceiptInfo(const QJsonObject &obj)
{
    mUserId = obj["userId"_L1].toString().toLatin1();
    setTimeStamp(Utils::parseDate(u"ts"_s, obj));
    mUpdatedAt = Utils::parseDate(u"_updatedAt"_s, obj);
    const QJsonObject userObj = obj["user"_L1].toObject();
    mUserName = userObj["username"_L1].toString();
    mName = userObj["name"_L1].toString();
}

bool ReadReceipt::isValid() const
{
    return !mUserId.isEmpty();
}

QString ReadReceipt::userName() const
{
    return mUserName;
}

void ReadReceipt::setUserName(const QString &newUserName)
{
    mUserName = newUserName;
}

QString ReadReceipt::name() const
{
    return mName;
}

void ReadReceipt::setName(const QString &newName)
{
    mName = newName;
}
