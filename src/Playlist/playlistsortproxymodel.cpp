/*
 * SPDX-FileCopyrightText: 2025 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <QMetaEnum>
#include <QTimer>

#include <KLocalizedString>

#include "playlistmodel.h"
#include "playlistsortproxymodel.h"

using Category = PlaylistSortPropertyModel::Category;
using namespace Qt::StringLiterals;

PlaylistSortProxyModel::PlaylistSortProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    m_customSort.activeSortProperties = std::make_unique<PlaylistSortPropertyModel>(this);
    m_customSort.availableSortProperties = std::make_unique<PlaylistSortPropertyModel>(this);
    m_customSort.availableSortPropertiesProxy = std::make_unique<PlaylistSortPropertyProxyModel>(this);
    m_customSort.activeGroupProperties = std::make_unique<PlaylistSortPropertyModel>(this);
    m_customSort.availableGroupProperties = std::make_unique<PlaylistSortPropertyModel>(this);
    m_customSort.availableGroupPropertiesProxy = std::make_unique<PlaylistSortPropertyProxyModel>(this);

    setDynamicSortFilter(true);
    m_customSort.availableSortPropertiesProxy->setSourceModel(m_customSort.availableSortProperties.get());
    m_customSort.availableGroupPropertiesProxy->setSourceModel(m_customSort.availableGroupProperties.get());

    SortProperty sortProperty;
    // Set available sorting properties
    sortProperty.text = i18nc("@label:button file name", "File Name");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::FileName);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button duration", "Duration");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Duration);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString; // formattedDuration is a QString
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button date", "Date");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Date);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QDateTime;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button file size", "File Size");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::FileSize);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::LongLong;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button title", "Title");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Title);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button, as in 'Track no on a Audio CD', not 'subtitle track'", "Track No");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::TrackNo);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::Int;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button sample rate", "Sample Rate");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::SampleRate);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::Int;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button bitrate", "Bitrate");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Bitrate);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::LongLong;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);

    // Set available grouping properties
    sortProperty.text = i18nc("@label:button folder", "Folder");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Folder);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button file type", "Type");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::FileType);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button file extension", "Extension");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Extension);
    sortProperty.category = Category::FileCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button disc no", "Disc No");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::DiscNo);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::Int;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button release year", "Release Year");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::ReleaseYear);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::Int;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button genre", "Genre");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Genre);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button album", "Album");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Album);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button artist", "Artist");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Artist);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button album artist", "Album Artist");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::AlbumArtist);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button composer", "Composer");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Composer);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button lyricist", "Lyricist");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Lyricist);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button audio codec", "Audio Codec");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::AudioCodec);
    sortProperty.category = Category::AudioCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button framerate", "Framerate");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Framerate);
    sortProperty.category = Category::VideoCategory;
    sortProperty.type = QMetaType::Double;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button video codec", "Video Codec");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::VideoCodec);
    sortProperty.category = Category::VideoCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button video orientation", "Orientation");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Orientation);
    sortProperty.category = Category::VideoCategory;
    sortProperty.type = QMetaType::Int;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    sortProperty.text = i18nc("@label:button resolution", "Resolution");
    sortProperty.sort = static_cast<int>(SortAndGroupFields::Resolution);
    sortProperty.category = Category::VideoCategory;
    sortProperty.type = QMetaType::QString;
    m_customSort.availableSortProperties->appendSortProperty(sortProperty);
    m_customSort.availableGroupProperties->appendSortProperty(sortProperty);

    connect(m_customSort.activeGroupProperties.get(),
            &PlaylistSortPropertyModel::propertiesChanged,
            this,
            &PlaylistSortProxyModel::onActiveCustomGroupPropertiesChanged);
    connect(m_customSort.activeSortProperties.get(),
            &PlaylistSortPropertyModel::propertiesChanged,
            this,
            &PlaylistSortProxyModel::onActiveCustomSortPropertiesChanged);
}

QVariant PlaylistSortProxyModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    // Only handle Section role here
    if (role == PlaylistModel::Roles::SectionRole) {
        if (m_customSort.indexToSection.empty()) {
            return {};
        }

        QSharedPointer sectionPtr = m_customSort.indexToSection.value(index.row());
        if (!m_customSort.showSections || sectionPtr.isNull()) {
            return {};
        }
        return *sectionPtr.data();
    }

    return sourceModel()->data(mapToSource(index), role);
}

bool PlaylistSortProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    if (m_sortPreset == SortAndGroupFields::Custom) {
        const auto &properties = m_customSort.activeSortProperties->properties();
        for (const auto &sortProperty : properties) {
            const int result = compareByProperty(source_left, source_right, sortProperty);
            if (result != 0) {
                return result < 0;
            }
        }
        if (m_sortPreset == SortAndGroupFields::None && m_sortingOrder == Qt::DescendingOrder) {
            return source_left.row() > source_right.row();
        }
        return source_left.row() < source_right.row();
    } else {
        const auto sortProperty = m_customSort.availableSortProperties->findSortProperty(static_cast<int>(m_sortPreset));
        const int result = compareByProperty(source_left, source_right, sortProperty);
        if (result != 0) {
            return result < 0;
        }

        if (m_sortPreset == SortAndGroupFields::None && m_sortingOrder == Qt::DescendingOrder) {
            return source_left.row() > source_right.row();
        }
        return source_left.row() < source_right.row();
    }
}

int PlaylistSortProxyModel::compareByProperty(const QModelIndex &source_left, const QModelIndex &source_right, const SortProperty &sortProperty) const
{
    const auto compareRole = [&](int role, QMetaType::Type type) {
        return compareVariants(sourceModel()->data(source_left, role), sourceModel()->data(source_right, role), type);
    };

    int compare = 0;
    if (sortProperty.sort == static_cast<int>(SortAndGroupFields::Resolution)) {
        // Sort by height first, then width
        compare = compareRole(PlaylistModel::DisplayedHeightRole, QMetaType::Int);
        if (compare == 0) {
            compare = compareRole(PlaylistModel::DisplayedWidthRole, QMetaType::Int);
        }
    } else {
        compare = compareRole(sortProperty.sort, sortProperty.type);
    }

    const auto order = PlaylistSortPropertyModel::SortOrder(sortProperty.order);
    const bool isDescending =
        order == PlaylistSortPropertyModel::Descending || (order == PlaylistSortPropertyModel::SameAsPrimary && m_sortingOrder == Qt::DescendingOrder);

    return isDescending ? -compare : compare;
}

void PlaylistSortProxyModel::setSourceModel(QAbstractItemModel *sourceModel)
{
    QSortFilterProxyModel::setSourceModel(sourceModel);
    auto *playlistModel = qobject_cast<PlaylistModel *>(sourceModel);

    // When a new item is inserted, recreate sections with the new metadata after it is ready
    connect(playlistModel, &PlaylistModel::metaDataReady, this, &PlaylistSortProxyModel::scheduleSectionRecreation);
    connect(this, &QAbstractItemModel::rowsInserted, this, &PlaylistSortProxyModel::scheduleSectionRecreation);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &PlaylistSortProxyModel::scheduleSectionRecreation);
}

PlaylistSortProxyModel::SortAndGroupFields PlaylistSortProxyModel::sortPreset() const
{
    return m_sortPreset;
}

void PlaylistSortProxyModel::setSortPreset(SortAndGroupFields preset)
{
    m_sortPreset = preset;
    if (preset == SortAndGroupFields::Manual) {
        return;
    }
    sortItems();
    recreateSections();
}

void PlaylistSortProxyModel::setSortOrder(Qt::SortOrder order)
{
    m_sortingOrder = order;
    sortItems();
    recreateSections();
}

void PlaylistSortProxyModel::sortItems()
{
    invalidate();
    // Note that Qt::SortOrder::AscendingOrder is given here regardless of m_sortingOrder
    // because  the order will be handled inside custom lessThan() method.
    sort(0, Qt::SortOrder::AscendingOrder);
}

Qt::SortOrder PlaylistSortProxyModel::sortingOrder() const
{
    return m_sortingOrder;
}

void PlaylistSortProxyModel::addCustomSortProperty(SortAndGroupFields sort)
{
    SortProperty property = m_customSort.availableSortProperties->takeSortProperty(static_cast<int>(sort));
    m_customSort.activeSortProperties->appendSortProperty(property);
}

void PlaylistSortProxyModel::removeCustomSortProperty(uint index)
{
    SortProperty property = m_customSort.activeSortProperties->properties().at(index);
    m_customSort.activeSortProperties->removeProperty(index);
    m_customSort.availableSortProperties->appendSortProperty(property);
}

void PlaylistSortProxyModel::addCustomGroupProperty(SortAndGroupFields group)
{
    if (group == SortAndGroupFields::Separator) {
        SortProperty sortProperty;
        sortProperty.text = i18nc("@label:button put new line", "New Line");
        sortProperty.category = Category::SeparatorCategory;
        sortProperty.sort = static_cast<int>(SortAndGroupFields::Separator);
        m_customSort.activeGroupProperties->appendSortProperty(sortProperty);
        return;
    }
    SortProperty property = m_customSort.availableGroupProperties->takeSortProperty(static_cast<int>(group));
    m_customSort.activeGroupProperties->appendSortProperty(property);
}

void PlaylistSortProxyModel::removeCustomGroupProperty(uint index)
{
    SortProperty property = m_customSort.activeGroupProperties->properties().at(index);
    m_customSort.activeGroupProperties->removeProperty(index);
    if (property.sort == static_cast<int>(SortAndGroupFields::Separator)) {
        return;
    }
    m_customSort.availableGroupProperties->appendSortProperty(property);
}

void PlaylistSortProxyModel::onActiveCustomSortPropertiesChanged()
{
    sortItems();
    recreateSections();
}

void PlaylistSortProxyModel::onActiveCustomGroupPropertiesChanged()
{
    recreateSections();
}

void PlaylistSortProxyModel::setCustomGroupPropertyHideBlank(uint index, bool hide)
{
    m_customSort.activeGroupProperties->setHideBlank(index, hide);
    onActiveCustomGroupPropertiesChanged();
}

void PlaylistSortProxyModel::setCustomSortPropertySortOrder(uint index, int order)
{
    m_customSort.activeSortProperties->setOrder(index, order);
    onActiveCustomSortPropertiesChanged();
}

QString PlaylistSortProxyModel::sortAndGroupFieldsToString(SortAndGroupFields value)
{
    const auto *key = QMetaEnum::fromType<SortAndGroupFields>().valueToKey(static_cast<int>(value));
    if (key == nullptr) {
        return u"None"_s;
    }
    return QString::fromLatin1(key);
}

PlaylistSortProxyModel::SortAndGroupFields PlaylistSortProxyModel::sortAndGroupFieldsFromString(const QString &str)
{
    bool ok = false;
    const int value = QMetaEnum::fromType<SortAndGroupFields>().keyToValue(str.toLatin1().constData(), &ok);

    if (!ok) {
        return SortAndGroupFields::None;
    }

    return static_cast<SortAndGroupFields>(value);
}

int PlaylistSortProxyModel::compareVariants(const QVariant &l, const QVariant &r, QMetaType::Type type) const
{
    const auto threeWay = [](const auto &a, const auto &b) {
        if (a < b) {
            return -1;
        }
        if (a > b) {
            return 1;
        }
        return 0;
    };

    switch (type) {
    case QMetaType::QString: {
        return QString::compare(l.toString(), r.toString(), Qt::CaseInsensitive);
    }
    case QMetaType::Int: {
        return threeWay(l.toInt(), r.toInt());
    }
    case QMetaType::LongLong: {
        return threeWay(l.toLongLong(), r.toLongLong());
    }
    case QMetaType::Double: {
        return threeWay(l.toInt(), r.toInt());
    }
    case QMetaType::QDateTime: {
        return threeWay(l.toInt(), r.toInt());
    }
    default: {
        return 0;
    }
    }
}

void PlaylistSortProxyModel::recreateSections()
{
    // After sorting is done, re-evaluate the sections and store them
    m_customSort.sectionMap.clear();
    m_customSort.sectionToPtr.clear();
    m_customSort.indexToSection.clear();

    if (m_sortPreset != SortAndGroupFields::Custom) {
        // sections are shown only for custom sorting
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
        Q_EMIT groupingChanged();
        return;
    }

    if (!m_customSort.showSections || m_customSort.activeGroupProperties->properties().isEmpty()) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
        Q_EMIT groupingChanged();
        return;
    }

    for (int i = 0; i < rowCount(); ++i) {
        QStringList sectionList = getSectionLists(index(i, 0));
        QString section = sectionList.join(u" · ");

        if (!m_customSort.sectionMap.contains(section)) {
            m_customSort.sectionMap.insert(section, sectionList);
            auto ptr = QSharedPointer<QString>::create(section);
            m_customSort.sectionToPtr.insert(section, ptr);
            m_customSort.indexToSection.insert(i, ptr);
        } else {
            // Same section string, find the instance of it an point to it
            m_customSort.indexToSection.insert(i, m_customSort.sectionToPtr.value(section));
        }
    }
    Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
    Q_EMIT groupingChanged();
}

void PlaylistSortProxyModel::scheduleSectionRecreation()
{
    if (m_scheduledSectionRecreation) {
        return;
    }
    m_scheduledSectionRecreation = true;

    // Allow queuing the recreate function to be executed once at the end of the event loop
    QTimer::singleShot(0, this, [this]() {
        recreateSections();
        m_scheduledSectionRecreation = false;
    });
}

QStringList PlaylistSortProxyModel::getSectionLists(const QModelIndex &index)
{
    // Sections are calculated per item. There can be 1 or more rows in the section depending on number of NewLines.
    // 1. Each group property in the active group is extracted from the playlist items and appended to the currentSectionRow.
    // 2. If there are NewLine(s) in the active group, then currentSectionRow is joined with "·" after each NewLine.
    //    Joined string is appended into sectionRows.
    // 3. At the end, the last currentSectionRow is joined into a string by the same method and inserted into sectionRows
    // 4. sectionRows is returned

    QStringList sectionRows;
    QStringList currentSectionRow;
    QList<bool> hideBlankRow;

    // Initialize placeholder values for missing properties.
    // clang-format off
    QHash<SortAndGroupFields, QString> placeholders = {
        {SortAndGroupFields::Genre,         i18nc("@title:group", "No Genre")},
        {SortAndGroupFields::Album,         i18nc("@title:group", "No Album")},
        {SortAndGroupFields::Artist,        i18nc("@title:group", "No Artist")},
        {SortAndGroupFields::AlbumArtist,   i18nc("@title:group", "No Album Artist")},
        {SortAndGroupFields::Composer,      i18nc("@title:group", "No Composer")},
        {SortAndGroupFields::Lyricist,      i18nc("@title:group", "No Lyricist")},
        {SortAndGroupFields::ReleaseYear,   i18nc("@title:group", "No Release Year")},
        {SortAndGroupFields::Resolution,    i18nc("@title:group", "Not a Video")},
        {SortAndGroupFields::AudioCodec,    i18nc("@title:group", "No Audio Codec")},
        {SortAndGroupFields::VideoCodec,    i18nc("@title:group", "No Video Codec")},
    };
    // clang-format on

    const auto properties = m_customSort.activeGroupProperties->properties();
    for (const auto &sortProperty : properties) {
        bool hideBlank = sortProperty.hideBlank; // show in the section if and only if it exists

        switch (SortAndGroupFields(sortProperty.sort)) {
        case SortAndGroupFields::Folder: {
            QString folderPath = sourceModel()->data(mapToSource(index), sortProperty.sort).toString();
            currentSectionRow.append(folderPath);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::Extension: {
            QString extension = sourceModel()->data(mapToSource(index), sortProperty.sort).toString();
            currentSectionRow.append(extension);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::DiscNo: {
            int discNo = sourceModel()->data(mapToSource(index), sortProperty.sort).toInt();
            QString disc = i18nc("@title:group disc", "Disc") + u" " + QString::number(discNo);
            // Disc No should be 0 if the metadata field for it does not exist
            if (discNo <= 0 && hideBlank) {
                break;
            }
            currentSectionRow.append(disc);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::ReleaseYear: {
            int releaseYear = sourceModel()->data(mapToSource(index), sortProperty.sort).toInt();
            if (releaseYear <= 0) {
                if (!hideBlank) {
                    QString placeholder = placeholders.value(SortAndGroupFields(sortProperty.sort));
                    currentSectionRow.append(placeholder);
                    hideBlankRow.append(hideBlank);
                }
                break;
            }
            QString year = QString::number(releaseYear);
            currentSectionRow.append(year);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::Framerate: {
            double fps = sourceModel()->data(mapToSource(index), sortProperty.sort).toDouble();
            int fpsDecimal = static_cast<int>(fps);
            if (fps > fpsDecimal) {
                // Values like 29.97 or 59.94. Show them as float
                currentSectionRow.append(QString::number(fps, 'f', 3) + u"fps");
            } else {
                currentSectionRow.append(QString::number(fpsDecimal) + u"fps");
            }
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::Resolution: {
            int height = sourceModel()->data(mapToSource(index), PlaylistModel::DisplayedHeightRole).toInt();
            int width = sourceModel()->data(mapToSource(index), PlaylistModel::DisplayedWidthRole).toInt();
            if (height == 0 || width == 0) {
                if (!hideBlank) {
                    QString placeholder = placeholders.value(SortAndGroupFields(sortProperty.sort));
                    currentSectionRow.append(placeholder);
                    hideBlankRow.append(hideBlank);
                }
                break;
            }
            QString resolution(QString::number(width) + u"×" + QString::number(height));
            currentSectionRow.append(resolution);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::FileType: {
            QString type = sourceModel()->data(mapToSource(index), sortProperty.sort).toString();
            if (type == u"video") {
                currentSectionRow.append(i18nc("@title:group", "Video File"));
                hideBlankRow.append(hideBlank);
            } else if (type == u"audio") {
                currentSectionRow.append(i18nc("@title:group", "Audio File"));
                hideBlankRow.append(hideBlank);
            }
            break;
        }
        case SortAndGroupFields::AudioCodec:
        case SortAndGroupFields::VideoCodec: {
            QString codec = sourceModel()->data(mapToSource(index), sortProperty.sort).toString();
            if (codec.isEmpty()) {
                if (!hideBlank) {
                    QString placeholder = placeholders.value(SortAndGroupFields(sortProperty.sort));
                    currentSectionRow.append(placeholder);
                    hideBlankRow.append(hideBlank);
                }
                break;
            }
            currentSectionRow.append(codec);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::Orientation: {
            int orientation = sourceModel()->data(mapToSource(index), sortProperty.sort).toInt();
            switch (VideoMetaData::Orientation(orientation)) {
            case VideoMetaData::Landscape:
                currentSectionRow.append(i18nc("@title:group", "Landscape"));
                hideBlankRow.append(hideBlank);
                break;
            case VideoMetaData::Portrait:
                currentSectionRow.append(i18nc("@title:group", "Portrait"));
                hideBlankRow.append(hideBlank);
                break;
            case VideoMetaData::Square:
                currentSectionRow.append(i18nc("@title:group", "Square"));
                hideBlankRow.append(hideBlank);
                break;
            }
            break;
        }
        // Media Data
        case SortAndGroupFields::Genre:
        case SortAndGroupFields::Album:
        case SortAndGroupFields::Artist:
        case SortAndGroupFields::AlbumArtist:
        case SortAndGroupFields::Composer:
        case SortAndGroupFields::Lyricist: {
            const auto sgField = static_cast<int>(SortAndGroupFields(sortProperty.sort));
            QString itemString = sourceModel()->data(mapToSource(index), sgField).toString();
            if (itemString.isEmpty()) {
                if (!hideBlank) {
                    QString placeholder = placeholders.value(SortAndGroupFields(sortProperty.sort));
                    currentSectionRow.append(placeholder);
                    hideBlankRow.append(hideBlank);
                }
                break;
            }
            if (currentSectionRow.contains(itemString)) {
                // Combine the fields with the same string name if partial is set
                // ie. Album and AlbumArtist might be same for some audio files. Do not repeat them.
                if (hideBlank) {
                    break;
                }
                auto itemIndex = currentSectionRow.indexOf(itemString);
                if (hideBlankRow.at(itemIndex)) {
                    break;
                }
            }
            if (hideBlank && currentSectionRow.contains(itemString)) {
                break;
            }
            currentSectionRow.append(itemString);
            hideBlankRow.append(hideBlank);
            break;
        }
        case SortAndGroupFields::Separator: {
            if (!currentSectionRow.isEmpty()) {
                // Append U+200B (zero width space) to make the section different
                // otherwise, sections will not be updated for some cases
                currentSectionRow.back().append(u"\u200B"_s);
                sectionRows.append(currentSectionRow.join(u" · "));
                currentSectionRow.clear();
                hideBlankRow.clear();
            }
            break;
        }
        case SortAndGroupFields::None:
        case SortAndGroupFields::Custom:
        case SortAndGroupFields::FileName:
        case SortAndGroupFields::Duration:
        case SortAndGroupFields::Date:
        case SortAndGroupFields::FileSize:
        case SortAndGroupFields::Title:
        case SortAndGroupFields::TrackNo:
        case SortAndGroupFields::SampleRate:
        case SortAndGroupFields::Bitrate:
        case SortAndGroupFields::Manual:
            return {};
        }
    }

    if (!currentSectionRow.isEmpty()) {
        sectionRows.append(currentSectionRow.join(u" · "));
    }

    return sectionRows;
}

const QHash<QString, QStringList> &PlaylistSortProxyModel::sectionMap() const
{
    return m_customSort.sectionMap;
}

PlaylistSortPropertyProxyModel *PlaylistSortProxyModel::availableGroupPropertiesProxyModel() const
{
    return m_customSort.availableGroupPropertiesProxy.get();
}

PlaylistSortPropertyProxyModel *PlaylistSortProxyModel::availableSortPropertiesProxy() const
{
    return m_customSort.availableSortPropertiesProxy.get();
}

PlaylistSortPropertyModel *PlaylistSortProxyModel::activeGroupPropertiesModel() const
{
    return m_customSort.activeGroupProperties.get();
}

PlaylistSortPropertyModel *PlaylistSortProxyModel::activeSortPropertiesModel() const
{
    return m_customSort.activeSortProperties.get();
}

bool PlaylistSortProxyModel::showSections() const
{
    return m_customSort.showSections;
}

void PlaylistSortProxyModel::setShowSections(bool newShowSections)
{
    m_customSort.showSections = newShowSections;
    recreateSections();
}

#include "moc_playlistsortproxymodel.cpp"
