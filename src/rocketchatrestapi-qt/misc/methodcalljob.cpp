/*
   SPDX-FileCopyrightText: 2024-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "methodcalljob.h"

#include "restapimethod.h"
#include "rocketchatqtrestapi_debug.h"

#include <QJsonDocument>
#include <QNetworkRequest>
using namespace Qt::Literals::StringLiterals;
using namespace RocketChatRestApi;
MethodCallJob::MethodCallJob(QObject *parent)
    : RestApiAbstractJob(parent)
{
}

MethodCallJob::~MethodCallJob() = default;

bool MethodCallJob::start()
{
    if (!canStart()) {
        deleteLater();
        return false;
    }
    addStartRestApiInfo("MethodCallJob::start"_ba);
    submitPostRequest(json());
    return true;
}

void MethodCallJob::onPostRequestResponse(const QString &replyErrorString, const QJsonDocument &replyJson)
{
    // qDebug() << " response " << replyErrorString << "replyJson  " << replyJson;
    const QJsonObject replyObject = replyJson.object();
    if (replyObject["success"_L1].toBool()) {
        addLoggerInfo("MethodCallJob success: "_ba + replyJson.toJson(QJsonDocument::Indented));
        const QJsonObject obj = QJsonDocument::fromJson(replyObject["message"_L1].toString().toUtf8()).object();
        // The request went through, but the method it carried may still have thrown server-side.
        const QJsonValue errorValue = obj["error"_L1];
        if (!errorValue.isUndefined()) {
            const QJsonObject errorObject = errorValue.toObject();
            qCWarning(ROCKETCHATQTRESTAPI_LOG) << "MethodCallJob: method" << mMethodCallJobInfo.methodName << "failed:" << errorObject;
            addLoggerWarning("MethodCallJob: method failed: "_ba + QJsonDocument(errorObject).toJson(QJsonDocument::Indented));
            Q_EMIT methodCallFailed(errorObject);
        }
        Q_EMIT methodCallDone(obj);
    } else {
        // Recent Rocket.Chat servers (seen with 8.5) report a method which throws server-side with HTTP 400 and
        // "success": false, but the envelope still carries the method reply (with its "error" object,
        // e.g. totp-required). Hand it over as a method reply so callers can decode it.
        const QJsonObject obj = QJsonDocument::fromJson(replyObject["message"_L1].toString().toUtf8()).object();
        if (const QJsonValue errorValue = obj["error"_L1]; errorValue.isObject()) {
            const QJsonObject errorObject = errorValue.toObject();
            qCWarning(ROCKETCHATQTRESTAPI_LOG) << "MethodCallJob: method" << mMethodCallJobInfo.methodName << "failed:" << errorObject;
            addLoggerWarning("MethodCallJob: method failed: "_ba + QJsonDocument(errorObject).toJson(QJsonDocument::Indented));
            Q_EMIT methodCallFailed(errorObject);
            Q_EMIT methodCallDone(obj);
            return;
        }
        emitFailedMessage(replyErrorString, replyObject);
        addLoggerWarning("MethodCallJob: Problem: "_ba + replyJson.toJson(QJsonDocument::Indented));
    }
}

MethodCallJob::MethodCallJobInfo MethodCallJob::methodCallJobInfo() const
{
    return mMethodCallJobInfo;
}

void MethodCallJob::setMethodCallJobInfo(const MethodCallJobInfo &newMethodCallJobInfo)
{
    mMethodCallJobInfo = newMethodCallJobInfo;
}

bool MethodCallJob::requireHttpAuthentication() const
{
    return !mMethodCallJobInfo.anonymous;
}

bool MethodCallJob::canStart() const
{
    if (!RestApiAbstractJob::canStart()) {
        return false;
    }
    if (!mMethodCallJobInfo.isValid()) {
        qCWarning(ROCKETCHATQTRESTAPI_LOG) << "MethodCallJob: mMethodCallJobInfo is invalid";
        return false;
    }
    return true;
}

QNetworkRequest MethodCallJob::request() const
{
    const QUrl url =
        mRestApiMethod->generateUrl(mMethodCallJobInfo.anonymous ? RestApiUtil::RestApiUrlType::MethodCallAnon : RestApiUtil::RestApiUrlType::MethodCall,
                                    RestApiUtil::RestApiUrlExtensionType::V1,
                                    mMethodCallJobInfo.methodName);
    QNetworkRequest request(url);
    addAuthRawHeader(request);
    addRequestAttribute(request);
    return request;
}

QJsonDocument MethodCallJob::json() const
{
    QJsonObject jsonObj;
    // We need to convert to string
    jsonObj["message"_L1] = QString::fromUtf8(QJsonDocument(mMethodCallJobInfo.messageObj).toJson(QJsonDocument::Compact));
    const QJsonDocument postData = QJsonDocument(jsonObj);
    return postData;
}

bool MethodCallJob::MethodCallJobInfo::isValid() const
{
    // TODO verify if messageObj is empty
    return !methodName.isEmpty() /* && !messageObj.isEmpty()*/;
}

QDebug operator<<(QDebug d, const RocketChatRestApi::MethodCallJob::MethodCallJobInfo &t)
{
    d.space() << "messageObj:" << t.messageObj;
    d.space() << "methodName:" << t.methodName;
    d.space() << "anonymous:" << t.anonymous;
    return d;
}

#include "moc_methodcalljob.cpp"
