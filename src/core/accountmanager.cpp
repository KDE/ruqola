/*
   SPDX-FileCopyrightText: 2018-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "accountmanager.h"
#include "job/validateinviteserverjob.h"
#include "localdatabase/localdatabasebase.h"
#include "localdatabase/localdatabaseutils.h"
#include "managerdatapaths.h"
#include "texttospeech/texttospeechenqueueinfo.h"
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
#include "mcpserver/mcpservermanager.h"
#endif
#include "model/rocketchataccountfilterproxymodel.h"
#include "model/rocketchataccountmodel.h"
#include "notificationhistorymanager.h"
#include "notifications/notifierjob.h"
#include "rocketchataccount.h"
#include "rocketchataccountsettings.h"
#include "ruqola_debug.h"
#include "texttospeech/texttospeechenqueuemanager.h"
#if HAVE_TEXT_TO_SPEECH
#include <TextEditTextToSpeech/TextToSpeech>
#endif

#include "ruqola.h"
#include "ruqola_sound_debug.h"
#include "ruqolaglobalconfig.h"
#include "utils.h"

#if HAVE_ACTIVITY_SUPPORT
#include "activities/activitiesmanager.h"
#endif
#include <KLocalizedString>
#include <KNotification>
#include <QDir>
#include <QDirIterator>
#include <QPointer>
#include <QSettings>
#include <TextEmoticonsCore/UnicodeEmoticonManager>

using namespace Qt::Literals::StringLiterals;
namespace
{
// constexpr int currentDataBaseVersion = 1;
// Version 2 we need to delete local database as before we never supported remove room => we have some invalid rooms
// Version 3 Fix delete room. We need subscription database support
// Version 4 Fix account settings support
constexpr int currentDataBaseVersion = 4;
}

AccountManager::AccountManager(QObject *parent)
    : QObject(parent)
    , mRocketChatAccountModel(new RocketChatAccountModel(this))
    , mRocketChatAccountProxyModel(new RocketChatAccountFilterProxyModel(this))
#if HAVE_ACTIVITY_SUPPORT
    , mActivitiesManager(new ActivitiesManager(this))
#endif
    , mTextToSpeechEnqueueManager(new TextToSpeechEnqueueManager(this))
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
    , mMcpServerManager(new McpServerManager(this, this))
#endif
{
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
    mMcpServerManager->reloadConfig();
#endif
#if HAVE_ACTIVITY_SUPPORT
    mRocketChatAccountProxyModel->setActivitiesManager(mActivitiesManager);
    // TODO disable/enable account
#endif
    mRocketChatAccountProxyModel->setSourceModel(mRocketChatAccountModel);
    // ktextaddons generates its emoji set from emojibase, the one Rocket.Chat names its
    // emojis after, so there is nothing left for us to ship.
    TextEmoticonsCore::UnicodeEmoticonManager::self();
    loadAccount();
    connect(this, &AccountManager::activitiesChanged, mRocketChatAccountProxyModel, &RocketChatAccountFilterProxyModel::slotActivitiesChanged);
#if HAVE_TEXT_TO_SPEECH
    connect(TextEditTextToSpeech::TextToSpeech::self(),
            &TextEditTextToSpeech::TextToSpeech::aboutToSynthesize,
            this,
            &AccountManager::slotAboutToSynthesizeChanged);
#endif
}

AccountManager::~AccountManager() = default;

int AccountManager::accountNumber() const
{
    return mRocketChatAccountModel->accountNumber();
}

void AccountManager::updateMcpServerSettings()
{
#if HAVE_TEXT_AUTOGENERATE_MCP_PROTOCOL
    mMcpServerManager->reloadConfig();
#endif
}

#if HAVE_MCP_NO_STATELESS
void AccountManager::setMcpStatelessProtocolEnabled(bool enabled)
{
    mMcpServerManager->setStatelessProtocolEnabled(enabled);
}
#endif

bool AccountManager::showMessage(const ParseRocketChatUrlUtils::ParsingInfo &parseInfo)
{
    auto rocketChatAccount = mRocketChatAccountModel->accountFromServerUrl(parseInfo.serverHost);
    if (rocketChatAccount) {
        // const QString path{parseUrl.path()};
        qCDebug(RUQOLA_LOG) << " parseUrl " << parseInfo;
        // https://<server url>/channel/python?msg=sn3gEQom7NcLxTg5h
        setCurrentAccount(rocketChatAccount->accountName());
        // qDebug() << " account->accountName() : " << account->accountName();
        if (mCurrentAccount) {
            const QByteArray messageId = parseInfo.messageId.toLatin1();
            Q_EMIT mCurrentAccount->raiseWindow();
            Q_EMIT mCurrentAccount->selectChannelAndMessage(messageId, parseInfo.roomId, parseInfo.roomIdType, parseInfo.channelType);
        }
        return true;
    }
    return false;
}

void AccountManager::disconnectAccount(RocketChatAccount *account)
{
    // Everything linking this account to us, lambdas included: enumerating the signals one by one is
    // what let the notification lambda survive a disconnect.
    disconnect(account, nullptr, this, nullptr);
}

#if HAVE_ACTIVITY_SUPPORT
ActivitiesManager *AccountManager::activitiesManager() const
{
    return mActivitiesManager;
}
#endif

void AccountManager::connectToAccount(RocketChatAccount *account)
{
    connect(account, &RocketChatAccount::notification, this, [this, account](const NotificationInfo &info) {
        NotificationHistoryManager::self()->addNotification(info);

        switch (info.notificationType()) {
        case NotificationInfo::NotificationType::StandardMessage: {
            if (const Room *room = account->room(info.roomId())) {
                const QByteArray audioNotificationId = room->notificationOptions().audioNotificationValue();
                account->playSound(audioNotificationId);
            } else {
                qCWarning(RUQOLA_SOUND_LOG) << "Room doesn't exist!" << info.roomId();
            }
            auto job = new NotifierJob;
            NotificationInfo newNotification = info;
            if (mCurrentAccount && mCurrentAccount->accountName() != info.accountName()) {
                newNotification.setForceShowAccountName(true);
            }
            job->setInfo(newNotification);
            connect(job, &NotifierJob::switchToAccountAndRoomName, this, &AccountManager::slotSwitchToAccountAndRoomName);
            // The notification outlives the job, and the account can be removed while it is still on
            // screen, so don't capture it raw.
            connect(job, &NotifierJob::sendReply, this, [accountPtr = QPointer(account)](const QString &str, const QByteArray &roomId, const QByteArray &tmId) {
                if (!accountPtr) {
                    return;
                }
                if (tmId.isEmpty()) {
                    accountPtr->sendMessage(roomId, str);
                } else {
                    accountPtr->replyOnThread(roomId, tmId, str);
                }
                // qDebug() << " str" << str << " Room Name " << roomName;
            });
            job->start();
            break;
        }
        case NotificationInfo::NotificationType::ConferenceCall:
        case NotificationInfo::NotificationType::NewRoom: {
            break;
        }
        }
    });
    connect(account, &RocketChatAccount::updateNotification, this, &AccountManager::updateNotification);
    connect(account, &RocketChatAccount::roomNeedAttention, this, &AccountManager::roomNeedAttention);
    connect(account, &RocketChatAccount::logoutDone, this, &AccountManager::logoutAccountDone);
    connect(account, &RocketChatAccount::activitiesChanged, this, &AccountManager::activitiesChanged);
}

void AccountManager::slotSwitchToAccountAndRoomName(const QString &accountName, const QByteArray &roomId, const QString &channelType)
{
    setCurrentAccount(accountName);
    QString linkRoom;
    if (channelType == u'c') {
        linkRoom = u"ruqola:/room/%1"_s.arg(QString::fromLatin1(roomId));
    } else {
        linkRoom = u"ruqola:/user/%1"_s.arg(QString::fromLatin1(roomId));
    }
    if (mCurrentAccount) {
        Q_EMIT mCurrentAccount->raiseWindow();
        Q_EMIT mCurrentAccount->openLinkRequested(linkRoom);
    }
}

AccountManager::MigrateDatabaseTypes AccountManager::needToHandleDataMigration()
{
    if (RuqolaGlobalConfig::self()->databaseVersion() == 0 && currentDataBaseVersion == 1) {
        return MigrateDatabaseType::All;
    } else if (RuqolaGlobalConfig::self()->databaseVersion() == 1 && currentDataBaseVersion == 2) {
        return MigrateDatabaseType::DatabaseWithoutLogger;
    } else if (RuqolaGlobalConfig::self()->databaseVersion() == 2 && currentDataBaseVersion == 3) {
        return MigrateDatabaseType::DatabaseWithoutLogger;
    } else if (RuqolaGlobalConfig::self()->databaseVersion() < 3 && currentDataBaseVersion == 4) {
        return MigrateDatabaseType::DatabaseWithoutLogger;
    } else if (RuqolaGlobalConfig::self()->databaseVersion() == 3 && currentDataBaseVersion == 4) {
        return MigrateDatabaseType::DatabaseAccounts;
    }
    return MigrateDatabaseType::None;
}

TextToSpeechEnqueueManager *AccountManager::textToSpeechEnqueueManager() const
{
    return mTextToSpeechEnqueueManager;
}

void AccountManager::slotAboutToSynthesizeChanged(qsizetype previousId, qsizetype currentId)
{
    // qDebug() << " previousId " << previousId << " currentId " << currentId;
    if (previousId != -1) {
        const TextToSpeechEnqueueInfo info = mTextToSpeechEnqueueManager->value(previousId);
        // qDebug() << " previous info " << info;
        if (info.isValid()) {
            RocketChatAccount *account = mRocketChatAccountModel->account(info.accountName());
            if (account) {
                account->updateTextToSpeech(info.roomId(), info.messageId(), false);
            }
        }
        // qDebug() << " enqueue list " << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList() << "previousId " << previousId;
    }
    if (currentId != -1) {
        const TextToSpeechEnqueueInfo info = mTextToSpeechEnqueueManager->value(currentId);
        // qDebug() << " current info " << info;
        if (info.isValid()) {
            RocketChatAccount *account = mRocketChatAccountModel->account(info.accountName());
            if (account) {
                account->updateTextToSpeech(info.roomId(), info.messageId(), true);
            }
            // qDebug() << " enqueue list " << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList() << "currentId " << currentId;
        }
    } else {
        mTextToSpeechEnqueueManager->clear();
        // qDebug() << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList();
    }
}

QStringList AccountManager::databasePathsToRemoved(AccountManager::MigrateDatabaseTypes types)
{
    QStringList lst;
    if (types & AccountManager::MigrateDatabaseType::DatabaseRooms) {
        lst.append(LocalDatabaseUtils::localRoomsDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseAccounts) {
        lst.append(LocalDatabaseUtils::localAccountsDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseE2E) {
        lst.append(LocalDatabaseUtils::localE2EDatabasePath());
        lst.append(LocalDatabaseUtils::localE2ERoomsDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseRoomPendingTypedInfo) {
        lst.append(LocalDatabaseUtils::localRoomPendingTypedInfoDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseRoomSubscriptions) {
        lst.append(LocalDatabaseUtils::localRoomSubscriptionsDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseMessages) {
        lst.append(LocalDatabaseUtils::localMessagesDatabasePath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseLogger) {
        lst.append(LocalDatabaseUtils::localMessageLoggerPath());
    }
    if (types & AccountManager::MigrateDatabaseType::DatabaseGlobal) {
        lst.append(LocalDatabaseUtils::localGlobalDatabasePath());
    }
    return lst;
}

void AccountManager::loadAccount()
{
    const AccountManager::MigrateDatabaseTypes needDatabaseMigration = needToHandleDataMigration();
    if (needDatabaseMigration != AccountManager::MigrateDatabaseType::None) {
        RuqolaGlobalConfig::self()->setDatabaseVersion(currentDataBaseVersion);
        RuqolaGlobalConfig::self()->save();

        const QStringList lst = databasePathsToRemoved(needDatabaseMigration);
        qCDebug(RUQOLA_LOG) << " Delete database : " << lst;
        for (const QString &path : lst) {
            QDir dir(path);
            if (dir.exists()) {
                if (!dir.removeRecursively()) {
                    qCWarning(RUQOLA_LOG) << "Impossible to remove database from " << dir.absolutePath();
                }
            }
        }
    }

    qCDebug(RUQOLA_LOG) << " void AccountManager::loadAccount()" << ManagerDataPaths::self()->path(ManagerDataPaths::Config, QString());
    QDirIterator it(ManagerDataPaths::self()->path(ManagerDataPaths::Config, QString()),
                    QStringList{u"ruqola.conf"_s},
                    QDir::AllEntries | QDir::NoSymLinks | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    QList<RocketChatAccount *> lstAccounts;
    while (it.hasNext()) {
        const QString val = it.next();
        qCDebug(RUQOLA_LOG) << "Account found list.at(i)" << val;
        auto account = new RocketChatAccount(val);
        if (account->settings()->isValid()) {
            connectToAccount(account);
            lstAccounts.append(account);
        } else {
            account->deleteLater();
        }
    }

    mRocketChatAccountModel->setAccounts(lstAccounts);

    const QSettings settings;
    const QString currentAccount = settings.value("currentAccount"_L1, QString()).toString();
    if (currentAccount.isEmpty()) {
        auto account = mRocketChatAccountModel->account(0);
        if (account && account->accountEnabled()) {
            // Use first one
            mCurrentAccount = account;
        }
    } else {
        selectAccount(currentAccount);
        if (!mCurrentAccount) {
            // Use first one
            auto account = mRocketChatAccountModel->account(0);
            if (account && account->accountEnabled()) {
                mCurrentAccount = account;
            }
        }
    }
    mRocketChatAccountProxyModel->setAccountOrder(RuqolaGlobalConfig::self()->accountOrder());
}

RocketChatAccountFilterProxyModel *AccountManager::rocketChatAccountProxyModel() const
{
    return mRocketChatAccountProxyModel;
}

RocketChatAccount *AccountManager::account() const
{
    return mCurrentAccount;
}

void AccountManager::addInvitedAccount(const AccountManagerInfo &info)
{
    auto job = new ValidateInviteServerJob(this);
    job->setInfo(info);
    connect(job, &ValidateInviteServerJob::tokenIsInvalid, this, []() {
        auto notification = new KNotification(u"Invite-Account-Invalid"_s, KNotification::CloseOnTimeout);
        notification->setTitle(i18n("Invalid invite token"));
        notification->setText(i18n("Invite Token is invalid. Creating account canceled."));
        notification->sendEvent();
    });
    connect(job, &ValidateInviteServerJob::tokenIsValid, this, [](const AccountManager::AccountManagerInfo &info) {
        Q_EMIT Ruqola::self()->addInviteServer(info);
    });
    job->start();
}

void AccountManager::addAccount(AccountManagerInfo &&info)
{
    const QString newAccountName = Utils::createUniqueAccountName(accountsName(), info.accountName);
    auto account = new RocketChatAccount();
    account->setAccountName(newAccountName);
    account->setServerUrl(info.serverUrl);
    auto settings = account->settings();
    settings->setAccountEnabled(info.enabled);
    settings->setActivities(info.activitiesSettings.activities);
    settings->setActivityEnabled(info.activitiesSettings.enabled);
    settings->setInviteToken(info.inviteToken);
    if (info.authMethodType == AuthenticationManager::AuthMethodType::Password) {
        settings->setUserName(info.userName);
        settings->setPassword(info.password);
    } else if (info.authMethodType == AuthenticationManager::AuthMethodType::PersonalAccessToken) {
        settings->setAuthToken(info.token);
        settings->setUserId(info.userId);
    } else {
        // TODO for other authMethodType ?
        // google used ?
        // Fb ?
        // Gitlab ?
        // GitHub ?
    }
    settings->setAuthMethodType(info.authMethodType);
    connectToAccount(account);
    addAccount(account);
}

void AccountManager::modifyAccount(AccountManagerInfo &&info)
{
    RocketChatAccount *account = mRocketChatAccountModel->account(info.accountName);
    if (account) {
        auto settings = account->settings();
        settings->setDisplayName(info.displayName);
        account->setServerUrl(info.serverUrl);
        settings->setAuthMethodType(info.authMethodType);
        settings->setActivities(info.activitiesSettings.activities);
        settings->setActivityEnabled(info.activitiesSettings.enabled);
        if (info.authMethodType == AuthenticationManager::AuthMethodType::Password) {
            settings->setUserName(info.userName);
            // TODO add password ???
        } else if (info.authMethodType == AuthenticationManager::AuthMethodType::PersonalAccessToken) {
            settings->setAuthToken(info.token);
            settings->setUserId(info.userId);
        } else {
            // TODO ????
        }
        // Last, so that a reconnection picks up the settings written above. Enabling/disabling is a
        // network-state matter, not a signal-wiring one: a disconnected account emits nothing.
        account->setAccountEnabled(info.enabled);
        Q_EMIT accountsChanged();
    }
}

RocketChatAccount *AccountManager::accountFromName(const QString &accountName)
{
    return mRocketChatAccountModel->account(accountName);
}

QStringList AccountManager::accountsName() const
{
    return mRocketChatAccountModel->accountsName();
}

bool AccountManager::isEmpty() const
{
    return mRocketChatAccountModel->isEmpty();
}

void AccountManager::addAccount(RocketChatAccount *account)
{
    const bool wasEmpty = isEmpty();
    mRocketChatAccountModel->insertAccount(account);
    if (wasEmpty) {
        const QString accountName = account->accountName();
        setCurrentAccount(accountName);
    }
    Q_EMIT accountsChanged();
}

void AccountManager::selectAccount(const QString &accountName)
{
    RocketChatAccount *account = mRocketChatAccountModel->account(accountName);
    if (account && account->accountEnabled()) {
        mCurrentAccount = account;
    } else {
        mCurrentAccount = nullptr;
        qCWarning(RUQOLA_LOG) << "AccountName " << accountName << " is not found on system.";
    }
}

void AccountManager::setCurrentAccount(const QString &accountName)
{
    RocketChatAccount *account = mRocketChatAccountModel->account(accountName);
    if (account) {
        if (mCurrentAccount != account) {
            QSettings settings;
            settings.setValue("currentAccount"_L1, accountName);
            settings.sync();
            mCurrentAccount = account;
            Q_EMIT currentAccountChanged();
        }
    } else {
        qCWarning(RUQOLA_LOG) << "AccountName " << accountName << " is not found on system. Fallback to default one.";
    }
}

QString AccountManager::currentAccount() const
{
    return mCurrentAccount ? mCurrentAccount->accountName() : QString();
}

void AccountManager::removeLogs(const QString &accountName)
{
    const QString directory = LocalDatabaseUtils::localMessageLoggerPath() + accountName;
    removeDirectory(directory);
}

void AccountManager::removeDatabaseAccount(const QString &accountName)
{
    if (accountName.isEmpty()) {
        return;
    }
    // Sqlite connections are process-wide and outlive the account: close them before removing the
    // files, otherwise re-adding an account with the same name would reuse a connection pointing at
    // a deleted file (writes lost, tables gone).
    LocalDatabaseBase::removeDataBaseConnections(accountName);
    {
        const QString directory = LocalDatabaseUtils::localAccountsDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localMessagesDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localRoomsDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localGlobalDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localE2EDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localRoomPendingTypedInfoDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localRoomSubscriptionsDatabasePath() + accountName;
        removeDirectory(directory);
    }
    {
        const QString directory = LocalDatabaseUtils::localE2ERoomsDatabasePath() + accountName;
        removeDirectory(directory);
    }
}

void AccountManager::removeDirectory(const QString &directory)
{
    QDir dir(directory);
    if (dir.exists()) {
        if (!dir.removeRecursively()) {
            qCWarning(RUQOLA_LOG) << " Impossible to remove directory : " << directory;
        }
    }
}

void AccountManager::removeAccount(const QString &accountName, bool removeLogFiles)
{
    auto account = mRocketChatAccountModel->removeAccount(accountName);
    if (!account) {
        return;
    }
    disconnectAccount(account);
    removeDatabaseAccount(accountName);
    if (removeLogFiles) {
        removeLogs(accountName);
    }
    if (mRocketChatAccountModel->accountNumber() > 0) {
        auto fallbackAccount = mRocketChatAccountModel->account(0);
        if (fallbackAccount && fallbackAccount->accountEnabled()) {
            QSettings settings;
            settings.setValue("currentAccount"_L1, fallbackAccount->accountName());
            settings.sync();
            mCurrentAccount = fallbackAccount;
        } else {
            QSettings settings;
            settings.remove("currentAccount"_L1);
            settings.sync();
            mCurrentAccount = nullptr;
        }
    } else {
        QSettings settings;
        settings.remove("currentAccount"_L1);
        settings.sync();
        mCurrentAccount = nullptr;
    }
    Q_EMIT currentAccountChanged();
    account->deleteLater();
    Q_EMIT accountsChanged();
}

RocketChatAccountModel *AccountManager::rocketChatAccountModel() const
{
    return mRocketChatAccountModel;
}

QList<AccountManager::AccountDisplayInfo> AccountManager::accountDisplayInfoSorted() const
{
    QList<AccountManager::AccountDisplayInfo> lst;
    auto model = rocketChatAccountProxyModel();
    const auto total = model->rowCount();
    lst.reserve(total);
    for (int i = 0; i < total; ++i) {
        const auto index = model->index(i, 0);
        auto account = index.data(RocketChatAccountModel::Account).value<RocketChatAccount *>();
        if (account && account->accountEnabled()) {
            AccountManager::AccountDisplayInfo info;
            info.name = account->settings()->displayName();
            info.icon = Utils::iconFromAccount(account);
            lst.append(std::move(info));
        }
    }
    return lst;
}

QDebug operator<<(QDebug d, const AccountManager::AccountManagerInfo &t)
{
    d.space() << "authenticationInfos" << t.authenticationInfos;
    d.space() << "displayName" << t.displayName;
    d.space() << "accountName" << t.accountName;
    d.space() << "userName" << t.userName;
    d.space() << "serverUrl" << t.serverUrl;
    d.space() << "token is empty?" << !t.token.isEmpty();
    d.space() << "userId" << t.userId;
    d.space() << "authMethodType" << t.authMethodType;
    d.space() << "canResetPassword" << t.canResetPassword;
    d.space() << "enabled" << t.enabled;
    d.space() << "canRegisterAccount" << t.canRegisterAccount;
    d.space() << "activities" << t.activitiesSettings.activities;
    d.space() << "activities enabled" << t.activitiesSettings.enabled;
    d.space() << "invite token" << t.inviteToken;
    return d;
}

#include "moc_accountmanager.cpp"
