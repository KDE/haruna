/*
 * SPDX-FileCopyrightText: 2021 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pathutils.h"

#include <QDir>
#include <QFileInfo>
#include <QQmlEngine>

#include <KIO/OpenFileManagerWindowJob>
#include <KSharedConfig>

using namespace Qt::StringLiterals;

class PathUtilsPrivate
{
    Q_DISABLE_COPY(PathUtilsPrivate);

public:
    PathUtilsPrivate()
        : m_config(KSharedConfig::openConfig(u"haruna/haruna.conf"_s, KConfig::SimpleConfig, QStandardPaths::GenericConfigLocation))
        , m_ccConfig(KSharedConfig::openConfig(u"haruna/custom-commands.conf"_s, KConfig::SimpleConfig, QStandardPaths::GenericConfigLocation))
        , m_shortcutsConfig(KSharedConfig::openConfig(u"haruna/shortcuts.conf"_s, KConfig::SimpleConfig, QStandardPaths::GenericConfigLocation))
    {
    }
    KSharedConfig::Ptr m_config;
    KSharedConfig::Ptr m_ccConfig;
    KSharedConfig::Ptr m_shortcutsConfig;
};

PathUtils *PathUtils::instance()
{
    static PathUtils pu;
    return &pu;
}

PathUtils *PathUtils::create(QQmlEngine *, QJSEngine *)
{
    QQmlEngine::setObjectOwnership(instance(), QQmlEngine::CppOwnership);
    return instance();
}

PathUtils::PathUtils()
    : d_ptr{std::make_unique<PathUtilsPrivate>()}
{
}

QString PathUtils::configFileParentPath(ConfigFile configFile)
{
    switch (configFile) {
    case ConfigFile::Main: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_config->locationType()).append(u"/haruna"_s);
        if (QFileInfo::exists(path)) {
            return path;
        }
        break;
    }
    case ConfigFile::CustomCommands: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_ccConfig->locationType()).append(u"/haruna"_s);
        if (QFileInfo::exists(path)) {
            return path;
        }
        break;
    }
    case ConfigFile::Shortcuts: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_shortcutsConfig->locationType()).append(u"/haruna"_s);
        if (QFileInfo::exists(path)) {
            return path;
        }
        break;
    }
    case ConfigFile::Database:
    case ConfigFile::PlaylistCache: {
        auto path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).append(u"/haruna"_s);

        if (QFileInfo::exists(path)) {
            return path;
        }
        break;
    }
    }

    return {};
}

QString PathUtils::configFilePath(ConfigFile configFile)
{
    switch (configFile) {
    case ConfigFile::Main: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_config->locationType()).append(u"/"_s);
        return path.append(d_ptr->m_config->name());
    }
    case ConfigFile::CustomCommands: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_ccConfig->locationType()).append(u"/"_s);
        return path.append(d_ptr->m_ccConfig->name());
    }
    case ConfigFile::Shortcuts: {
        auto path = QStandardPaths::writableLocation(d_ptr->m_shortcutsConfig->locationType()).append(u"/"_s);
        return path.append(d_ptr->m_shortcutsConfig->name());
    }
    case ConfigFile::Database: {
        auto path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).append(u"/haruna/"_s);

        QDir dir(path);
        if (dir.exists()) {
            return path.append(u"haruna.db"_s);
        }
        if (dir.mkpath(path)) {
            return path.append(u"haruna.db"_s);
        }

        return {};
    }
    case ConfigFile::PlaylistCache: {
        auto path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).append(u"/haruna/"_s);

        QDir dir(path);
        if (dir.exists()) {
            return path.append(u"playlists.json"_s);
        }
        if (dir.mkpath(path)) {
            return path.append(u"playlists.json"_s);
        }

        return {};
    }
    }

    return {};
}

QString PathUtils::playlistsFolder()
{
    auto path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    path.append(u"/haruna/playlists"_s);

    QDir dir(path);
    if (dir.exists()) {
        return path;
    }
    if (dir.mkpath(path)) {
        return path;
    }

    return {};
}

void PathUtils::highlightInFileManager(const QString &path)
{
    KIO::highlightInFileManager({QUrl::fromUserInput(path)});
}

bool PathUtils::pathExists(const QString &path)
{
    return QFileInfo::exists(path);
}

bool PathUtils::isFile(const QString &path)
{
    QFileInfo fi(path);
    return fi.isFile();
}

bool PathUtils::isDir(const QString &path)
{
    QFileInfo fi(path);
    return fi.isDir();
}

QUrl PathUtils::pathToUrl(const QString &path)
{
    return QUrl::fromUserInput(path);
}

QString PathUtils::urlToPath(const QUrl &url)
{
    return url.toLocalFile();
}

QString PathUtils::parentPath(const QString &path)
{
    QString _path = path;
    if (_path.endsWith(u"/"_s)) {
        _path.removeLast();
    }

    QFileInfo fileInfo(_path);

    return fileInfo.absolutePath();
}

QUrl PathUtils::parentUrl(const QUrl &url)
{
    if (!url.isLocalFile()) {
        return url;
    }
    const auto _filePath = urlToPath(url);
    const auto _parentPath = parentPath(_filePath);
    const auto _url = pathToUrl(_parentPath);

    return _url;
}

#include "moc_pathutils.cpp"
