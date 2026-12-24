/*
 * SPDX-FileCopyrightText: 2025 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef PLAYLISTSORTPROXYMODEL_H
#define PLAYLISTSORTPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

#include "playlistmodel.h"
#include "playlistsortpropertymodel.h"
#include "playlistsortpropertyproxymodel.h"

struct CustomSort {
    std::unique_ptr<PlaylistSortPropertyModel> activeSortProperties;
    std::unique_ptr<PlaylistSortPropertyModel> availableSortProperties;
    std::unique_ptr<PlaylistSortPropertyProxyModel> availableSortPropertiesProxy;
    std::unique_ptr<PlaylistSortPropertyModel> activeGroupProperties;
    std::unique_ptr<PlaylistSortPropertyModel> availableGroupProperties;
    std::unique_ptr<PlaylistSortPropertyProxyModel> availableGroupPropertiesProxy;

    // Qt's section property in ListView is a string that enables automatic section creation.
    // It compares section strings of current and previous item and decides whether or not
    // to show the section delegate for the current item (only shows if it is different from the previous one).
    // It does not allow arrays or other data types so in order to show multiple sections,
    // we need to manually combine them into a string during runtime.
    // This property holds the mapping from Qt section to a list of group properties
    // for example: "Album · Artist" -> ["Album", "Artist"]
    QHash<QString, QStringList> sectionMap;
    // Item index to Qt section map. Since some items are going to be sharing the same Qt section, using a string pointer.
    QHash<uint, QSharedPointer<QString>> indexToSection;
    QHash<QString, QSharedPointer<QString>> sectionToPtr;
    bool showSections{true};
};

class PlaylistSortProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit PlaylistSortProxyModel(QObject *parent = nullptr);

    // Properties that are mostly unique, ideal for sorting
    // clang-format off
    enum class SortAndGroupFields {
        FileName    = PlaylistModel::Roles::NameRole,
        Duration    = PlaylistModel::Roles::DurationRole,
        Date        = PlaylistModel::Roles::DateRole,
        FileSize    = PlaylistModel::Roles::FileSizeRole,
        Title       = PlaylistModel::Roles::TitleRole,
        // Audio
        TrackNo     = PlaylistModel::Roles::TrackNoRole,
        SampleRate  = PlaylistModel::Roles::SampleRateRole,
        Bitrate     = PlaylistModel::Roles::BitrateRole,
        Folder      = PlaylistModel::Roles::DirNameRole,
        FileType    = PlaylistModel::Roles::TypeRole,
        Extension   = PlaylistModel::Roles::ExtensionRole,
        // Audio
        DiscNo      = PlaylistModel::Roles::DiscNoRole,
        ReleaseYear = PlaylistModel::Roles::ReleaseYearRole,
        Genre       = PlaylistModel::Roles::GenreRole,
        Album       = PlaylistModel::Roles::AlbumRole,
        Artist      = PlaylistModel::Roles::ArtistRole,
        AlbumArtist = PlaylistModel::Roles::AlbumArtistRole,
        Composer    = PlaylistModel::Roles::ComposerRole,
        Lyricist    = PlaylistModel::Roles::LyricistRole,
        AudioCodec  = PlaylistModel::Roles::AudioCodecRole,
        // Video
        Framerate   = PlaylistModel::Roles::FramerateRole,
        VideoCodec  = PlaylistModel::Roles::VideoCodecRole,
        Orientation = PlaylistModel::Roles::OrientationRole,
        // Group-unique roles, that requires more than one PlaylistModel roles. Handled separately.
        Resolution,

        None,
        // Custom role, indicates a combination of multiple sort roles or at least one group role
        Custom,
        Manual,
        Separator,
    };
    Q_ENUM(SortAndGroupFields)
    // clang-format on

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
    void setSourceModel(QAbstractItemModel *sourceModel) override;

    SortAndGroupFields sortPreset() const;
    void setSortPreset(SortAndGroupFields sortRole);
    void setSortOrder(Qt::SortOrder order);
    void sortItems();
    Qt::SortOrder sortingOrder() const;

    void addCustomSortProperty(SortAndGroupFields sort);
    void removeCustomSortProperty(uint index);
    void addCustomGroupProperty(SortAndGroupFields group);
    void removeCustomGroupProperty(uint index);

    bool showSections() const;
    void setShowSections(bool newShowSections);
    const QHash<QString, QStringList> &sectionMap() const;
    void recreateSections();

    PlaylistSortPropertyModel *activeSortPropertiesModel() const;
    PlaylistSortPropertyModel *activeGroupPropertiesModel() const;
    PlaylistSortPropertyProxyModel *availableSortPropertiesProxy() const;
    PlaylistSortPropertyProxyModel *availableGroupPropertiesProxyModel() const;
    void setCustomGroupPropertyHideBlank(uint index, bool hide);
    void setCustomSortPropertySortOrder(uint index, int order);

    static QString sortAndGroupFieldsToString(SortAndGroupFields value);
    static SortAndGroupFields sortAndGroupFieldsFromString(const QString &str);

Q_SIGNALS:
    void groupingChanged();

private:
    Qt::SortOrder m_sortingOrder{Qt::SortOrder::AscendingOrder};
    SortAndGroupFields m_sortPreset{SortAndGroupFields::None};

    void onActiveCustomSortPropertiesChanged();
    void onActiveCustomGroupPropertiesChanged();
    int compareByProperty(const QModelIndex &source_left, const QModelIndex &source_right, const SortProperty &sortProperty) const;
    int compareVariants(const QVariant &l, const QVariant &r, QMetaType::Type type) const;
    void scheduleSectionRecreation();
    QStringList getSectionLists(const QModelIndex &index);

    CustomSort m_customSort;
    bool m_scheduledSectionRecreation{false};

};
Q_DECLARE_METATYPE(PlaylistSortProxyModel::SortAndGroupFields)
#endif // PLAYLISTSORTPROXYMODEL_H
