/*
   SPDX-FileCopyrightText: 2024-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "appsmarketplacemodel.h"
#include "apps/appsmarketplaceinfo.h"
#include "apps/appsmarketplaceinstalledinfo.h"

AppsMarketPlaceModel::AppsMarketPlaceModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

AppsMarketPlaceModel::~AppsMarketPlaceModel() = default;

int AppsMarketPlaceModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0; // flat model
    }
    return mAppsMarketPlaceInfos.count();
}

QList<AppsMarketPlaceInfo> AppsMarketPlaceModel::appsMarketPlaceInfos() const
{
    return mAppsMarketPlaceInfos;
}

void AppsMarketPlaceModel::clearInstalledAppsInformation()
{
    if (mAppsMarketPlaceInfos.isEmpty()) {
        return;
    }
    beginResetModel();
    for (AppsMarketPlaceInfo &info : mAppsMarketPlaceInfos) {
        if (info.installedInfo().isValid()) {
            info.clearInstalledInfo();
        }
    }
    mAppsMarketPlaceInfos.removeIf([](const AppsMarketPlaceInfo &info) {
        return !info.isValid();
    });
    endResetModel();
}

void AppsMarketPlaceModel::removeApp(const QString &appId)
{
    const QByteArray appIdBytes = appId.toLatin1();
    for (int i = 0, count = mAppsMarketPlaceInfos.count(); i < count; ++i) {
        AppsMarketPlaceInfo &info = mAppsMarketPlaceInfos[i];
        if (info.appId() == appIdBytes) {
            beginResetModel();
            info.clearInstalledInfo();
            if (!info.isValid()) {
                mAppsMarketPlaceInfos.removeAt(i);
            }
            endResetModel();
            break;
        }
    }
}

void AppsMarketPlaceModel::updateAppStatus(const QString &appId, const QString &status)
{
    const QByteArray appIdBa = appId.toLatin1();
    for (AppsMarketPlaceInfo &info : mAppsMarketPlaceInfos) {
        if (info.appId() == appIdBa) {
            beginResetModel();
            info.changeApplicationStatus(status);
            endResetModel();
            break;
        }
    }
}

void AppsMarketPlaceModel::addInstalledInfo(const AppsMarketPlaceInstalledInfo &installedInfo)
{
    beginResetModel();
    bool found = false;
    const QByteArray appId = installedInfo.appId();
    for (AppsMarketPlaceInfo &info : mAppsMarketPlaceInfos) {
        if (info.appId() == appId) {
            info.setInstalledInfo(installedInfo);
            found = true;
            break;
        }
    }
    if (!found) {
        AppsMarketPlaceInfo info;
        info.setInstalledInfo(installedInfo);
        mAppsMarketPlaceInfos.append(std::move(info));
    }
    endResetModel();
}

void AppsMarketPlaceModel::setAppsMarketPlaceInfos(QList<AppsMarketPlaceInfo> appsMarketInfos)
{
    beginResetModel();
    mAppsMarketPlaceInfos = std::move(appsMarketInfos);
    endResetModel();
}

QByteArray AppsMarketPlaceModel::appId(const AppsMarketPlaceInfo &appsMarketPlaceInfo)
{
    if (!appsMarketPlaceInfo.appId().isEmpty()) {
        return appsMarketPlaceInfo.appId();
    }
    const AppsMarketPlaceInstalledInfo installedInfo = appsMarketPlaceInfo.installedInfo();
    if (installedInfo.isValid()) {
        return installedInfo.appId();
    }
    return {};
}

QString AppsMarketPlaceModel::appName(const AppsMarketPlaceInfo &appsMarketPlaceInfo)
{
    if (!appsMarketPlaceInfo.appId().isEmpty()) {
        return appsMarketPlaceInfo.appName();
    }
    const AppsMarketPlaceInstalledInfo installedInfo = appsMarketPlaceInfo.installedInfo();
    if (installedInfo.isValid()) {
        return installedInfo.appName();
    }
    return {};
}

QPixmap AppsMarketPlaceModel::pixmap(const AppsMarketPlaceInfo &appsMarketPlaceInfo)
{
    const AppsMarketPlaceInstalledInfo installedInfo = appsMarketPlaceInfo.installedInfo();
    if (installedInfo.isValid()) {
        return installedInfo.pixmap();
    }
    if (!appsMarketPlaceInfo.pixmap().isNull()) {
        return appsMarketPlaceInfo.pixmap();
    }
    return {};
}

QVariant AppsMarketPlaceModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= mAppsMarketPlaceInfos.count()) {
        return {};
    }

    const AppsMarketPlaceInfo &appsMarketPlaceInfo = mAppsMarketPlaceInfos.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case AppsMarketPlaceModel::AppName:
        return appName(appsMarketPlaceInfo);
    case AppsMarketPlaceModel::AppVersion:
        return appsMarketPlaceInfo.version();
    case AppsMarketPlaceModel::AppId:
        return appId(appsMarketPlaceInfo);
    case AppsMarketPlaceModel::Categories:
        return appsMarketPlaceInfo.categories();
    case AppsMarketPlaceModel::IsEnterpriseOnly:
        return appsMarketPlaceInfo.isEnterpriseOnly();
    case AppsMarketPlaceModel::Price:
        return appsMarketPlaceInfo.price();
    case AppsMarketPlaceModel::Description:
        return appsMarketPlaceInfo.description();
    case AppsMarketPlaceModel::ShortDescription:
        return appsMarketPlaceInfo.shortDescription();
    case AppsMarketPlaceModel::PurchaseType:
        return appsMarketPlaceInfo.purchaseType();
    case AppsMarketPlaceModel::DocumentationUrl:
        return appsMarketPlaceInfo.documentationUrl();
    case AppsMarketPlaceModel::Pixmap:
        return pixmap(appsMarketPlaceInfo);
    case AppsMarketPlaceModel::ModifiedDate:
        return appsMarketPlaceInfo.modifiedDate();
    case AppsMarketPlaceModel::ApplicationInformations:
        return appsMarketPlaceInfo.applicationInformations();
    case AppsMarketPlaceModel::HasPricingPlans:
        return appsMarketPlaceInfo.isPaid();
    case AppsMarketPlaceModel::RequestedApps:
        return appsMarketPlaceInfo.requested();
    case AppsMarketPlaceModel::Private:
        return appsMarketPlaceInfo.installedInfo().isPrivate();
    case AppsMarketPlaceModel::Migrated:
        return appsMarketPlaceInfo.installedInfo().migrated();
    case AppsMarketPlaceModel::Installed:
        return appsMarketPlaceInfo.installedInfo().isValid();
    case AppsMarketPlaceModel::Status:
        return QVariant::fromValue(appsMarketPlaceInfo.installedInfo().status());
    case AppsMarketPlaceModel::ApplicationPermissions:
        return QVariant::fromValue(appsMarketPlaceInfo.permissionsDescription());
    }
    return {};
}

bool AppsMarketPlaceModel::wasFilled() const
{
    return !mAppsMarketPlaceInfos.isEmpty();
}

void AppsMarketPlaceModel::clear()
{
    beginResetModel();
    mAppsMarketPlaceInfos.clear();
    endResetModel();
}

AppsCountInfo AppsMarketPlaceModel::appsCountInfo() const
{
    return mAppsCountInfo;
}

void AppsMarketPlaceModel::setAppsCountInfo(const AppsCountInfo &newAppsCountInfo)
{
    mAppsCountInfo = newAppsCountInfo;
}

#include "moc_appsmarketplacemodel.cpp"
