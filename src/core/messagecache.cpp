/*
   SPDX-FileCopyrightText: 2020 David Faure <faure@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "messagecache.h"

#include "chat/getmessagejob.h"
#include "connection.h"
#include "model/threadmessagemodel.h"
#include "rocketchataccount.h"
#include "ruqola_debug.h"
#include <QJsonArray>

#include "chat/getthreadmessagesjob.h"

using namespace Qt::Literals::StringLiterals;
MessageCache::MessageCache(RocketChatAccount *account, QObject *parent)
    : QObject(parent)
    , mRocketChatAccount(account)
{
}

MessageCache::~MessageCache() = default;

ThreadMessageModel *MessageCache::threadMessageModel(const QByteArray &threadMessageId)
{
    ThreadMessageModel *cachedModel = mThreadMessageModels.object(threadMessageId);
    if (cachedModel) {
        return cachedModel;
    } else if (!mThreadMessageJobs.contains(threadMessageId)) {
        // Load the base msg of the thread
        auto job = new RocketChatRestApi::GetThreadMessagesJob(this);
        job->setThreadMessageId(threadMessageId);
        connect(job, &RocketChatRestApi::GetThreadMessagesJob::getThreadMessagesDone, this, &MessageCache::slotGetThreadMessagesDone);
        connect(job, &RocketChatRestApi::GetThreadMessagesJob::failed, this, [this, threadMessageId]() {
            mThreadMessageJobs.remove(threadMessageId);
        });
        if (!startJob(job)) {
            qCDebug(RUQOLA_LOG) << "Impossible to start GetThreadMessagesJob";
        } else {
            mThreadMessageJobs.insert(threadMessageId, job);
        }
    }
    return nullptr;
}

Message *MessageCache::messageForId(const QByteArray &messageId)
{
    Message *cachedMessage = mMessages.object(messageId);
    if (cachedMessage) {
        return cachedMessage;
    } else if (!mMessageJobs.contains(messageId)) {
#if 0
        auto job = new RocketChatRestApi::MethodCallJob(this);

        const RocketChatRestApi::MethodCallJob::MethodCallJobInfo info = generateMethodCallInfo(messageId);
        job->setMethodCallJobInfo(info);
        connect(job, &RocketChatRestApi::MethodCallJob::methodCallDone, this, [this, messageId](const QJsonObject &replyObj) {
            slotGetSingleMessageDone(replyObj, messageId);
        });
        connect(job, &RocketChatRestApi::MethodCallJob::failed, this, [this, messageId]() {
            mMessageJobs.remove(messageId);
        });
        if (!startJob(job)) {
            qCWarning(RUQOLA_LOG) << "Impossible to start MethodCallJobInfo/getSingleMessage job";
        } else {
            mMessageJobs.insert(messageId, job);
        }
#else
        if (mRocketChatAccount && mRocketChatAccount->restApi()) {
            auto job = new RocketChatRestApi::GetMessageJob(this);
            job->setMessageId(messageId);
            mRocketChatAccount->restApi()->initializeRestApiJob(job);
            connect(job, &RocketChatRestApi::GetMessageJob::getMessageDone, this, [this, messageId](const QJsonObject &replyObj) {
                slotGetSingleMessageDone(replyObj, messageId);
            });
            connect(job, &RocketChatRestApi::MethodCallJob::failed, this, [this, messageId]() {
                mMessageJobs.remove(messageId);
            });
            if (!startJob(job)) {
                qCWarning(RUQOLA_LOG) << "Impossible to start MethodCallJobInfo/getSingleMessage job";
            } else {
                mMessageJobs.insert(messageId, job);
            }
        }

#endif
    }
    return nullptr;
}

void MessageCache::slotGetThreadMessagesDone(const QJsonObject &obj, const QByteArray &threadMessageId)
{
    ThreadMessageModel *model = mThreadMessageModels.object(threadMessageId);
    if (!model) {
        model = new ThreadMessageModel;
        model->parseThreadMessages(obj);
        mThreadMessageModels.insert(threadMessageId, model);
    } else {
        model->loadMoreThreadMessages(obj);
    }
    mThreadMessageJobs.remove(threadMessageId);
    Q_EMIT modelLoaded();
}

void MessageCache::slotGetSingleMessageDone(const QJsonObject &obj, const QByteArray &messageId)
{
    mMessageJobs.remove(messageId);
    if (obj.contains("message"_L1)) {
        const QJsonObject msgObject = obj["message"_L1].toObject();
        if (msgObject.isEmpty()) {
            qCWarning(RUQOLA_LOG) << " Message " << messageId << " does not exist. It was removed it seems";
            // TODO load from attachment info ???
        } else {
            auto message = new Message;
            message->parseMessage(msgObject, false, nullptr);
            const QByteArray msgId = message->messageId();
            Q_ASSERT(messageId == msgId);
            mMessages.insert(msgId, message);
            Q_EMIT messageLoaded(msgId);
        }
    } else {
        qCWarning(RUQOLA_LOG) << " Message " << messageId << " invalid" << obj;
    }
}

bool MessageCache::startJob(RocketChatRestApi::RestApiAbstractJob *job)
{
    mRocketChatAccount->restApi()->initializeRestApiJob(job);
    return job->start();
}

RocketChatRestApi::MethodCallJob::MethodCallJobInfo MessageCache::generateMethodCallInfo(const QByteArray &messageId)
{
    RocketChatRestApi::MethodCallJob::MethodCallJobInfo info;
    info.methodName = u"getSingleMessage"_s;
    const QJsonArray params{QString::fromLatin1(messageId)};
    info.messageObj = mRocketChatAccount->ddp()->generateJsonObject(info.methodName, params);
    info.anonymous = false;
    return info;
}

#include "moc_messagecache.cpp"
