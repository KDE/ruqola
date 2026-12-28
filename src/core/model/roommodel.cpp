/*

 * SPDX-FileCopyrightText: 2016 Riccardo Iaconelli <riccardo@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 *
 */

#include "roommodel.h"
#include "accountroomsettings.h"
#include "encryption/e2ekeymanager.h"
#include "localdatabase/localdatabasemanager.h"
#include "rocketchataccount.h"
#include "ruqola_rooms_debug.h"
#include "ruqolaserverconfig.h"
#include "teams/teaminfo.h"
#include "user.h"
#include "usersforroommodel.h"
#include <KLocalizedString>

#include <QIcon>
#include <QJsonArray>

using namespace Qt::Literals::StringLiterals;
RoomModel::RoomModel(RocketChatAccount *account, QObject *parent)
    : QAbstractListModel(parent)
    , mRocketChatAccount(account)
{
    // The account is not fully constructed yet (it owns this model), so its categories are only
    // read when its preferences change.
    connect(account, &RocketChatAccount::ownUserUiPreferencesChanged, this, [this] {
        if (const QList<Category> categories = mRocketChatAccount->ownUserPreferences().categories(); categories != mCategories) {
            mCategories = categories;
            Q_EMIT categoriesChanged();
        }
        const int rc = rowCount();
        if (rc > 0) {
            Q_EMIT dataChanged(index(0), index(rc - 1), {RoomRoles::RoomSection});
        }
    });
}

QList<Category> RoomModel::categories() const
{
    return mRocketChatAccount ? mRocketChatAccount->ownUserPreferences().categories() : QList<Category>{};
}

RoomModel::~RoomModel()
{
    // VERIFY qDeleteAll(mRoomsList);
}

void RoomModel::clear()
{
    if (!mRoomsList.isEmpty()) {
        beginResetModel();
        qDeleteAll(mRoomsList);
        mRoomsList.clear();
        endResetModel();
    }
}

void RoomModel::cleanRoomHistory()
{
    for (Room *r : std::as_const(mRoomsList)) {
        if (r->canCleanHistory()) {
            r->clearHistory();
        }
    }
}

QList<Room *> RoomModel::findRoomNameConstains(const QString &str) const
{
    QList<Room *> rooms;
    for (Room *r : std::as_const(mRoomsList)) {
        if (r->displayRoomName().contains(str, Qt::CaseInsensitive)) {
            rooms.append(r);
        }
    }
    return rooms;
}

Room *RoomModel::findRoom(const QByteArray &roomID) const
{
#ifndef NDEBUG
    const int nbRoomWithSameRoomId = std::count_if(mRoomsList.begin(), mRoomsList.end(), [&roomID](Room *r) {
        return r->roomId() == roomID;
    });
    if (nbRoomWithSameRoomId > 1) {
        qWarning() << "RoomModel::findRoom found more than 1 room : roomId" << roomID << " count " << nbRoomWithSameRoomId;
    }
#endif

    for (Room *r : std::as_const(mRoomsList)) {
        if (r->roomId() == roomID) {
            return r;
        }
    }
    return nullptr;
}

int RoomModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) { // flat model
        return 0;
    }
    return mRoomsList.size();
}

QVariant RoomModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= mRoomsList.count()) {
        return {};
    }

    Room *r = mRoomsList.at(index.row());

    switch (role) {
    case Qt::DisplayRole: {
        if (!r->parentRid().isEmpty()) {
            return r->fName();
        } else {
            if (mRocketChatAccount) {
                if (mRocketChatAccount->ruqolaServerConfig()->useRealName()) {
                    return r->displayFName();
                } else {
                    if (r->channelType() == Room::RoomType::Direct) {
                        return r->name();
                    } else {
                        if (r->fName().isEmpty()) {
                            return r->name();
                        } else {
                            return r->fName();
                        }
                    }
                }
            } else {
                return r->name();
            }
        }
        break;
    }
    case RoomModel::RoomName:
        return r->name();
    case RoomModel::RoomFName:
        return r->displayFName();
    case RoomModel::RoomId:
        return r->roomId();
    case RoomModel::RoomSelected:
        return r->selected();
    case RoomModel::RoomType:
        return QVariant::fromValue(r->channelType());
    case RoomModel::RoomOwnerUserId:
        return r->roomCreatorUserId();
    case RoomModel::RoomOwnerUserName:
        return r->roomOwnerUserName();
    case RoomModel::RoomTopic:
        return r->topic();
    case RoomModel::RoomMutedUsers:
        return r->mutedUsers();
    case RoomModel::RoomJitsiTimeout:
        return r->jitsiTimeout();
    case RoomModel::RoomReadOnly:
        return r->readOnly();
    case RoomModel::RoomAnnouncement:
        return r->announcement();
    case RoomModel::RoomUnread:
        return r->unread();
    case RoomModel::RoomOpen:
        return r->open();
    case RoomModel::RoomAlert:
        return r->alert();
    case RoomModel::RoomFavorite:
        return r->favorite();
    case RoomModel::RoomSection:
        return QVariant::fromValue(section(r));
    case RoomModel::RoomIcon:
    case Qt::DecorationRole:
        return r->icon();
    case RoomModel::RoomUserMentions:
        return r->userMentions();
    case RoomModel::RoomIgnoredUsers:
        return r->ignoredUsers();
    case RoomModel::RoomAutotranslateLanguage:
        return r->autoTranslateLanguage();
    case RoomModel::RoomDirectChannelUserId:
        return r->directChannelUserId();
    case RoomModel::RoomAvatarInfo:
        return QVariant::fromValue(r->avatarInfo());
    case RoomModel::RoomTeamId:
        return r->teamInfo().teamId();
    case RoomModel::RoomTeamIsMain:
        return r->teamInfo().mainTeam();
    case RoomModel::RoomLastMessageAt:
        return r->lastMessageAt();
    case RoomModel::UserOffline:
        return userOffline(r);
    case RoomModel::HideBadgeForMention:
        return r->hideBadgeForMention();
    case RoomModel::RoomGroupMentions:
        return r->groupMentions();
    case RoomModel::RoomThreadUnread:
        return r->threadUnread().count();
    case Qt::ToolTipRole:
        return generateToolTip(r);
    case RoomModel::RoomUnreadToolTip:
        return generateUnreadToolTip(r);
    case RoomModel::RoomMentionsInfoType:
        return QVariant::fromValue(mentionsInfoType(r));
    case RoomModel::RoomHasPendingMessageTyped: {
        return hasPendingMessageTyped(r);
    }
    case RoomModel::RoomCategory: {
        return r->category();
    }
    }
    return {};
}

bool RoomModel::hasPendingMessageTyped(Room *r) const
{
    const auto result = mRocketChatAccount ? mRocketChatAccount->accountRoomSettings()->hasPendingMessageTyped(r->roomId()) : false;
    return result;
}

void RoomModel::addRoom(const QByteArray &roomID, const QString &roomName, bool selected)
{
    if (roomID.isEmpty() || roomName.isEmpty()) {
        qCDebug(RUQOLA_ROOMS_LOG) << " Impossible to add a room";
        return;
    }
    qCDebug(RUQOLA_ROOMS_LOG) << "Adding room : roomId: " << roomID << " room Name " << roomName << " isSelected : " << selected;

    Room *r = createNewRoom();
    r->setRoomId(roomID);
    r->setName(roomName);
    r->setSelected(selected);
    if (!addRoom(r)) {
        qCWarning(RUQOLA_ROOMS_LOG) << "Failed to add room";
    }
}

Room *RoomModel::createNewRoom()
{
    return new Room(mRocketChatAccount, this);
}

void RoomModel::emitRoomDataChanged(Room *room, const QList<int> &roles)
{
    if (!room) {
        return;
    }
    const int row = mRoomsList.indexOf(room);
    if (row < 0) {
        return;
    }
    const QModelIndex idx = index(row, 0);
    Q_EMIT dataChanged(idx, idx, roles);
}

void RoomModel::getUnreadAlertFromAccount(bool &hasAlert, int &nbUnread, bool &hasMentions) const
{
    for (int i = 0; i < mRoomsList.count(); ++i) {
        const Room *const room = mRoomsList.at(i);
        if (room->open()) {
            if (room->alert()) {
                hasAlert = true;
                if (room->channelType() == Room::RoomType::Direct) {
                    hasMentions = true;
                }
            }
            nbUnread += room->unread();
            if (room->userMentions()) {
                hasMentions = true;
            }
        }
    }
}

QByteArray RoomModel::updateSubscriptionRoom(const QJsonObject &roomData)
{
    // Use "_id"
    QByteArray rId = roomData.value("rid"_L1).toString().toLatin1();
    if (rId.isEmpty()) {
        rId = roomData.value("_id"_L1).toString().toLatin1();
    }
#ifndef NDEBUG
    const int nbRoomWithSameRoomId = std::count_if(mRoomsList.begin(), mRoomsList.end(), [&rId](Room *r) {
        return r->roomId() == rId;
    });
    if (nbRoomWithSameRoomId > 1) {
        qWarning() << "RoomModel::updateSubscriptionRoom found more than 1 room : roomId" << rId << " count " << nbRoomWithSameRoomId;
    }
#endif

    if (!rId.isEmpty()) {
        const int roomCount = mRoomsList.size();
        for (int i = 0; i < roomCount; ++i) {
            Room *room = mRoomsList.at(i);
            if (room->roomId() == rId) {
                qCDebug(RUQOLA_ROOMS_LOG) << " void RoomModel::updateSubscriptionRoom(const QJsonArray &array) room found:" << room->roomId();
                room->updateSubscriptionRoom(roomData);
                if (mRocketChatAccount) {
                    (void)mRocketChatAccount->e2eKeyManager()->decryptRoomSessionKeys(room);
                    // A member may have just shared the room key with us through the
                    // subscription; without importing it the room stays unable to encrypt.
                    (void)mRocketChatAccount->e2eKeyManager()->processSuggestedRoomKey(room);
                }
                Q_EMIT dataChanged(createIndex(i, 0), createIndex(i, 0));

                break;
            }
        }
    } else {
        qCWarning(RUQOLA_ROOMS_LOG) << "RoomModel::updateSubscriptionRoom incorrect jsonobject " << roomData;
    }
    return rId;
}

void RoomModel::deserializeRoom(const QJsonObject &room)
{
    Room *r = createNewRoom();
    Room::deserialize(r, room);
    qCDebug(RUQOLA_ROOMS_LOG) << "Inserting room" << r->name() << r->roomId() << r->topic();
    if (!addRoom(r)) {
        qCWarning(RUQOLA_ROOMS_LOG) << "Impossible to insert Room";
    }
}

QByteArray RoomModel::insertRoom(const QJsonObject &room)
{
    Room *r = createNewRoom();
    r->parseInsertRoom(room);
    QByteArray roomId = r->roomId();
    qCDebug(RUQOLA_ROOMS_LOG) << "Inserting room" << r->name() << r->roomId() << r->topic();
    if (addRoom(r)) {
        return r->roomId();
    }
    return roomId;
}

QByteArray RoomModel::addRoom(const QJsonObject &room)
{
    Room *r = createNewRoom();
    r->parseSubscriptionRoom(room);
    qCDebug(RUQOLA_ROOMS_LOG) << "Adding room subscription" << r->name() << r->roomId() << r->topic();
    if (!addRoom(r)) {
        // qCWarning(RUQOLA_ROOMS_LOG) << "Impossible to add room: " << r->name();
        return {};
    }
    if (mRocketChatAccount) {
        (void)mRocketChatAccount->e2eKeyManager()->decryptRoomSessionKeys(r);
        // The subscription can already carry a room key another member encrypted for us.
        (void)mRocketChatAccount->e2eKeyManager()->processSuggestedRoomKey(r);
    }
    return r->roomId();
}

Room::TeamRoomInfo RoomModel::roomFromTeamId(const QByteArray &teamId)
{
    for (int row = 0; row < rowCount(); ++row) {
        const QModelIndex modelIndex = index(row, 0);
        if (modelIndex.data(RoomModel::RoomTeamIsMain).toBool()) {
            if (modelIndex.data(RoomModel::RoomTeamId).toByteArray() == teamId) {
                const Room::TeamRoomInfo teamInfo{
                    .teamName = modelIndex.data(RoomModel::RoomName).toString(),
                    .teamIdentifier = modelIndex.data(RoomModel::RoomId).toByteArray(),
                };
                return teamInfo;
            }
        }
    }
    return {};
}

bool RoomModel::addRoom(Room *room)
{
    qCDebug(RUQOLA_ROOMS_LOG) << " void RoomModel::addRoom(const Room &room)" << room->name();
    const int roomCount = mRoomsList.count();
    for (int i = 0; i < roomCount; ++i) {
        if (mRoomsList.at(i)->roomId() == room->roomId()) {
            qCWarning(RUQOLA_ROOMS_LOG) << " room already exist " << room->roomId() << " A bug ? ";
            delete room;
            return false;
        }
    }
    beginInsertRows(QModelIndex(), roomCount, roomCount);
    qCDebug(RUQOLA_ROOMS_LOG) << "Inserting room at position" << roomCount << " room name " << room->name();
    mRoomsList.append(room);
    endInsertRows();

    connect(room, &Room::unreadChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomUnread, RoomSection, RoomUnreadToolTip, Qt::ToolTipRole});
        Q_EMIT needToUpdateNotification();
    });
    connect(room, &Room::alertChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomAlert, RoomSection, RoomUnreadToolTip, RoomMentionsInfoType, Qt::ToolTipRole});
        Q_EMIT needToUpdateNotification();
    });
    connect(room, &Room::favoriteChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomFavorite, RoomSection});
    });
    connect(room, &Room::channelTypeChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomType, RoomSection, Qt::DisplayRole, RoomIcon});
    });
    connect(room, &Room::parentRidChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomSection, Qt::DisplayRole});
    });
    connect(room, &Room::teamInfoChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomTeamId, RoomTeamIsMain, RoomSection});
    });
    connect(room, &Room::notificationOptionsChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomSection, HideBadgeForMention, RoomUnreadToolTip, RoomMentionsInfoType, Qt::ToolTipRole});
    });
    connect(room, &Room::pendingTypedChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomSection, Qt::DisplayRole});
    });
    connect(room, &Room::categoryChanged, this, [this, room] {
        emitRoomDataChanged(room, {RoomCategory});
    });

    connect(room, &Room::openChanged, this, [this](const QByteArray &roomId) {
        Q_EMIT needToUpdateNotification();
        Q_EMIT openChanged(roomId);
    });
    connect(room, &Room::needAttention, this, &RoomModel::roomNeedAttention);

    Q_EMIT needToUpdateNotification();
    return true;
}

void RoomModel::removeRoom(const QByteArray &roomId)
{
    if (roomId.isEmpty()) {
        return;
    }
    const int roomCount = mRoomsList.count();
    for (int i = 0; i < roomCount; ++i) {
        if (mRoomsList.at(i)->roomId() == roomId) {
            Q_EMIT roomRemoved(roomId);
            beginRemoveRows(QModelIndex(), i, i);
            mRoomsList.takeAt(i)->deleteLater();
            endRemoveRows();
            if (mRocketChatAccount) {
                mRocketChatAccount->localDatabaseManager()->deleteRoom(mRocketChatAccount->accountName(), roomId);
            }
            break;
        }
    }
}

void RoomModel::updateSubscription(const QJsonArray &array)
{
    const QString actionName = array[0].toString();
    const QJsonObject roomData = array[1].toObject();
    if (actionName == "removed"_L1) {
        qCDebug(RUQOLA_ROOMS_LOG) << "REMOVE ROOM name " << " rid " << roomData.value("rid"_L1);
        if (mRocketChatAccount) {
            const QByteArray subscriptionId = roomData.value("_id"_L1).toString().toLatin1();
            mRocketChatAccount->deleteRoomSubscription(subscriptionId);
        }
        const QByteArray roomId = roomData.value("rid"_L1).toString().toLatin1();
        removeRoom(roomId);
    } else if (actionName == "inserted"_L1) {
        const QByteArray rId = roomData.value("rid"_L1).toString().toLatin1();
        const QByteArray subscriptionId = roomData.value("_id"_L1).toString().toLatin1();
        qCDebug(RUQOLA_ROOMS_LOG) << "INSERT ROOM  name " << roomData.value("name"_L1) << " subscriptionId " << subscriptionId << " roomId " << rId;

        if (const auto roomId = addRoom(roomData); roomId.isEmpty()) {
            qCWarning(RUQOLA_ROOMS_LOG) << "Impossible to add room";
        } else {
            if (mRocketChatAccount) {
                mRocketChatAccount->updateRoomInDatabase(roomId);
                mRocketChatAccount->insertRoomSubscription(subscriptionId, roomId);
            }
        }

        // addRoom(roomData.value("rid"_L1).toString(), roomData.value("name"_L1).toString(), false);
    } else if (actionName == "updated"_L1) {
        qCDebug(RUQOLA_ROOMS_LOG) << "UPDATE ROOM name " << roomData.value("name"_L1).toString() << " rid " << roomData.value("rid"_L1) << " roomData "
                                  << roomData;
        // TODO FIXME
        updateSubscriptionRoom(roomData);
    } else if (actionName == "changed"_L1) {
        // qDebug() << "CHANGED ROOM name " << roomData.value("name"_L1).toString() << " rid " << roomData.value("rid"_L1) << "
        // roomData " << roomData;
        qCDebug(RUQOLA_ROOMS_LOG) << "CHANGED ROOM name " << roomData.value("name"_L1).toString() << " rid " << roomData.value("rid"_L1) << " roomData "
                                  << roomData;
        qCDebug(RUQOLA_ROOMS_LOG) << "RoomModel::updateSubscription Not implementer changed room yet" << array;
        updateRoom(roomData);
    } else {
        qCDebug(RUQOLA_ROOMS_LOG) << "RoomModel::updateSubscription Undefined type" << actionName;
    }
}

QByteArray RoomModel::updateRoom(const QJsonObject &roomData)
{
    qCDebug(RUQOLA_ROOMS_LOG) << " void RoomModel::updateRoom(const QJsonObject &roomData)" << roomData;
    // TODO fix me!
    // Use "_id"
    QByteArray rId = roomData.value("rid"_L1).toString().toLatin1();
    if (rId.isEmpty()) {
        rId = roomData.value("_id"_L1).toString().toLatin1();
    }
#ifndef NDEBUG
    const int nbRoomWithSameRoomId = std::count_if(mRoomsList.begin(), mRoomsList.end(), [&rId](Room *r) {
        return r->roomId() == rId;
    });
    if (nbRoomWithSameRoomId > 1) {
        qWarning() << "RoomModel::updateRoom found more than 1 room : roomId" << rId << " count " << nbRoomWithSameRoomId;
    }
#endif
    if (!rId.isEmpty()) {
        const int roomCount = mRoomsList.size();
        bool roomFound = false;
        for (int i = 0; i < roomCount; ++i) {
            Room *room = mRoomsList.at(i);
            if (room->roomId() == rId) {
                qCDebug(RUQOLA_ROOMS_LOG) << " void RoomModel::updateRoom(const QJsonArray &array) room found:" << rId;
                room->parseUpdateRoom(roomData);
                if (mRocketChatAccount) {
                    (void)mRocketChatAccount->e2eKeyManager()->decryptRoomSessionKeys(room);
                }
                Q_EMIT dataChanged(createIndex(i, 0), createIndex(i, 0));
                roomFound = true;
                break;
            }
        }
        if (!roomFound) {
            qDebug() << " INSERT ROOM**************************";
            rId = insertRoom(roomData);
        }
    } else {
        qCWarning(RUQOLA_ROOMS_LOG) << "RoomModel::updateRoom incorrect jsonobject " << roomData;
        // qWarning() << "RoomModel::updateRoom incorrect jsonobject "<< roomData;
    }
    return rId;
}

void RoomModel::userStatusChanged(const User &user)
{
    const int roomCount = mRoomsList.count();
    for (int i = 0; i < roomCount; ++i) {
        const Room *const room = mRoomsList.at(i);
        if (room->name() == user.userName()) {
            const QModelIndex idx = createIndex(i, 0);
            Q_EMIT dataChanged(idx, idx, {UserOffline, Qt::ToolTipRole, Qt::DecorationRole, RoomIcon});
        }
        room->usersModelForRoom()->setUserStatusChanged(user);
    }
}

UsersForRoomModel *RoomModel::usersModelForRoom(const QByteArray &roomId) const
{
    const int roomCount = mRoomsList.count();
    for (int i = 0; i < roomCount; ++i) {
        const Room *const room = mRoomsList.at(i);
        if (room->roomId() == roomId) {
            return room->usersModelForRoom();
        }
    }
    qCWarning(RUQOLA_ROOMS_LOG) << " Users model for room undefined !";
    return nullptr;
}

MessagesModel *RoomModel::messageModel(const QByteArray &roomId) const
{
    const int roomCount = mRoomsList.count();
    for (int i = 0; i < roomCount; ++i) {
        const Room *const room = mRoomsList.at(i);
        if (room->roomId() == roomId) {
            return room->messageModel();
        }
    }
    return {};
}

RoomModel::Section RoomModel::section(Room *r) const
{
    const Room::RoomType roomType = r->channelType();
    if (mRocketChatAccount && mRocketChatAccount->sortUnreadOnTop() && (r->unread() > 0 || r->alert())) {
        if (!r->hideUnreadStatus()) {
            return Section::Unread;
        }
    }
    if (r->favorite() && mRocketChatAccount && mRocketChatAccount->sortFavoriteChannels()) {
        return Section::Favorites;
    } else if (r->favorite() && !mRocketChatAccount) {
        return Section::Favorites;
    } else if (r->teamInfo().mainTeam()) {
        return Section::Teams;
    }
    switch (roomType) {
    case Room::RoomType::Channel:
    case Room::RoomType::Private: {
        if (r->parentRid().isEmpty()) {
            return Section::Rooms;
        } else {
            return Section::Discussions;
        }
    }
    case Room::RoomType::Direct: {
        return Section::PrivateMessages;
    }
    case Room::RoomType::Unknown:
        break;
    }
    return Section::Unknown;
}

bool RoomModel::userOffline(Room *r) const
{
    if (r->uids().count() > 2) {
        return false;
    }
    if (r->channelType() == Room::RoomType::Direct) {
        return mRocketChatAccount ? mRocketChatAccount->userIsOffline(r->name()) : false;
    }
    return false;
}

QString RoomModel::generateUnreadToolTip(Room *r)
{
    QStringList toolTipStr;
    const int userMentions = r->userMentions();
    if (userMentions > 0) {
        toolTipStr.append(i18np("%1 Mention", "%1 Mentions", userMentions));
    }
    const int groupMentions = r->groupMentions();
    if (groupMentions > 0) {
        toolTipStr.append(i18np("%1 Group Mention", "%1 Group Mentions", groupMentions));
    }
    const int threadUnread = r->threadUnread().count();
    if (threadUnread > 0) {
        toolTipStr.append(i18np("%1 Unread Threaded Message", "%1 Unread Threaded Messages", threadUnread));
    }
    const int count = r->unread() - userMentions - groupMentions;
    if (count > 0) {
        toolTipStr.append(i18np("%1 Unread Message", "%1 Unread Messages", count));
    }

    return toolTipStr.join(", "_L1);
}

RoomModel::MentionsInfoType RoomModel::mentionsInfoType(Room *r)
{
    const int userMentions = r->userMentions();
    if (userMentions > 0 /* TODO || tunreadUser > 0*/) {
        return MentionsInfoType::Important;
    }
    const int threadUnread = r->threadUnread().count();
    if (threadUnread > 0) {
        return MentionsInfoType::Information;
    }
    const int groupMentions = r->groupMentions();
    if (groupMentions > 0) {
        return MentionsInfoType::Warning;
    }
    return MentionsInfoType::Normal;
}

QString RoomModel::generateToolTip(Room *r) const
{
    if (r->teamInfo().mainTeam()) {
        return i18n("Teams Room");
    }

    switch (r->channelType()) {
    case Room::RoomType::Private:
        if (r->parentRid().isEmpty()) {
            return i18n("Private Room");
        } else {
            return i18n("Discussion Room");
        }
        break;
    case Room::RoomType::Channel:
        return i18n("Channel Room");
    case Room::RoomType::Direct: {
        return mRocketChatAccount ? mRocketChatAccount->userStatusStr(r->name()) : QString();
    }
    case Room::RoomType::Unknown:
        break;
    }
    return {};
}

QString RoomModel::sectionName(Section sectionId)
{
    switch (sectionId) {
    case RoomModel::Section::Unread:
        return i18n("Unread");
    case RoomModel::Section::Favorites:
        return i18n("Favorites");
    case RoomModel::Section::Teams:
        return i18n("Teams");
    case RoomModel::Section::Rooms:
        return i18n("Rooms");
    case RoomModel::Section::Discussions:
        return i18n("Discussions");
    case RoomModel::Section::PrivateMessages:
        return i18n("Private Messages");
    case RoomModel::Section::Unknown:
        return i18n("Unknown");
    case RoomModel::Section::IncomingCalls:
        return i18n("Incoming Calls");
    case RoomModel::Section::IncomingLivechats:
        return i18n("Incoming Live Chats");
    case RoomModel::Section::OpenLivechats:
        return i18n("Open Live chats");
    case RoomModel::Section::OnHoldChats:
        return i18n("On Hold Chats");
    case RoomModel::Section::Conversations:
        return i18n("Conversations");
    case RoomModel::Section::NSections:
        break;
    }
    return u"ERROR"_s;
}

const QList<Room *> &RoomModel::rooms() const
{
    return mRoomsList;
}

#include "moc_roommodel.cpp"
