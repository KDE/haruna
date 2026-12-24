/*
 * SPDX-FileCopyrightText: 2025 Muhammet Sadık Uğursoy <sadikugursoy@gmail.com>
 * SPDX-FileCopyrightText: 2026 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "playlistsmanager.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QJsonDocument>
#include <QLineEdit>

#include <KFileItem>
#include <KIO/RenameFileDialog>
#include <KLocalizedString>

#include "commandlineoptions.h"
#include "logging/_playlist.h"
#include "miscutils.h"
#include "pathutils.h"
#include "playbacksettings.h"
#include "playlistrenamevalidator.h"

using namespace Qt::StringLiterals;

const int SORT_AND_GROUP_FIELD_NO_INT = -9009;

inline void swap(QJsonValueRef v1, QJsonValueRef v2)
{
    QJsonValue temp(v1);
    v1 = QJsonValue(v2);
    v2 = temp;
}

PlaylistsManager::PlaylistsManager(QObject *parent)
    : QAbstractListModel{parent}
{
    m_savePlaylistTimer.setInterval(1000);
    m_savePlaylistTimer.setSingleShot(true);
    connect(&m_savePlaylistTimer, &QTimer::timeout, this, [this]() {
        saveVisiblePlaylist();
    });

    connect(this, &PlaylistsManager::visibleIndexChanged, this, &PlaylistsManager::visiblePlaylistChanged);

    if (!restorePlaylists()) {
        PlaylistsModelItem item;
        item.playlistName = u"Default"_s;
        item.playlistUrl = getDefaultPlaylistUrl();
        item.jsonData = {};

        addPlaylist(std::move(item));
        initPlaylist(0, true);
        if (PlaybackSettings::openLastPlayedFile()) {
            activePlaylist()->setPlayingItem(0);
        }

        savePlaylistCache();
    }
}

bool PlaylistsManager::restorePlaylists()
{
    QUrl cacheUrl = getPlaylistCacheUrl();
    if (cacheUrl.isEmpty()) {
        return false;
    }

    QFile cacheFile(cacheUrl.toString(QUrl::PreferLocalFile));
    if (!cacheFile.open(QFile::ReadOnly)) {
        qCDebug(HarunaPlaylist) << "Can't open internal playlist cache";
        return false;
    }

    const QByteArray data = cacheFile.readAll();
    cacheFile.close();

    QJsonParseError parseErr;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseErr);
    if (parseErr.error != QJsonParseError::NoError) {
        qWarning() << "Failed loading playlist cache";
        return false;
    }

    if (!doc.isArray()) {
        return false;
    }

    const auto urls = CommandLineOptions::instance().startupUrls();
    for (int i = 0; i < doc.array().count(); ++i) {
        const QJsonValue &value = doc.array().at(i);
        if (!value.isObject()) {
            continue;
        }
        QJsonObject playlist = value.toObject();

        QString playlistName = playlist.value(u"name").toString();
        QUrl playlistUrl = getPlaylistUrl(playlistName);
        if (playlistName == u"Default"_s) {
            playlistUrl = getDefaultPlaylistUrl();
        }
        if (playlistUrl.isEmpty()) {
            continue;
        }

        PlaylistsModelItem item;
        item.playlistName = playlistName;
        item.playlistUrl = playlistUrl;
        item.jsonData = playlist;

        addPlaylist(std::move(item));
        if (!urls.isEmpty()) {
            initPlaylist(0, false);
            continue;
        }
        // this code must be run after the sorting and grouping have been setup, else when
        // the savePlaylist() function is called (triggered by PlaylistModel::playingItemChanged signal)
        // the sorting and grouping data is not available on the playlist and will be lost
        bool active = playlist.value(u"isActive").toBool();
        if (active) {
            initPlaylist(i);

            setActiveIndex(i);
            setVisibleIndex(i);

            if (!PlaybackSettings::openLastPlayedFile()) {
                continue;
            }
            uint index = playlist.value(u"currentItem").toInt();
            activePlaylist()->setPlayingItem(index);
        }
    }
    return true;
}

void PlaylistsManager::setActiveIndex(uint pIndex)
{
    if (m_activeIndex == pIndex) {
        return;
    }

    uint prev = m_activeIndex;
    m_activeIndex = pIndex;

    Q_EMIT dataChanged(index(prev, 0), index(prev, 0));
    Q_EMIT dataChanged(index(m_activeIndex, 0), index(m_activeIndex, 0));

    Q_EMIT activePlaylistChanged();
}

uint PlaylistsManager::visibleIndex()
{
    return m_visibleIndex;
}

void PlaylistsManager::setVisibleIndex(uint pIndex)
{
    if (m_visibleIndex == pIndex) {
        return;
    }

    uint prev = m_visibleIndex;
    m_visibleIndex = pIndex;

    Q_EMIT dataChanged(index(prev, 0), index(prev, 0));
    Q_EMIT dataChanged(index(m_visibleIndex, 0), index(m_visibleIndex, 0));

    Q_EMIT visibleIndexChanged();
}

int PlaylistsManager::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_data.size();
}

QVariant PlaylistsManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }
    switch (role) {
    case NameRole:
        return m_data.at(index.row()).playlistName;
    case VisibleRole:
        return static_cast<int>(m_visibleIndex) == index.row();
    case ActiveRole:
        return static_cast<int>(m_activeIndex) == index.row();
    }

    return {};
}

QHash<int, QByteArray> PlaylistsManager::roleNames() const
{
    // clang-format off
    static QHash<int, QByteArray> roles = {
        {NameRole,    QByteArrayLiteral("name")},
        {VisibleRole, QByteArrayLiteral("isVisible")},
        {ActiveRole,  QByteArrayLiteral("isActive")},
    };
    // clang-format on

    return roles;
}

void PlaylistsManager::addPlaylist(PlaylistsModelItem newItem)
{
    for (const auto &item : m_data) {
        if (newItem.playlistName == item.playlistName) {
            Q_EMIT MiscUtils::instance()->error(
                i18nc("@info:tooltip; %1 playlist with same name", "Playlists with same name is not allowed: %1", newItem.playlistName));
            return;
        }
    }

    beginInsertRows(QModelIndex(), m_data.size(), m_data.size());
    m_data.push_back(std::move(newItem));
    endInsertRows();
}

void PlaylistsManager::initPlaylist(uint row, bool addItemsToPlaylist)
{
    auto &item = m_data[row];
    item.playlist = std::make_unique<PlaylistFilterProxyModel>();
    item.isInitialized = true;
    item.playlist->playlistModel()->setPlaylistName(item.playlistName);

    connect(item.playlist->playlistModel(), &PlaylistModel::playingItemChanged, this, [this](const QString &pName) {
        // When playingItemChanged is emitted, we check if the new playing item is in the currently active
        // playlist. If not, we stop that playlist and update the active one.
        QString activePlaylistName = m_data.at(m_activeIndex).playlistName;
        if (activePlaylistName != pName) {
            // Either changed the item via GUI, or loaded as last played item internally.
            // Get the tab index by checking the name
            activePlaylist()->playlistModel()->stop();
            for (uint i = 0; i < m_data.size(); ++i) {
                if (m_data.at(i).playlistName == pName) {
                    setActiveIndex(i);
                    break;
                }
            }
        }
        savePlaylistCache();
        Q_EMIT playingItemChanged();
    });

    const auto savePlaylistTimer = [this]() {
        m_savePlaylistTimer.start(1000);
    };
    const auto savePlaylistTimerSlow = [this]() {
        m_savePlaylistTimer.start(5000);
    };
    // When underlying models change, either by remove, insert, move or sort: save the playlist
    connect(item.playlist.get(), &PlaylistFilterProxyModel::itemsSorted, this, savePlaylistTimer);
    connect(item.playlist.get(), &PlaylistFilterProxyModel::itemsMoved, this, savePlaylistTimer);
    connect(item.playlist.get(), &PlaylistFilterProxyModel::itemsRemoved, this, savePlaylistTimer);
    connect(item.playlist.get(), &PlaylistFilterProxyModel::itemsInserted, this, savePlaylistTimer);
    connect(item.playlist->playlistSortProxyModel(), &PlaylistSortProxyModel::groupingChanged, this, savePlaylistTimer);
    connect(item.playlist->playlistModel(), &PlaylistModel::metaDataReady, this, savePlaylistTimerSlow);
    connect(item.playlist->playlistModel(), &PlaylistModel::youtubeMetaDataReady, this, savePlaylistTimer);
    connect(item.playlist->playlistModel(), &PlaylistModel::siblingsPlaylistFinished, this, &PlaylistsManager::saveVisiblePlaylist);
    connect(item.playlist->playlistModel(), &PlaylistModel::youtubePlaylistFinished, this, &PlaylistsManager::saveVisiblePlaylist);

    // when openLastPlayedFile setting is off don't load items for default playlist (row == 0)
    bool loadItems = addItemsToPlaylist && (PlaybackSettings::openLastPlayedFile() || row > 0);
    if (loadItems && !item.playlistUrl.isEmpty()) {
        item.playlist->playlistModel()->addM3uItems(item.playlistUrl, PlaylistModel::Behavior::Append);
    }

    const auto lastItem = item.jsonData.value(u"currentItem").toInt();
    item.playlist->playlistModel()->setLastPlayedIndex(lastItem);

    item.playlist->playlistModel()->stop();

    if (item.jsonData.contains(u"showSections")) {
        bool showSections = item.jsonData.value(u"showSections").toBool();
        item.playlist->setShowSections(showSections);
    }

    auto sortJsonArray = [](const QJsonValue &v1, const QJsonValue &v2) -> bool {
        QJsonObject obj1 = v1.toObject();
        QJsonObject obj2 = v2.toObject();

        QString val1 = obj1.value(u"index").toString();
        QString val2 = obj2.value(u"index").toString();

        return val1 < val2;
    };

    if (item.jsonData.contains(u"sortDirection")) {
        const auto sortDirection = item.jsonData.value(u"sortDirection").toString();
        const auto sortOrder = sortDirection == u"Ascending"_s ? Qt::AscendingOrder : Qt::DescendingOrder;
        item.playlist->changeSortOrder(sortOrder);
    }

    if (item.jsonData.contains(u"sortBy")) {
        const auto sortPreset = item.jsonData.value(u"sortBy").toString();
        item.playlist->setSortPreset(PlaylistSortProxyModel::sortAndGroupFieldsFromString(sortPreset));
    }

    if (item.jsonData.contains(u"sortBy") && item.jsonData.value(u"sortBy") == u"Custom"_s && item.jsonData.contains(u"customSort")) {
        QJsonArray customSortProperties = item.jsonData.value(u"customSort").toArray();
        std::sort(customSortProperties.begin(), customSortProperties.end(), sortJsonArray);
        for (auto property : std::as_const(customSortProperties)) {
            QJsonObject sortProperty = property.toObject();
            int index = sortProperty.value(u"index").toInt();
            SortAndGroupFields sort = PlaylistSortProxyModel::SortAndGroupFields::None;
            int sortInt = sortProperty.value(u"sort").toInt(SORT_AND_GROUP_FIELD_NO_INT);
            if (sortInt == SORT_AND_GROUP_FIELD_NO_INT) {
                sort = PlaylistSortProxyModel::sortAndGroupFieldsFromString(sortProperty.value(u"sort").toString());
            } else {
                sort = static_cast<SortAndGroupFields>(sortInt);
            }
            int order = sortProperty.value(u"order").toInt();
            item.playlist->addCustomSortProperty(sort);
            item.playlist->setCustomSortPropertySortOrder(index, order);
        }
    }

    if (item.jsonData.contains(u"groupBy")) {
        QJsonArray groups = item.jsonData.value(u"groupBy").toArray();
        std::sort(groups.begin(), groups.end(), sortJsonArray);
        for (auto property : std::as_const(groups)) {
            QJsonObject groupProperty = property.toObject();
            int index = groupProperty.value(u"index").toInt();
            SortAndGroupFields group = PlaylistSortProxyModel::SortAndGroupFields::None;
            int groupInt = groupProperty.value(u"group").toInt(SORT_AND_GROUP_FIELD_NO_INT);
            if (groupInt == SORT_AND_GROUP_FIELD_NO_INT) {
                group = PlaylistSortProxyModel::sortAndGroupFieldsFromString(groupProperty.value(u"group").toString());
            } else {
                group = static_cast<SortAndGroupFields>(groupInt);
            }

            bool hideBlank = groupProperty.value(u"hideBlank").toBool();
            item.playlist->addCustomGroupProperty(group);
            item.playlist->setCustomGroupPropertyHideBlank(index, hideBlank);
        }
    }

    Q_EMIT dataChanged(index(row, 0), index(row, 0));
}

// Used by QML side. Makes sure newly added playlists are saved.
void PlaylistsManager::createNewPlaylist(const QString &playlistName)
{
    PlaylistsModelItem item;
    item.playlistName = playlistName;
    addPlaylist(std::move(item));
    initPlaylist(m_data.size() - 1);
    savePlaylist(playlistName, m_data.back().playlist.get());
}

void PlaylistsManager::clonePlaylist(uint pIndex, const QString &playlistName)
{
    const auto &playlistToClone = m_data.at(pIndex);
    const auto playlistFile = playlistToClone.playlistUrl.toLocalFile();

    QFileInfo fi(playlistFile);
    if (!fi.exists()) {
        qCDebug(HarunaPlaylist) << "Playlist file doesn't exist:" << fi.absoluteFilePath();
    }

    const auto newPlaylistFile = std::filesystem::path(fi.absolutePath().toStdString()) / playlistName.toStdString();
    const auto _newPlaylistFile = QString(newPlaylistFile.generic_u16string());

    if (QFile::copy(playlistFile, _newPlaylistFile)) {
        qCDebug(HarunaPlaylist) << "Failed to copy playlist:" << fi.absoluteFilePath() << "to" << newPlaylistFile;
    }

    PlaylistsModelItem newItem;
    newItem.playlistName = playlistName;
    newItem.jsonData = playlistToJson(pIndex);

    addPlaylist(std::move(newItem));
    initPlaylist(m_data.size() - 1);

    auto &item = m_data[m_data.size() - 1];
    item.playlistUrl = QUrl::fromLocalFile(_newPlaylistFile);
    item.playlist->playlistModel()->addM3uItems(item.playlistUrl, PlaylistModel::Behavior::Append);

    savePlaylist(playlistName, m_data.back().playlist.get());
}

void PlaylistsManager::removePlaylist(uint pIndex)
{
    // Cannot and should not delete default
    QString playlistName = m_data.at(pIndex).playlistName;
    if (playlistName == u"Default"_s) {
        return;
    }
    // Removing the active (currently playing) tab
    if (pIndex == m_activeIndex) {
        activePlaylist()->playlistModel()->stop();
        m_activeIndex = pIndex - 1;
        Q_EMIT activePlaylistChanged();
    }
    // Removing the visible tab, signal the views
    if (pIndex == m_visibleIndex) {
        m_visibleIndex = m_activeIndex;
        Q_EMIT dataChanged(index(m_visibleIndex, 0), index(m_visibleIndex, 0));
        Q_EMIT visibleIndexChanged();
    }
    if (pIndex < m_visibleIndex) {
        m_visibleIndex -= 1;
        Q_EMIT visibleIndexChanged();
    }
    if (pIndex < m_activeIndex) {
        m_activeIndex -= 1;
    }

    // Remove the deleted playlist
    QUrl playlistUrl = getPlaylistUrl(playlistName);
    if (!playlistUrl.isEmpty()) {
        QFile playlistFile(playlistUrl.toString(QUrl::PreferLocalFile));
        playlistFile.remove();
    }

    beginRemoveRows(QModelIndex(), pIndex, pIndex);
    m_data.erase(m_data.cbegin() + pIndex);
    endRemoveRows();
    savePlaylistCache();
}

void PlaylistsManager::movePlaylist(uint row, uint destinationRow)
{
    // Prevent an invalid move
    if (destinationRow == row) {
        return;
    }
    if (row == 0 || destinationRow == 0) {
        return;
    }
    if (row > m_data.size() || destinationRow > m_data.size()) {
        return;
    }

    QString activePlaylistName = m_data.at(m_activeIndex).playlistName;

    auto bFProxy = m_data.begin();
    bool leftDrag = destinationRow < row;
    if (leftDrag) {
        if (beginMoveRows(QModelIndex(), row, row, QModelIndex(), destinationRow)) {
            std::rotate(bFProxy + destinationRow, bFProxy + row, bFProxy + row + 1);
        }
        endMoveRows();
        Q_EMIT dataChanged(index(destinationRow, 0), index(row, 0));
    } else {
        if (beginMoveRows(QModelIndex(), row, row, QModelIndex(), destinationRow + 1)) {
            std::rotate(bFProxy + row, bFProxy + row + 1, bFProxy + destinationRow + 1);
        }
        endMoveRows();
        Q_EMIT dataChanged(index(row, 0), index(destinationRow, 0));
    }

    uint playlistsSize = m_data.size();
    for (uint i = 0; i < playlistsSize; ++i) {
        QString pName = m_data.at(i).playlistName;
        if (activePlaylistName == pName) {
            uint prev = m_activeIndex;
            m_activeIndex = i;
            Q_EMIT dataChanged(index(prev, 0), index(prev, 0));
            Q_EMIT dataChanged(index(m_activeIndex, 0), index(m_activeIndex, 0));
            Q_EMIT activePlaylistChanged();
        }
        // No need to check visible playlist index changes, TabBar handles it
    }

    savePlaylistCache();
    Q_EMIT visibleIndexChanged();
}

void PlaylistsManager::renamePlaylist(uint pIndex)
{
    if (pIndex == 0) {
        return;
    }

    QString tabName = m_data.at(pIndex).playlistName;
    auto playlistsPath = PathUtils::instance()->playlistsFolder();
    playlistsPath.append(u"/"_s);
    QUrl url(playlistsPath + tabName + u".m3u8"_s);
    if (url.scheme().isEmpty()) {
        url.setScheme(u"file"_s);
    }
    KFileItem item(url);
    auto *renameDialog = new KIO::RenameFileDialog(KFileItemList({item}), nullptr);
    // Hack into line edit to override erasing '.m3u8' extension
    auto *edit = renameDialog->findChild<QLineEdit *>();
    if (edit != nullptr) {
        edit->setValidator(new PlaylistRenameValidator());
    }
    renameDialog->open();

    connect(renameDialog, &KIO::RenameFileDialog::renamingFinished, this, [this, pIndex](const QList<QUrl> &urls) {
        QString inputText = urls.first().fileName();
        QString playlistName = inputText.first(inputText.length() - 5); // '.m3u8' 5 chars

        m_data.at(pIndex).playlist->playlistModel()->setPlaylistName(playlistName);
        savePlaylistCache();
        Q_EMIT dataChanged(index(pIndex, 0), index(pIndex, 0));
    });
}

void PlaylistsManager::resetTabView()
{
    Q_EMIT layoutChanged();
}

PlaylistFilterProxyModel *PlaylistsManager::getFilterProxy(const QString &playlistName)
{
    for (const auto &playlist : m_data) {
        if (playlistName == playlist.playlistName) {
            return playlist.playlist.get();
        }
    }
    return defaultPlaylist();
}

QUrl PlaylistsManager::getPlaylistCacheUrl()
{
    auto filePath = PathUtils::instance()->configFilePath(PathUtils::ConfigFile::PlaylistCache);
    QUrl url = QUrl::fromLocalFile(filePath);
    QFile cacheFile(url.toString(QUrl::PreferLocalFile));

    if (!cacheFile.exists()) {
        // Create the cache if it does not exist
        if (!cacheFile.open(QFile::WriteOnly)) {
            qWarning() << "Failed to create playlist cache";
            return {};
        }

        QJsonArray array;
        QJsonObject json;
        json.insert(u"name", u"Default"_s);
        json.insert(u"isActive", true);
        json.insert(u"currentItem", 0);
        array.append(json);

        QJsonDocument doc(array);

        cacheFile.write(doc.toJson(QJsonDocument::Indented));
        cacheFile.close();
    }
    return url;
}

QUrl PlaylistsManager::getDefaultPlaylistUrl()
{
    auto playlistsPath = PathUtils::instance()->playlistsFolder();
    playlistsPath.append(u"/"_s).append(u"Default"_s).append(u".m3u8"_s);

    if (!QFile::exists(playlistsPath)) {
        createNewPlaylist(u"Default"_s);
    }
    if (!QFile::exists(playlistsPath)) {
        qCDebug(HarunaPlaylist) << "PlaylistMultiProxiesModel::getDefaultPlaylistUrl: failed to create Default playlist file:" << playlistsPath;
    }

    return QUrl::fromLocalFile(playlistsPath);
}

QUrl PlaylistsManager::getPlaylistUrl(const QString &playlistName)
{
    const auto playlistsPath = PathUtils::instance()->playlistsFolder();

    const auto newPath = u"%1/%2.m3u8"_s.arg(playlistsPath, playlistName);
    if (QFile::exists(newPath)) {
        return QUrl::fromLocalFile(newPath);
    }

    const auto oldPath = u"%1/%2.m3u"_s.arg(playlistsPath, playlistName);
    if (QFile::exists(oldPath)) {
        return QUrl::fromLocalFile(oldPath);
    }

    return {};
}

void PlaylistsManager::saveVisiblePlaylist()
{
    QString visiblePlaylistName = m_data.at(m_visibleIndex).playlistName;
    savePlaylist(visiblePlaylistName, visiblePlaylist());
}

void PlaylistsManager::savePlaylist(const QString &playlistName, PlaylistFilterProxyModel *proxyModel)
{
    // Note: this method saves unfiltered whole list.
    auto playlistsPath = PathUtils::instance()->playlistsFolder();
    playlistsPath.append(u"/"_s);

    proxyModel->saveInternalPlaylist(playlistsPath, playlistName);
    savePlaylistCache();
    Q_EMIT dataChanged(index(m_visibleIndex, 0), index(m_visibleIndex, 0));
}

void PlaylistsManager::savePlaylistCache()
{
    QUrl cacheUrl = getPlaylistCacheUrl();
    if (cacheUrl.isEmpty()) {
        return;
    }

    QFile cacheFile(cacheUrl.toString(QUrl::PreferLocalFile));
    if (!cacheFile.open(QFile::WriteOnly)) {
        qCDebug(HarunaPlaylist) << "Can't open internal playlist file";
        return;
    }

    QJsonArray array;
    uint playlistsSize = m_data.size();
    for (uint i = 0; i < playlistsSize; ++i) {
        if (!m_data.at(i).isInitialized) {
            // is it's not initialized then it's not active
            // happens when starting the app with files passed to the command line
            // in which case the default playlist is active and the previous active playlist in left uninitialized
            m_data.at(i).jsonData[u"isActive"_s] = false;
            array.append(m_data.at(i).jsonData);
            continue;
        }
        QJsonObject json = playlistToJson(i);
        array.append(json);
    }
    QJsonDocument doc(array);
    cacheFile.write(doc.toJson(QJsonDocument::Indented));
    cacheFile.close();
}

QJsonObject PlaylistsManager::playlistToJson(uint i)
{
    const auto &item = m_data.at(i);
    const auto isActive = m_activeIndex == i;
    const auto currentItem = static_cast<int>(item.playlist->playlistModel()->lastPlayedIndex().row());

    QJsonObject json;
    json.insert(u"name", item.playlistName);
    json.insert(u"isActive", isActive);
    json.insert(u"currentItem", currentItem);
    json.insert(u"showSections", item.playlist->showSections());
    json.insert(u"sortBy", PlaylistSortProxyModel::sortAndGroupFieldsToString(item.playlist->sortPreset()));

    // Save sorting and grouping for non-default playlists
    QJsonArray customSortProperties;
    QJsonArray groups;
    int index = 0;
    const auto activeSortProperties = item.playlist->activeSortPropertiesModel()->properties();
    for (const auto &property : activeSortProperties) {
        QJsonObject propertyStruct;
        propertyStruct.insert(u"index", index);
        SortAndGroupFields sortField = static_cast<SortAndGroupFields>(property.sort);
        propertyStruct.insert(u"sort", PlaylistSortProxyModel::sortAndGroupFieldsToString(sortField));
        propertyStruct.insert(u"order", property.order);

        customSortProperties.append(propertyStruct);
        index++;
    }

    index = 0;
    const auto activeGroupProperties = item.playlist->activeGroupPropertiesModel()->properties();
    for (const auto &property : activeGroupProperties) {
        QJsonObject groupStruct;
        groupStruct.insert(u"index", index);
        SortAndGroupFields groupField = static_cast<SortAndGroupFields>(property.sort);
        groupStruct.insert(u"group", PlaylistSortProxyModel::sortAndGroupFieldsToString(groupField));
        groupStruct.insert(u"hideBlank", property.hideBlank);

        groups.append(groupStruct);
        index++;
    }

    const auto sortOrder = m_data.at(i).playlist->sortOrder();
    const auto sortDirection = sortOrder == Qt::AscendingOrder ? u"Ascending"_s : u"Descending"_s;
    json.insert(u"sortDirection", sortDirection);
    json.insert(u"customSort", customSortProperties);
    json.insert(u"groupBy", groups);

    return json;
}

PlaylistFilterProxyModel *PlaylistsManager::activePlaylist()
{
    if (!m_data.at(m_activeIndex).isInitialized) {
        initPlaylist(m_activeIndex);
    }
    return m_data.at(m_activeIndex).playlist.get();
}

PlaylistFilterProxyModel *PlaylistsManager::visiblePlaylist()
{
    if (!m_data.at(m_visibleIndex).isInitialized) {
        initPlaylist(m_visibleIndex);
    }
    return m_data.at(m_visibleIndex).playlist.get();
}

PlaylistFilterProxyModel *PlaylistsManager::defaultPlaylist()
{
    if (!m_data.front().isInitialized) {
        initPlaylist(0);
    }
    return m_data.front().playlist.get();
}

void PlaylistsManager::initialize(const QList<QUrl> urls)
{
    if (urls.isEmpty()) {
        if (!PlaybackSettings::openLastPlayedFile()) {
            return;
        }

        // restore last session's non default playlist and its playing item
        const auto playingItem = activePlaylist()->playlistModel()->playingItem();
        activePlaylist()->setPlayingItem(playingItem);
        return;
    }

    if (urls.count() == 1) {
        defaultPlaylist()->addItem(urls.first(), PlaylistModel::Clear);
    }

    if (urls.count() > 1) {
        for (const auto &url : urls) {
            if (!url.isValid()) {
                continue;
            }
            defaultPlaylist()->addItem(url, PlaylistModel::Append);
        }
        defaultPlaylist()->setPlayingItem(0);
    }
}

void PlaylistsManager::playNext()
{
    activePlaylist()->playNext();
}

void PlaylistsManager::playPrevious()
{
    activePlaylist()->playPrevious();
}

QString PlaylistsManager::activeItemPath()
{
    return activePlaylist()->getFilePath(activePlaylist()->getPlayingItem());
}

#include "moc_playlistsmanager.cpp"
