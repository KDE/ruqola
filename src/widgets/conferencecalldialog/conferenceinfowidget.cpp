/*
   SPDX-FileCopyrightText: 2022-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "conferenceinfowidget.h"

#include "connection.h"
#include "rocketchataccount.h"
#include "ruqolawidgets_debug.h"
#include "video-conference/videoconferenceinfojob.h"
#include "videoconference/videoconferenceinfo.h"
#include <KLocalizedString>
#include <QFormLayout>
#include <QIcon>
#include <QLabel>
#include <QScreen>
#include <TextAddonsWidgets/TextAddonsWidgetFlowLayout>

using namespace Qt::Literals::StringLiterals;

ConferenceInfoWidget::ConferenceInfoWidget(RocketChatAccount *account, QWidget *parent)
    : QWidget{parent}
    , mFormLayout(new QFormLayout(this))
    , mRocketChatAccount(account)
{
    mFormLayout->setContentsMargins({});
    mFormLayout->setObjectName(u"mFormLayout"_s);
}

ConferenceInfoWidget::~ConferenceInfoWidget() = default;

void ConferenceInfoWidget::initializeInfo()
{
    auto conferenceInfoJob = new RocketChatRestApi::VideoConferenceInfoJob(this);
    conferenceInfoJob->setCallId(mConferenceId);
    mRocketChatAccount->restApi()->initializeRestApiJob(conferenceInfoJob);
    connect(conferenceInfoJob, &RocketChatRestApi::VideoConferenceInfoJob::videoConferenceInfoDone, this, [this](const QJsonObject &obj) {
        VideoConferenceInfo videoInfo;
        videoInfo.parse(obj);
        auto meetingUrlLabel = new QLabel(this);
        meetingUrlLabel->setTextFormat(Qt::RichText);
        meetingUrlLabel->setText(u"<a href=\"%1\">%1</a>"_s.arg(videoInfo.url().toHtmlEscaped()));
        meetingUrlLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
        meetingUrlLabel->setOpenExternalLinks(true);

        mFormLayout->addRow(i18n("Meeting URL:"), meetingUrlLabel);
        mFormLayout->addRow(i18n("Provider:"), new QLabel(videoInfo.providerName(), this));

        const QString statusInformation = videoInfo.statusInformation();
        if (!statusInformation.isEmpty()) {
            mFormLayout->addRow(i18n("Status:"), new QLabel(statusInformation, this));
        }
        const auto users = videoInfo.users();
        if (!users.isEmpty()) {
            auto avatarLayout = new TextAddonsWidgets::TextAddonsWidgetFlowLayout;
            mFormLayout->addItem(avatarLayout);
            for (const auto &user : users) {
                auto avatarLabel = new QLabel(this);
                mFormLayout->addWidget(avatarLabel);
                Utils::AvatarInfo avatarInfo;
                avatarInfo.avatarType = Utils::AvatarType::User;
                avatarInfo.identifier = user.userName();
                const QUrl iconUrlStr = QUrl(mRocketChatAccount->avatarUrl(avatarInfo));
                if (!iconUrlStr.isEmpty()) {
                    const QSize pixmapAvatarSize = QSize(80, 80) * screen()->devicePixelRatio();
                    avatarLabel->setPixmap(QIcon(iconUrlStr.toLocalFile()).pixmap(pixmapAvatarSize));
                }
                avatarLabel->setToolTip(user.userName());
            }
        }
    });
    if (!conferenceInfoJob->start()) {
        qCWarning(RUQOLAWIDGETS_LOG) << "Impossible to start VideoConferenceInfoJob job";
    }
}

QString ConferenceInfoWidget::conferenceId() const
{
    return mConferenceId;
}

void ConferenceInfoWidget::setConferenceId(const QString &newConferenceId)
{
    mConferenceId = newConferenceId;
}

#include "moc_conferenceinfowidget.cpp"
