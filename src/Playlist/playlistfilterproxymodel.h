/*
 * SPDX-FileCopyrightText: 2025 George Florea Bănuș <georgefb899@gmail.com>
 * SPDX-FileCopyrightText: 2025 Muhammet Sadık Uğursoy <sadikugursoy@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef PLAYLISTFILTERPROXYMODEL_H
#define PLAYLISTFILTERPROXYMODEL_H

#include <QItemSelectionModel>

#include "playlistmodel.h"
#include "playlistproxymodel.h"
#include "playlistsortproxymodel.h"

using SortAndGroupFields = PlaylistSortProxyModel::SortAndGroupFields;

class PlaylistModel;
class PlaylistSortProxyModel;
class PlaylistProxyModel;
class PlaylistFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit PlaylistFilterProxyModel(QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    // clang-format off
    enum class Selection {
        Clear,          // Clears the selection
        ClearSingle,    // Clears the selection and selects the item
        Single,         // Selects the item if it is unselected just like 'ClearSingle' option, but does nothing if it is already selected
        Toggle,         // Toggles the selection
        Range,          // Selects a range from anchor to the new selection
        RangeStart,     // Not a selection, just updates the anchor
        Invert,         // Inverts the selection
        All,            // Selects all items
    };
    Q_ENUM(Selection)
    // clang-format on

    enum Filter {
        Name = PlaylistModel::NameRole,
        Title = PlaylistModel::TitleRole,
    };
    Q_ENUM(Filter)

    Q_PROPERTY(uint selectionCount READ selectionCount NOTIFY selectionCountChanged)
    uint selectionCount();

    Q_PROPERTY(uint itemCount READ itemCount NOTIFY itemCountChanged)
    uint itemCount();

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    QString searchText();
    void setSearchText(const QString &text);

    Q_PROPERTY(PlaylistSortProxyModel::SortAndGroupFields sortPreset READ sortPreset WRITE setSortPreset NOTIFY itemsSorted)
    SortAndGroupFields sortPreset();
    void setSortPreset(SortAndGroupFields preset);

    Q_PROPERTY(Qt::SortOrder sortOrder READ sortOrder WRITE changeSortOrder NOTIFY sortOrderChanged)
    Qt::SortOrder sortOrder();
    void changeSortOrder(Qt::SortOrder order);

    Q_PROPERTY(bool showSections READ showSections WRITE setShowSections NOTIFY showSectionsChanged)
    bool showSections();
    void setShowSections(bool split);

    Q_PROPERTY(bool isUpdatingMetadata READ isUpdatingMetadata WRITE setIsUpdatingMetadata NOTIFY isUpdatingMetadataChanged FINAL)
    bool isUpdatingMetadata() const;
    void setIsUpdatingMetadata(bool newIsUpdatingMetadata);

    Q_INVOKABLE int getPlayingItem();
    Q_INVOKABLE void setPlayingItem(uint i);
    Q_INVOKABLE int getLastPlayedItem();
    Q_INVOKABLE void playNext();
    Q_INVOKABLE void playPrevious();
    Q_INVOKABLE void saveM3uFile(const QString &path);
    Q_INVOKABLE void highlightInFileManager(uint row);
    Q_INVOKABLE void removeItem(uint row);
    Q_INVOKABLE void removeItems();
    Q_INVOKABLE void renameFile(uint row);
    Q_INVOKABLE void trashFile(uint row);
    Q_INVOKABLE void trashFiles();
    Q_INVOKABLE void copyFileName(uint row);
    Q_INVOKABLE void copyFilePath(uint row);
    Q_INVOKABLE QString getFilePath(uint row);
    Q_INVOKABLE bool isLastItem(uint row);
    Q_INVOKABLE void moveItems(uint row, uint destinationRow);
    Q_INVOKABLE void selectItem(uint row, Selection selectionMode);
    Q_INVOKABLE void refreshData();
    Q_INVOKABLE void addFilesAndFolders(const QList<QUrl> &urls, PlaylistModel::Behavior behavior, uint insertOffset = 0);

    // PlaylistSortProxyModel
    Q_INVOKABLE PlaylistSortPropertyModel *activeSortPropertiesModel();
    Q_INVOKABLE PlaylistSortPropertyModel *activeGroupPropertiesModel();
    Q_INVOKABLE PlaylistSortPropertyProxyModel *availableSortPropertiesProxyModel();
    Q_INVOKABLE PlaylistSortPropertyProxyModel *availableGroupPropertiesProxyModel();
    Q_INVOKABLE void addCustomSortProperty(SortAndGroupFields sort);
    Q_INVOKABLE void addCustomGroupProperty(SortAndGroupFields group) const;
    Q_INVOKABLE void removeCustomSortProperty(uint index);
    Q_INVOKABLE void removeCustomGroupProperty(uint index) const;
    Q_INVOKABLE void setCustomGroupPropertyHideBlank(uint index, bool hide) const;
    Q_INVOKABLE void setCustomSortPropertySortOrder(uint index, int order) const;
    Q_INVOKABLE QStringList getSectionList(const QString &sectionKey) const;
    Q_INVOKABLE QString playlistName() const;
    Q_INVOKABLE void setIsPlaying(bool newIsPlaying);

    // PlaylistModel
    Q_INVOKABLE void clear();
    Q_INVOKABLE void addItem(const QString &path, PlaylistModel::Behavior behavior);
    Q_INVOKABLE void addItem(const QUrl &url, PlaylistModel::Behavior behavior);
    Q_INVOKABLE void addItems(const QList<QUrl> &urls, PlaylistModel::Behavior behavior);
    Q_INVOKABLE void updateMetadata();
    Q_INVOKABLE void updateMetadataForRow(int row);

    // Model getters for convenience
    PlaylistProxyModel *playlistProxyModel() const;
    PlaylistSortProxyModel *playlistSortProxyModel() const;
    PlaylistModel *playlistModel() const;

    void saveInternalPlaylist(const QString &path, const QString &playlistName);

Q_SIGNALS:
    void selectionCountChanged();
    void itemCountChanged();
    void itemsSorted();
    void itemsMoved();
    void itemsRemoved();
    void itemsInserted();
    void searchTextChanged();
    void sortOrderChanged();
    void showSectionsChanged();
    void isUpdatingMetadataChanged();

private:
    void onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void shufflePlaylistModel();

    QModelIndex mapFromPlaylistModel(uint row) const;
    QModelIndex mapToPlaylistModel(uint row) const;

    // Splits the selection from the given index
    void splitItemSelection(const QModelIndexList &original, int splitRow, bool isTopDown, QModelIndexList &lowerPart, QModelIndexList &upperPart);
    QModelIndexList selectedRows() const;

    std::unique_ptr<PlaylistModel> m_playlistModel;
    std::unique_ptr<PlaylistSortProxyModel> m_playlistSortProxyModel;
    std::unique_ptr<PlaylistProxyModel> m_playlistProxyModel;
    QItemSelectionModel m_selectionModel;
    bool m_scheduledReshuffle{false};
    bool m_isUpdatingMetadata{false};
};

#endif // PLAYLISTFILTERPROXYMODEL_H
