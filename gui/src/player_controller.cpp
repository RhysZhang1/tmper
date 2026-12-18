#include "player_controller.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonValue>
#include <QtMath>

namespace {

QString formatDurationMMSS(double secs) {
    if (secs <= 0.0 || !std::isfinite(secs)) {
        return QStringLiteral("00:00");
    }
    const qint64 total = qRound64(secs);
    const qint64 mins = total / 60;
    const qint64 rem = total % 60;
    return QStringLiteral("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(rem, 2, 10, QLatin1Char('0'));
}

QString parsePlaybackStatus(const QJsonValue &val, QString *failedReason = nullptr) {
    if (val.isString()) {
        return val.toString();
    }
    if (val.isObject()) {
        const QJsonObject obj = val.toObject();
        if (obj.contains(QStringLiteral("Failed"))) {
            if (failedReason) {
                *failedReason = obj.value(QStringLiteral("Failed")).toString();
            }
            return QStringLiteral("Failed");
        }
    }
    return QStringLiteral("Stopped");
}

bool isAudioExtension(const QString &path) {
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QLatin1String("mp3") || ext == QLatin1String("flac") ||
           ext == QLatin1String("ogg") || ext == QLatin1String("wav") ||
           ext == QLatin1String("aac") || ext == QLatin1String("m4a") ||
           ext == QLatin1String("aiff") || ext == QLatin1String("aif");
}

} // namespace

// ═══════════════════════ QueueListModel ═══════════════════════

QueueListModel::QueueListModel(QObject *parent) : QAbstractListModel(parent) {}

int QueueListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_filteredIndices.size());
}

QVariant QueueListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_filteredIndices.size()) {
        return {};
    }
    const int origIdx = m_filteredIndices.at(index.row());
    const QueueTrackItem &item = m_all.at(origIdx);
    switch (role) {
    case PathRole:
        return item.path;
    case TitleRole:
        return item.title;
    case ArtistRole:
        return item.artist;
    case DurationRole:
        return item.durationSecs;
    case DurationTextRole:
        return formatDurationMMSS(item.durationSecs);
    case IsPlayingRole:
        return !m_playingPath.isEmpty() && item.path == m_playingPath;
    case OriginalIndexRole:
        return origIdx;
    default:
        return {};
    }
}

QHash<int, QByteArray> QueueListModel::roleNames() const {
    return {
        {PathRole, "path"},
        {TitleRole, "title"},
        {ArtistRole, "artist"},
        {DurationRole, "duration"},
        {DurationTextRole, "durationText"},
        {IsPlayingRole, "isPlaying"},
        {OriginalIndexRole, "originalIndex"},
    };
}

void QueueListModel::setTracks(QVector<QueueTrackItem> tracks) {
    m_all = std::move(tracks);
    m_totalDurationSecs = 0.0;
    for (const auto &t : m_all) {
        m_totalDurationSecs += qMax(0.0, t.durationSecs);
    }
    rebuildFilter();
}

void QueueListModel::setFilter(const QString &query) {
    const QString trimmed = query.trimmed();
    if (m_filter == trimmed) {
        return;
    }
    m_filter = trimmed;
    rebuildFilter();
}

void QueueListModel::setPlayingPath(const QString &path) {
    if (m_playingPath == path) {
        return;
    }
    m_playingPath = path;
    if (!m_filteredIndices.isEmpty()) {
        emit dataChanged(index(0), index(static_cast<int>(m_filteredIndices.size()) - 1),
                         {IsPlayingRole});
    }
}

void QueueListModel::rebuildFilter() {
    beginResetModel();
    m_filteredIndices.clear();
    const QString needle = m_filter.toLower();
    for (int i = 0; i < m_all.size(); ++i) {
        if (needle.isEmpty()) {
            m_filteredIndices.push_back(i);
            continue;
        }
        const auto &t = m_all.at(i);
        if (t.title.toLower().contains(needle) || t.artist.toLower().contains(needle) ||
            t.path.toLower().contains(needle)) {
            m_filteredIndices.push_back(i);
        }
    }
    endResetModel();
    emit countsChanged();
}

// ═══════════════════════ TrackLineListModel ═══════════════════════

TrackLineListModel::TrackLineListModel(QObject *parent) : QAbstractListModel(parent) {}

int TrackLineListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_tracks.size());
}

QVariant TrackLineListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tracks.size()) {
        return {};
    }
    const auto &t = m_tracks.at(index.row());
    switch (role) {
    case PathRole:
        return t.path;
    case TitleRole:
        return t.title;
    case ArtistRole:
        return t.artist;
    case DisplayTitleRole:
        return t.artist.isEmpty() ? t.title : QStringLiteral("%1 — %2").arg(t.title, t.artist);
    default:
        return {};
    }
}

QHash<int, QByteArray> TrackLineListModel::roleNames() const {
    return {
        {PathRole, "path"},
        {TitleRole, "title"},
        {ArtistRole, "artist"},
        {DisplayTitleRole, "displayTitle"},
    };
}

void TrackLineListModel::setTracks(QVector<TrackLineItem> tracks) {
    beginResetModel();
    m_tracks = std::move(tracks);
    endResetModel();
    emit countChanged();
}

// ═══════════════════════ PlaylistListModel ═══════════════════════

PlaylistListModel::PlaylistListModel(QObject *parent) : QAbstractListModel(parent) {}

int PlaylistListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_playlists.size());
}

QVariant PlaylistListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_playlists.size()) {
        return {};
    }
    const auto &pl = m_playlists.at(index.row());
    switch (role) {
    case PlaylistIdRole:
        return pl.id;
    case NameRole:
        return pl.name;
    case SongCountRole:
        return static_cast<int>(pl.songs.size());
    case IsActiveRole:
        return pl.id == m_activeId;
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistListModel::roleNames() const {
    return {
        {PlaylistIdRole, "playlistId"},
        {NameRole, "name"},
        {SongCountRole, "songCount"},
        {IsActiveRole, "isActive"},
    };
}

void PlaylistListModel::setPlaylists(const QVector<PlaylistEntry> &playlists) {
    beginResetModel();
    m_playlists = playlists;
    endResetModel();
    emit countChanged();
}

void PlaylistListModel::setActivePlaylistId(qint64 id) {
    if (m_activeId == id) {
        return;
    }
    m_activeId = id;
    if (!m_playlists.isEmpty()) {
        emit dataChanged(index(0), index(static_cast<int>(m_playlists.size()) - 1),
                         {IsActiveRole});
    }
}

// ═══════════════════════ PlaylistSongsModel ═══════════════════════

PlaylistSongsModel::PlaylistSongsModel(QObject *parent) : QAbstractListModel(parent) {}

int PlaylistSongsModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_songs.size());
}

QVariant PlaylistSongsModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_songs.size()) {
        return {};
    }
    const QString &path = m_songs.at(index.row());
    const QFileInfo info(path);
    switch (role) {
    case IndexRole:
        return index.row();
    case PathRole:
        return path;
    case FileNameRole:
        return info.completeBaseName().isEmpty() ? info.fileName() : info.completeBaseName();
    case DirectoryRole:
        return info.dir().dirName();
    case IsPlayingRole:
        return !m_playingPath.isEmpty() && path == m_playingPath;
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistSongsModel::roleNames() const {
    return {
        {IndexRole, "songIndex"},
        {PathRole, "path"},
        {FileNameRole, "fileName"},
        {DirectoryRole, "directory"},
        {IsPlayingRole, "isPlaying"},
    };
}

void PlaylistSongsModel::setSongs(const QStringList &songs) {
    beginResetModel();
    m_songs = songs;
    endResetModel();
    emit countChanged();
}

void PlaylistSongsModel::setPlayingPath(const QString &path) {
    if (m_playingPath == path) {
        return;
    }
    m_playingPath = path;
    if (!m_songs.isEmpty()) {
        emit dataChanged(index(0), index(static_cast<int>(m_songs.size()) - 1), {IsPlayingRole});
    }
}

// ═══════════════════════ LyricsListModel ═══════════════════════

LyricsListModel::LyricsListModel(QObject *parent) : QAbstractListModel(parent) {}

int LyricsListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_track.lines.size());
}

QVariant LyricsListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_track.lines.size()) {
        return {};
    }
    const auto &line = m_track.lines.at(index.row());
    const bool isCurrent = (index.row() == m_activeIndex);
    switch (role) {
    case TimestampRole:
        return line.timestampSecs;
    case TimeTextRole:
        return formatDurationMMSS(line.timestampSecs);
    case PlainTextRole:
        return line.text;
    case RichTextRole:
        return isCurrent
                   ? LyricsParser::lineRichText(line, m_adjustedPosSecs, m_activeHex, m_inactiveHex)
                   : line.text.toHtmlEscaped();
    case IsCurrentRole:
        return isCurrent;
    case HasWordsRole:
        return !line.words.isEmpty();
    default:
        return {};
    }
}

QHash<int, QByteArray> LyricsListModel::roleNames() const {
    return {
        {TimestampRole, "timestamp"},
        {TimeTextRole, "timeText"},
        {PlainTextRole, "plainText"},
        {RichTextRole, "richText"},
        {IsCurrentRole, "isCurrent"},
        {HasWordsRole, "hasWords"},
    };
}

void LyricsListModel::setTrack(const LyricTrack &track) {
    beginResetModel();
    m_track = track;
    m_activeIndex = -1;
    m_adjustedPosSecs = 0.0;
    endResetModel();
    emit countChanged();
}

void LyricsListModel::updateProgress(double adjustedPosSecs, int activeIndex,
                                     const QString &activeHex, const QString &inactiveHex) {
    const int prevActive = m_activeIndex;
    const bool colorsChanged = (m_activeHex != activeHex || m_inactiveHex != inactiveHex);
    m_adjustedPosSecs = adjustedPosSecs;
    m_activeIndex = activeIndex;
    m_activeHex = activeHex;
    m_inactiveHex = inactiveHex;

    if (m_track.lines.isEmpty()) {
        return;
    }
    if (colorsChanged) {
        emit dataChanged(index(0), index(static_cast<int>(m_track.lines.size()) - 1),
                         {IsCurrentRole, RichTextRole});
        return;
    }
    if (prevActive != activeIndex) {
        if (prevActive >= 0 && prevActive < m_track.lines.size()) {
            emit dataChanged(index(prevActive), index(prevActive), {IsCurrentRole, RichTextRole});
        }
        if (activeIndex >= 0 && activeIndex < m_track.lines.size()) {
            emit dataChanged(index(activeIndex), index(activeIndex), {IsCurrentRole, RichTextRole});
        }
    } else if (activeIndex >= 0 && activeIndex < m_track.lines.size() &&
               !m_track.lines.at(activeIndex).words.isEmpty()) {
        emit dataChanged(index(activeIndex), index(activeIndex), {RichTextRole});
    }
}

double LyricsListModel::timestampAt(int row) const {
    if (row < 0 || row >= m_track.lines.size()) {
        return -1.0;
    }
    return m_track.lines.at(row).timestampSecs;
}

// ═══════════════════════ PlayerController ═══════════════════════

PlayerController::PlayerController(QObject *parent) : QObject(parent) {
    m_config = ConfigStore::loadOrDefault();
    m_theme.setTheme(m_config.guiTheme);
    m_theme.setAmbientBackdrop(m_config.ambientBackdrop);
    m_volume = m_config.defaultVolume;
    m_preMuteVolume = m_config.defaultVolume;

    connect(&m_ipc, &IpcClient::connectedChanged, this, &PlayerController::onConnectedChanged);
    connect(&m_ipc, &IpcClient::handshakeComplete, this, &PlayerController::onHandshakeComplete);
    connect(&m_ipc, &IpcClient::eventReceived, this, &PlayerController::onEventReceived);
    connect(&m_theme, &ThemeManager::themeChanged, this, &PlayerController::syncLyricsProgress);

    m_interpolateTimer.setInterval(80);
    connect(&m_interpolateTimer, &QTimer::timeout, this, &PlayerController::onInterpolateTick);
    m_interpolateTimer.start();

    m_toastTimer.setSingleShot(true);
    m_toastTimer.setInterval(2600);
    connect(&m_toastTimer, &QTimer::timeout, this, [this]() {
        if (!m_toastMessage.isEmpty()) {
            m_toastMessage.clear();
            emit toastChanged();
        }
    });
}

void PlayerController::setDaemonBinaryHint(const QString &path) {
    m_ipc.setDaemonBinaryHint(path);
}

void PlayerController::setStartupFile(const QString &path) {
    m_startupFile = path;
}

void PlayerController::start() {
    m_ipc.start();
}

void PlayerController::onConnectedChanged(bool connected, const QString &reason) {
    m_connected = connected;
    m_connectionReason = reason;
    if (!connected) {
        m_daemonPid = 0;
    }
    emit connectionChanged();
}

void PlayerController::onHandshakeComplete(quint32 pid) {
    m_daemonPid = pid;
    emit connectionChanged();

    QJsonObject fft;
    fft.insert(QStringLiteral("t"), QStringLiteral("set_fft_params"));
    fft.insert(QStringLiteral("num_bars"), m_config.numBars);
    fft.insert(QStringLiteral("smoothing"), m_config.smoothing);
    m_ipc.sendRequest(fft);

    QJsonObject sub;
    sub.insert(QStringLiteral("t"), QStringLiteral("subscribe_visualizer"));
    sub.insert(QStringLiteral("on"), true);
    m_ipc.sendRequest(sub);

    sendTag(QStringLiteral("library_artists"));
    sendTag(QStringLiteral("get_state"));

    if (!m_startupFile.isEmpty() && !m_startupFileSent) {
        m_startupFileSent = true;
        playFile(m_startupFile);
    }
}

void PlayerController::onEventReceived(const QJsonObject &event) {
    applyEvent(event);
}

void PlayerController::applyEvent(const QJsonObject &event) {
    const QString tag = event.value(QStringLiteral("t")).toString();

    if (tag == QLatin1String("snapshot")) {
        applySnapshot(event);
    } else if (tag == QLatin1String("queue")) {
        QVector<QueueTrackItem> items;
        const QJsonArray arr = event.value(QStringLiteral("tracks")).toArray();
        items.reserve(arr.size());
        for (const QJsonValue &v : arr) {
            const QJsonObject o = v.toObject();
            QueueTrackItem item;
            item.path = o.value(QStringLiteral("path")).toString();
            item.title = o.value(QStringLiteral("title")).toString();
            item.artist = o.value(QStringLiteral("artist")).toString();
            item.durationSecs = o.value(QStringLiteral("duration_secs")).toDouble();
            items.push_back(std::move(item));
        }
        m_queueModel.setTracks(std::move(items));
    } else if (tag == QLatin1String("visualizer")) {
        const QJsonArray arr = event.value(QStringLiteral("bars")).toArray();
        QVariantList list;
        list.reserve(arr.size());
        for (const QJsonValue &v : arr) {
            list.push_back(v.toDouble());
        }
        m_visualizerBars = std::move(list);
        emit visualizerChanged();
    } else if (tag == QLatin1String("library_artists")) {
        QStringList artists;
        for (const QJsonValue &v : event.value(QStringLiteral("artists")).toArray()) {
            artists.push_back(v.toString());
        }
        m_libraryArtists = std::move(artists);
        emit libraryArtistsChanged();
        if (!m_selectedArtist.isEmpty() && m_libraryArtists.contains(m_selectedArtist)) {
            selectArtist(m_selectedArtist);
        } else if (!m_libraryArtists.isEmpty()) {
            selectArtist(m_libraryArtists.first());
        } else {
            m_selectedArtist.clear();
            m_selectedAlbum.clear();
            m_libraryAlbums.clear();
            m_libraryTracksModel.setTracks({});
            emit librarySelectionChanged();
            emit libraryAlbumsChanged();
        }
    } else if (tag == QLatin1String("library_albums")) {
        const QString artist = event.value(QStringLiteral("artist")).toString();
        if (artist != m_selectedArtist) {
            return;
        }
        QStringList albums;
        for (const QJsonValue &v : event.value(QStringLiteral("albums")).toArray()) {
            albums.push_back(v.toString());
        }
        m_libraryAlbums = std::move(albums);
        emit libraryAlbumsChanged();
        if (!m_selectedAlbum.isEmpty() && m_libraryAlbums.contains(m_selectedAlbum)) {
            selectAlbum(artist, m_selectedAlbum);
        } else if (!m_libraryAlbums.isEmpty()) {
            selectAlbum(artist, m_libraryAlbums.first());
        } else {
            m_selectedAlbum.clear();
            m_libraryTracksModel.setTracks({});
            emit librarySelectionChanged();
        }
    } else if (tag == QLatin1String("library_tracks")) {
        const QString artist = event.value(QStringLiteral("artist")).toString();
        const QString album = event.value(QStringLiteral("album")).toString();
        if (artist != m_selectedArtist || album != m_selectedAlbum) {
            return;
        }
        QVector<TrackLineItem> tracks;
        for (const QJsonValue &v : event.value(QStringLiteral("tracks")).toArray()) {
            const QJsonObject o = v.toObject();
            tracks.push_back({o.value(QStringLiteral("path")).toString(),
                              o.value(QStringLiteral("title")).toString(),
                              o.value(QStringLiteral("artist")).toString()});
        }
        m_libraryTracksModel.setTracks(std::move(tracks));
    } else if (tag == QLatin1String("search_results")) {
        const QString query = event.value(QStringLiteral("query")).toString();
        if (query != m_librarySearchQuery) {
            return;
        }
        QVector<TrackLineItem> tracks;
        for (const QJsonValue &v : event.value(QStringLiteral("tracks")).toArray()) {
            const QJsonObject o = v.toObject();
            tracks.push_back({o.value(QStringLiteral("path")).toString(),
                              o.value(QStringLiteral("title")).toString(),
                              o.value(QStringLiteral("artist")).toString()});
        }
        m_searchResultsModel.setTracks(std::move(tracks));
        emit searchResultsChanged();
    } else if (tag == QLatin1String("library_paths")) {
        QStringList paths;
        for (const QJsonValue &v : event.value(QStringLiteral("paths")).toArray()) {
            paths.push_back(v.toString());
        }
        m_libraryPaths = std::move(paths);
        emit libraryPathsChanged();
    } else if (tag == QLatin1String("scan_progress")) {
        m_scanning = true;
        m_scanScanned = event.value(QStringLiteral("scanned")).toInt(0);
        m_scanChangedCount = event.value(QStringLiteral("changed")).toInt(0);
        emit scanChanged();
    } else if (tag == QLatin1String("scan_finished")) {
        m_scanning = event.value(QStringLiteral("active")).toInt(0) > 0;
        m_scanScanned = event.value(QStringLiteral("scanned")).toInt(0);
        m_scanChangedCount = event.value(QStringLiteral("changed")).toInt(0);
        emit scanChanged();
        if (event.value(QStringLiteral("cancelled")).toBool(false)) {
            showToast(QStringLiteral("曲库扫描已取消"));
        } else {
            showToast(QStringLiteral("扫描完成：共 %1 首，更新 %2 首")
                          .arg(m_scanScanned)
                          .arg(m_scanChangedCount));
        }
        requestLibraryArtists();
    } else if (tag == QLatin1String("playlists")) {
        QVector<PlaylistEntry> list;
        for (const QJsonValue &v : event.value(QStringLiteral("playlists")).toArray()) {
            const QJsonObject o = v.toObject();
            PlaylistEntry entry;
            entry.id = o.value(QStringLiteral("id")).toInteger(0);
            entry.name = o.value(QStringLiteral("name")).toString();
            for (const QJsonValue &s : o.value(QStringLiteral("songs")).toArray()) {
                entry.songs.push_back(s.toString());
            }
            list.push_back(std::move(entry));
        }
        m_playlists = std::move(list);
        m_playlistsModel.setPlaylists(m_playlists);

        bool stillExists = false;
        for (const auto &pl : m_playlists) {
            if (pl.id == m_selectedPlaylistId) {
                stillExists = true;
                break;
            }
        }
        if (!stillExists) {
            m_selectedPlaylistId = m_playlists.isEmpty() ? -1 : m_playlists.first().id;
        }
        syncSelectedPlaylistSongs();
        emit playlistsChanged();
        emit selectedPlaylistChanged();

        if (m_pendingPlaylistPlayId >= 0) {
            const qint64 playId = m_pendingPlaylistPlayId;
            m_pendingPlaylistPlayId = -1;
            for (const auto &pl : m_playlists) {
                if (pl.id == playId && !pl.songs.isEmpty()) {
                    playFile(pl.songs.first());
                    break;
                }
            }
        }
    } else if (tag == QLatin1String("playlist_added")) {
        const qint64 newId = event.value(QStringLiteral("id")).toInteger(-1);
        const QString name = event.value(QStringLiteral("name")).toString();
        if (newId >= 0) {
            selectPlaylist(newId);
        }
        showToast(QStringLiteral("已创建歌单：%1").arg(name));
    } else if (tag == QLatin1String("playlist_imported")) {
        const qint64 newId = event.value(QStringLiteral("id")).toInteger(-1);
        const QString name = event.value(QStringLiteral("name")).toString();
        const int songs = event.value(QStringLiteral("songs")).toInt(0);
        if (newId >= 0) {
            selectPlaylist(newId);
        }
        showToast(QStringLiteral("已导入歌单「%1」（%2 首）").arg(name).arg(songs));
    } else if (tag == QLatin1String("playlists_exported")) {
        const int count = static_cast<int>(event.value(QStringLiteral("paths")).toArray().size());
        const int failed = event.value(QStringLiteral("failed")).toInt(0);
        if (failed == 0) {
            showToast(QStringLiteral("已导出 %1 个 M3U 歌单").arg(count));
        } else {
            showToast(QStringLiteral("导出 %1 个成功，%2 个失败").arg(count).arg(failed),
                      QStringLiteral("warn"));
        }
    } else if (tag == QLatin1String("notice")) {
        showToast(event.value(QStringLiteral("message")).toString(),
                  event.value(QStringLiteral("level")).toString(QStringLiteral("info")));
    } else if (tag == QLatin1String("bye")) {
        emit daemonRequestedExit();
    }
}

void PlayerController::applySnapshot(const QJsonObject &obj) {
    QString failedReason;
    const QString statusStr = parsePlaybackStatus(obj.value(QStringLiteral("status")), &failedReason);
    const bool active =
        (statusStr == QLatin1String("Playing") || statusStr == QLatin1String("Loading") ||
         statusStr == QLatin1String("Seeking"));
    const bool paused = (statusStr == QLatin1String("Paused"));

    const QString newPath =
        obj.value(QStringLiteral("path")).isNull()
            ? QString()
            : obj.value(QStringLiteral("path")).toString();
    const bool trackChanged = (newPath != m_trackPath);

    m_status = statusStr;
    m_isPlaying = active;
    m_isPaused = paused;
    m_title = obj.value(QStringLiteral("title")).toString(QStringLiteral("未播放曲目"));
    m_artist = obj.value(QStringLiteral("artist")).toString(QStringLiteral("—"));
    m_album = obj.value(QStringLiteral("album")).toString();
    m_genre = obj.value(QStringLiteral("genre")).toString();
    m_year = obj.value(QStringLiteral("year")).toString();
    m_codec = obj.value(QStringLiteral("codec")).toString();
    m_trackPath = newPath;
    m_duration = obj.value(QStringLiteral("duration_secs")).toDouble(0.0);

    const double snapPos = obj.value(QStringLiteral("position_secs")).toDouble(0.0);
    if (!m_userSeeking && (!m_seekHoldTimer.isValid() || m_seekHoldTimer.elapsed() > 350)) {
        m_position = snapPos;
        m_positionAnchorSecs = snapPos;
        m_positionAnchorTimer.restart();
        emit positionChanged();
    }

    const double snapVol = obj.value(QStringLiteral("volume")).toDouble(m_volume);
    m_volume = qBound(0.0, snapVol, 1.0);
    if (m_volume > 0.001) {
        m_preMuteVolume = m_volume;
        m_muted = false;
    } else {
        m_muted = true;
    }

    m_repeatMode = obj.value(QStringLiteral("repeat")).toString(QStringLiteral("Sequential"));
    m_playingIndex = obj.value(QStringLiteral("playing_index")).isNull()
                         ? -1
                         : obj.value(QStringLiteral("playing_index")).toInt(-1);
    m_lyricsOffsetMs = obj.value(QStringLiteral("lyrics_offset_ms")).toInteger(0);
    m_activePlaylistId = obj.value(QStringLiteral("active_playlist")).isNull()
                             ? -1
                             : obj.value(QStringLiteral("active_playlist")).toInteger(-1);
    m_playlistsModel.setActivePlaylistId(m_activePlaylistId);

    const QString newCoverPath =
        obj.value(QStringLiteral("cover_path")).isNull()
            ? QString()
            : obj.value(QStringLiteral("cover_path")).toString();
    updateCoverUrl(newCoverPath);

    if (trackChanged) {
        m_queueModel.setPlayingPath(m_trackPath);
        m_selectedPlaylistSongsModel.setPlayingPath(m_trackPath);
        loadLyricsForTrack(m_trackPath);
    }

    if (!failedReason.isEmpty()) {
        showToast(failedReason, QStringLiteral("error"));
    }

    syncLyricsProgress();
    emit stateChanged();
}

void PlayerController::updateCoverUrl(const QString &coverPath) {
    if (coverPath == m_coverPath) {
        return;
    }
    m_coverPath = coverPath;
    if (coverPath.isEmpty()) {
        m_coverUrl = QUrl();
    } else {
        ++m_coverRev;
        QUrl u = QUrl::fromLocalFile(coverPath);
        u.setQuery(QStringLiteral("rev=%1").arg(m_coverRev));
        m_coverUrl = u;
    }
    m_theme.updateCoverAccent(coverPath);
}

void PlayerController::loadLyricsForTrack(const QString &path) {
    if (path.isEmpty()) {
        m_lyricTrack = LyricTrack{};
        m_currentLyricIndex = -1;
        m_lyricsModel.setTrack(m_lyricTrack);
        emit lyricsChanged();
        emit lyricsIndexChanged();
        return;
    }
    bool found = false;
    m_lyricTrack = LyricsParser::loadForAudio(path, &found);
    m_currentLyricIndex = -1;
    m_lyricsModel.setTrack(m_lyricTrack);
    emit lyricsChanged();
    syncLyricsProgress();
}

void PlayerController::syncLyricsProgress() {
    if (m_lyricTrack.lines.isEmpty()) {
        return;
    }
    const double adjusted =
        LyricsParser::adjustedPosition(m_lyricTrack, m_position, m_lyricsOffsetMs);
    const int idx = LyricsParser::activeLineIndex(m_lyricTrack, adjusted);
    m_lyricsModel.updateProgress(adjusted, idx, m_theme.accent().name(),
                                 m_theme.textSecondary().name());
    if (idx != m_currentLyricIndex) {
        m_currentLyricIndex = idx;
        emit lyricsIndexChanged();
    }
}

void PlayerController::onInterpolateTick() {
    if (!m_isPlaying || m_userSeeking) {
        return;
    }
    if (m_positionAnchorTimer.isValid()) {
        const double nextPos =
            m_positionAnchorSecs + static_cast<double>(m_positionAnchorTimer.elapsed()) / 1000.0;
        const double clamped = (m_duration > 0.0) ? qMin(nextPos, m_duration) : nextPos;
        if (qAbs(clamped - m_position) >= 0.04) {
            m_position = clamped;
            emit positionChanged();
            syncLyricsProgress();
        }
    }
}

void PlayerController::syncSelectedPlaylistSongs() {
    for (const auto &pl : m_playlists) {
        if (pl.id == m_selectedPlaylistId) {
            m_selectedPlaylistSongsModel.setSongs(pl.songs);
            return;
        }
    }
    m_selectedPlaylistSongsModel.setSongs({});
}

QString PlayerController::activePlaylistName() const {
    for (const auto &pl : m_playlists) {
        if (pl.id == m_activePlaylistId) {
            return pl.name;
        }
    }
    return {};
}

QString PlayerController::selectedPlaylistName() const {
    for (const auto &pl : m_playlists) {
        if (pl.id == m_selectedPlaylistId) {
            return pl.name;
        }
    }
    return {};
}

void PlayerController::sendTag(const QString &tag) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), tag);
    m_ipc.sendRequest(req);
}

void PlayerController::togglePlayPause() {
    sendTag(QStringLiteral("toggle"));
}

void PlayerController::play() {
    sendTag(QStringLiteral("resume"));
}

void PlayerController::pause() {
    sendTag(QStringLiteral("pause"));
}

void PlayerController::stop() {
    sendTag(QStringLiteral("stop"));
}

void PlayerController::next() {
    sendTag(QStringLiteral("next"));
}

void PlayerController::prev() {
    sendTag(QStringLiteral("prev"));
}

void PlayerController::seekTo(double targetSecs) {
    const double clamped = (m_duration > 0.0) ? qBound(0.0, targetSecs, m_duration) : qMax(0.0, targetSecs);
    const double delta = clamped - m_position;
    m_position = clamped;
    m_positionAnchorSecs = clamped;
    m_positionAnchorTimer.restart();
    m_seekHoldTimer.restart();
    emit positionChanged();
    syncLyricsProgress();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("seek_relative"));
    req.insert(QStringLiteral("secs"), delta);
    m_ipc.sendRequest(req);
}

void PlayerController::seekRelative(double deltaSecs) {
    seekTo(m_position + deltaSecs);
}

void PlayerController::setSeekingPreview(bool active, double previewSecs) {
    m_userSeeking = active;
    if (active) {
        m_position = qBound(0.0, previewSecs, qMax(0.0, m_duration));
        emit positionChanged();
        syncLyricsProgress();
    }
}

void PlayerController::setVolume(double volume) {
    const double clamped = qBound(0.0, volume, 1.0);
    m_volume = clamped;
    if (clamped > 0.001) {
        m_preMuteVolume = clamped;
        m_muted = false;
    } else {
        m_muted = true;
    }
    emit stateChanged();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_volume"));
    req.insert(QStringLiteral("volume"), clamped);
    m_ipc.sendRequest(req);
}

void PlayerController::toggleMute() {
    if (m_muted || m_volume <= 0.001) {
        setVolume(m_preMuteVolume > 0.05 ? m_preMuteVolume : 0.8);
    } else {
        m_preMuteVolume = m_volume;
        setVolume(0.0);
    }
}

void PlayerController::cycleRepeatMode() {
    QString nextMode = QStringLiteral("Sequential");
    if (m_repeatMode == QLatin1String("Sequential")) {
        nextMode = QStringLiteral("Shuffle");
    } else if (m_repeatMode == QLatin1String("Shuffle")) {
        nextMode = QStringLiteral("SingleTrack");
    }
    setRepeatMode(nextMode);
}

void PlayerController::setRepeatMode(const QString &mode) {
    m_repeatMode = mode;
    emit stateChanged();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_repeat"));
    req.insert(QStringLiteral("mode"), mode);
    m_ipc.sendRequest(req);
}

void PlayerController::playFile(const QString &path) {
    if (path.isEmpty()) {
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("play"));
    req.insert(QStringLiteral("path"), path);
    m_ipc.sendRequest(req);
}

void PlayerController::playUrl(const QUrl &url) {
    if (url.isLocalFile()) {
        playFile(url.toLocalFile());
    }
}

void PlayerController::enqueueFile(const QString &path) {
    if (path.isEmpty()) {
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("queue_push"));
    req.insert(QStringLiteral("path"), path);
    m_ipc.sendRequest(req);
}

void PlayerController::enqueueUrl(const QUrl &url) {
    if (url.isLocalFile()) {
        enqueueFile(url.toLocalFile());
    }
}

void PlayerController::removeFromQueue(const QString &path) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("queue_remove"));
    req.insert(QStringLiteral("path"), path);
    m_ipc.sendRequest(req);
}

void PlayerController::handleDroppedUrls(const QList<QUrl> &urls) {
    bool playedFirst = false;
    int addedDirs = 0;
    int queuedFiles = 0;

    for (const QUrl &url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QString local = url.toLocalFile();
        const QFileInfo info(local);
        if (info.isDir()) {
            addLibraryPath(local);
            ++addedDirs;
        } else if (info.isFile() && isAudioExtension(local)) {
            if (!playedFirst) {
                playFile(local);
                playedFirst = true;
            } else {
                enqueueFile(local);
                ++queuedFiles;
            }
        }
    }

    if (addedDirs > 0) {
        showToast(QStringLiteral("已将 %1 个目录加入曲库并开始扫描").arg(addedDirs));
    } else if (queuedFiles > 0) {
        showToast(QStringLiteral("已开始播放并将另外 %1 首加入队列").arg(queuedFiles));
    }
}

void PlayerController::setQueueFilter(const QString &filter) {
    if (m_queueFilter == filter) {
        return;
    }
    m_queueFilter = filter;
    m_queueModel.setFilter(filter);
    emit queueFilterChanged();
}

void PlayerController::requestLibraryArtists() {
    sendTag(QStringLiteral("library_artists"));
}

void PlayerController::selectArtist(const QString &artist) {
    m_selectedArtist = artist;
    m_selectedAlbum.clear();
    m_libraryTracksModel.setTracks({});
    emit librarySelectionChanged();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("library_albums"));
    req.insert(QStringLiteral("artist"), artist);
    m_ipc.sendRequest(req);
}

void PlayerController::selectAlbum(const QString &artist, const QString &album) {
    m_selectedArtist = artist;
    m_selectedAlbum = album;
    emit librarySelectionChanged();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("library_tracks"));
    req.insert(QStringLiteral("artist"), artist);
    req.insert(QStringLiteral("album"), album);
    m_ipc.sendRequest(req);
}

void PlayerController::searchLibrary(const QString &query) {
    m_librarySearchQuery = query.trimmed();
    if (m_librarySearchQuery.isEmpty()) {
        m_searchResultsModel.setTracks({});
        emit searchResultsChanged();
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("search_library"));
    req.insert(QStringLiteral("query"), m_librarySearchQuery);
    m_ipc.sendRequest(req);
    emit searchResultsChanged();
}

void PlayerController::clearLibrarySearch() {
    m_librarySearchQuery.clear();
    m_searchResultsModel.setTracks({});
    emit searchResultsChanged();
}

void PlayerController::addLibraryPath(const QString &path) {
    if (path.isEmpty()) {
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("add_library_path"));
    req.insert(QStringLiteral("path"), path);
    m_ipc.sendRequest(req);
}

void PlayerController::addLibraryUrl(const QUrl &url) {
    if (url.isLocalFile()) {
        addLibraryPath(url.toLocalFile());
    }
}

void PlayerController::removeLibraryPath(const QString &path) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("remove_library_path"));
    req.insert(QStringLiteral("root"), path);
    m_ipc.sendRequest(req);
}

void PlayerController::indexLibrary() {
    sendTag(QStringLiteral("index_library"));
}

void PlayerController::cancelScan() {
    sendTag(QStringLiteral("cancel_scan"));
}

void PlayerController::selectPlaylist(qint64 id) {
    if (m_selectedPlaylistId == id) {
        return;
    }
    m_selectedPlaylistId = id;
    syncSelectedPlaylistSongs();
    emit selectedPlaylistChanged();
}

void PlayerController::createPlaylist(const QString &name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_create"));
    req.insert(QStringLiteral("name"), trimmed);
    m_ipc.sendRequest(req);
}

void PlayerController::deletePlaylist(qint64 id) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_delete"));
    req.insert(QStringLiteral("id"), id);
    m_ipc.sendRequest(req);
}

void PlayerController::addSongToPlaylist(qint64 id, const QString &path) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_add_song"));
    req.insert(QStringLiteral("id"), id);
    req.insert(QStringLiteral("path"), path);
    m_ipc.sendRequest(req);
    showToast(QStringLiteral("已添加到歌单"));
}

void PlayerController::addUrlToPlaylist(qint64 id, const QUrl &url) {
    if (url.isLocalFile()) {
        addSongToPlaylist(id, url.toLocalFile());
    }
}

void PlayerController::removeSongFromPlaylist(qint64 id, int index) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_remove_song"));
    req.insert(QStringLiteral("id"), id);
    req.insert(QStringLiteral("index"), index);
    m_ipc.sendRequest(req);
}

void PlayerController::playPlaylist(qint64 id) {
    setActivePlaylist(id);
    for (const auto &pl : m_playlists) {
        if (pl.id == id) {
            if (!pl.songs.isEmpty()) {
                playFile(pl.songs.first());
            } else {
                showToast(QStringLiteral("该歌单暂无歌曲"), QStringLiteral("warn"));
            }
            return;
        }
    }
    m_pendingPlaylistPlayId = id;
}

void PlayerController::setActivePlaylist(qint64 id) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_active_playlist"));
    if (id < 0) {
        req.insert(QStringLiteral("id"), QJsonValue(QJsonValue::Null));
    } else {
        req.insert(QStringLiteral("id"), id);
    }
    m_ipc.sendRequest(req);
}

void PlayerController::importM3uUrl(const QUrl &url) {
    if (!url.isLocalFile()) {
        return;
    }
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_import"));
    req.insert(QStringLiteral("path"), url.toLocalFile());
    m_ipc.sendRequest(req);
}

void PlayerController::exportM3u(qint64 id) {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("playlist_export"));
    if (id < 0) {
        req.insert(QStringLiteral("id"), QJsonValue(QJsonValue::Null));
    } else {
        req.insert(QStringLiteral("id"), id);
    }
    m_ipc.sendRequest(req);
}

void PlayerController::adjustLyricsOffset(int deltaMs) {
    const qint64 nextOffset = m_lyricsOffsetMs + deltaMs;
    m_lyricsOffsetMs = nextOffset;
    emit stateChanged();
    syncLyricsProgress();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_lyrics_offset"));
    req.insert(QStringLiteral("ms"), nextOffset);
    m_ipc.sendRequest(req);
}

void PlayerController::resetLyricsOffset() {
    m_lyricsOffsetMs = 0;
    emit stateChanged();
    syncLyricsProgress();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_lyrics_offset"));
    req.insert(QStringLiteral("ms"), 0);
    m_ipc.sendRequest(req);
}

void PlayerController::seekToLyricLine(int index) {
    const double ts = m_lyricsModel.timestampAt(index);
    if (ts < 0.0) {
        return;
    }
    const double target =
        qMax(0.0, ts - static_cast<double>(m_lyricTrack.globalOffsetMs + m_lyricsOffsetMs) / 1000.0);
    seekTo(target);
}

void PlayerController::setTheme(const QString &themeId) {
    m_config.guiTheme = themeId;
    m_config.clamp();
    m_theme.setTheme(m_config.guiTheme);
    ConfigStore::save(m_config);
    emit configChanged();
}

void PlayerController::setAmbientBackdrop(bool enabled) {
    m_config.ambientBackdrop = enabled;
    m_theme.setAmbientBackdrop(enabled);
    ConfigStore::save(m_config);
    emit configChanged();
}

void PlayerController::setVisualizerParams(int numBars, double smoothing) {
    m_config.numBars = numBars;
    m_config.smoothing = smoothing;
    m_config.clamp();
    ConfigStore::save(m_config);
    emit configChanged();

    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("set_fft_params"));
    req.insert(QStringLiteral("num_bars"), m_config.numBars);
    req.insert(QStringLiteral("smoothing"), m_config.smoothing);
    m_ipc.sendRequest(req);
}

void PlayerController::setSeekStepSecs(int secs) {
    m_config.seekStepSmallSecs = secs;
    m_config.clamp();
    ConfigStore::save(m_config);
    emit configChanged();
}

void PlayerController::setDefaultVolume(double vol) {
    m_config.defaultVolume = vol;
    m_config.clamp();
    ConfigStore::save(m_config);
    emit configChanged();
}

void PlayerController::disconnectOnly() {
    m_ipc.disconnectCleanly();
}

void PlayerController::shutdownDaemon() {
    QJsonObject req;
    req.insert(QStringLiteral("t"), QStringLiteral("shutdown"));
    m_ipc.sendRequest(req);
    m_ipc.disconnectCleanly();
    emit daemonRequestedExit();
}

void PlayerController::showToast(const QString &message, const QString &level) {
    m_toastMessage = message;
    m_toastLevel = level;
    emit toastChanged();
    m_toastTimer.start();
}

QString PlayerController::formatTime(double secs) const {
    return formatDurationMMSS(secs);
}
