#pragma once

#include <QAbstractListModel>
#include <QColor>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVector>

#include "config_store.h"
#include "ipc_client.h"
#include "lyrics_parser.h"
#include "theme_manager.h"

struct QueueTrackItem {
    QString path;
    QString title;
    QString artist;
    double durationSecs = 0.0;
};

class QueueListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countsChanged)
    Q_PROPERTY(int filteredCount READ filteredCount NOTIFY countsChanged)
    Q_PROPERTY(double totalDurationSecs READ totalDurationSecs NOTIFY countsChanged)

public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        TitleRole,
        ArtistRole,
        DurationRole,
        DurationTextRole,
        IsPlayingRole,
        OriginalIndexRole,
    };

    explicit QueueListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setTracks(QVector<QueueTrackItem> tracks);
    void setFilter(const QString &query);
    void setPlayingPath(const QString &path);

    int totalCount() const { return static_cast<int>(m_all.size()); }
    int filteredCount() const { return static_cast<int>(m_filteredIndices.size()); }
    double totalDurationSecs() const { return m_totalDurationSecs; }

signals:
    void countsChanged();

private:
    void rebuildFilter();

    QVector<QueueTrackItem> m_all;
    QVector<int> m_filteredIndices;
    QString m_filter;
    QString m_playingPath;
    double m_totalDurationSecs = 0.0;
};

struct TrackLineItem {
    QString path;
    QString title;
    QString artist;
};

class TrackLineListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        TitleRole,
        ArtistRole,
        DisplayTitleRole,
    };

    explicit TrackLineListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setTracks(QVector<TrackLineItem> tracks);
    int count() const { return static_cast<int>(m_tracks.size()); }

signals:
    void countChanged();

private:
    QVector<TrackLineItem> m_tracks;
};

struct PlaylistEntry {
    qint64 id = 0;
    QString name;
    QStringList songs;
};

class PlaylistListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        PlaylistIdRole = Qt::UserRole + 1,
        NameRole,
        SongCountRole,
        IsActiveRole,
    };

    explicit PlaylistListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setPlaylists(const QVector<PlaylistEntry> &playlists);
    void setActivePlaylistId(qint64 id);
    int count() const { return static_cast<int>(m_playlists.size()); }

signals:
    void countChanged();

private:
    QVector<PlaylistEntry> m_playlists;
    qint64 m_activeId = -1;
};

class PlaylistSongsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        IndexRole = Qt::UserRole + 1,
        PathRole,
        FileNameRole,
        DirectoryRole,
        IsPlayingRole,
    };

    explicit PlaylistSongsModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setSongs(const QStringList &songs);
    void setPlayingPath(const QString &path);
    int count() const { return static_cast<int>(m_songs.size()); }

signals:
    void countChanged();

private:
    QStringList m_songs;
    QString m_playingPath;
};

class LyricsListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        TimestampRole = Qt::UserRole + 1,
        TimeTextRole,
        PlainTextRole,
        RichTextRole,
        IsCurrentRole,
        HasWordsRole,
    };

    explicit LyricsListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setTrack(const LyricTrack &track);
    void updateProgress(double adjustedPosSecs, int activeIndex, const QString &activeHex,
                        const QString &inactiveHex);
    int count() const { return static_cast<int>(m_track.lines.size()); }
    double timestampAt(int row) const;

signals:
    void countChanged();

private:
    LyricTrack m_track;
    int m_activeIndex = -1;
    double m_adjustedPosSecs = 0.0;
    QString m_activeHex = QStringLiteral("#7aa2f7");
    QString m_inactiveHex = QStringLiteral("#a9b1d6");
};

class PlayerController : public QObject {
    Q_OBJECT

    Q_PROPERTY(ThemeManager *theme READ theme CONSTANT)
    Q_PROPERTY(QueueListModel *queueModel READ queueModel CONSTANT)
    Q_PROPERTY(TrackLineListModel *libraryTracksModel READ libraryTracksModel CONSTANT)
    Q_PROPERTY(TrackLineListModel *searchResultsModel READ searchResultsModel CONSTANT)
    Q_PROPERTY(PlaylistListModel *playlistsModel READ playlistsModel CONSTANT)
    Q_PROPERTY(PlaylistSongsModel *selectedPlaylistSongsModel READ selectedPlaylistSongsModel CONSTANT)
    Q_PROPERTY(LyricsListModel *lyricsModel READ lyricsModel CONSTANT)

    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)
    Q_PROPERTY(QString connectionReason READ connectionReason NOTIFY connectionChanged)
    Q_PROPERTY(quint32 daemonPid READ daemonPid NOTIFY connectionChanged)

    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(bool isStopped READ isStopped NOTIFY stateChanged)

    Q_PROPERTY(QString title READ title NOTIFY stateChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY stateChanged)
    Q_PROPERTY(QString album READ album NOTIFY stateChanged)
    Q_PROPERTY(QString genre READ genre NOTIFY stateChanged)
    Q_PROPERTY(QString year READ year NOTIFY stateChanged)
    Q_PROPERTY(QString codec READ codec NOTIFY stateChanged)
    Q_PROPERTY(QString trackPath READ trackPath NOTIFY stateChanged)
    Q_PROPERTY(QString coverPath READ coverPath NOTIFY stateChanged)
    Q_PROPERTY(QUrl coverUrl READ coverUrl NOTIFY stateChanged)

    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY stateChanged)
    Q_PROPERTY(double volume READ volume NOTIFY stateChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY stateChanged)
    Q_PROPERTY(QString repeatMode READ repeatMode NOTIFY stateChanged)
    Q_PROPERTY(qint64 activePlaylistId READ activePlaylistId NOTIFY stateChanged)
    Q_PROPERTY(QString activePlaylistName READ activePlaylistName NOTIFY playlistsChanged)
    Q_PROPERTY(int playingIndex READ playingIndex NOTIFY stateChanged)

    Q_PROPERTY(QVariantList visualizerBars READ visualizerBars NOTIFY visualizerChanged)

    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY lyricsChanged)
    Q_PROPERTY(int currentLyricIndex READ currentLyricIndex NOTIFY lyricsIndexChanged)
    Q_PROPERTY(qint64 lyricsOffsetMs READ lyricsOffsetMs NOTIFY stateChanged)

    Q_PROPERTY(QString queueFilter READ queueFilter WRITE setQueueFilter NOTIFY queueFilterChanged)
    Q_PROPERTY(QStringList libraryArtists READ libraryArtists NOTIFY libraryArtistsChanged)
    Q_PROPERTY(QStringList libraryAlbums READ libraryAlbums NOTIFY libraryAlbumsChanged)
    Q_PROPERTY(QString selectedArtist READ selectedArtist NOTIFY librarySelectionChanged)
    Q_PROPERTY(QString selectedAlbum READ selectedAlbum NOTIFY librarySelectionChanged)
    Q_PROPERTY(QString librarySearchQuery READ librarySearchQuery NOTIFY searchResultsChanged)
    Q_PROPERTY(QStringList libraryPaths READ libraryPaths NOTIFY libraryPathsChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanChanged)
    Q_PROPERTY(int scanScanned READ scanScanned NOTIFY scanChanged)
    Q_PROPERTY(int scanChangedCount READ scanChangedCount NOTIFY scanChanged)

    Q_PROPERTY(qint64 selectedPlaylistId READ selectedPlaylistId NOTIFY selectedPlaylistChanged)
    Q_PROPERTY(QString selectedPlaylistName READ selectedPlaylistName NOTIFY selectedPlaylistChanged)

    Q_PROPERTY(int visualizerNumBars READ visualizerNumBars NOTIFY configChanged)
    Q_PROPERTY(double visualizerSmoothing READ visualizerSmoothing NOTIFY configChanged)
    Q_PROPERTY(int seekStepSecs READ seekStepSecs NOTIFY configChanged)
    Q_PROPERTY(double defaultVolume READ defaultVolume NOTIFY configChanged)

    Q_PROPERTY(QString toastMessage READ toastMessage NOTIFY toastChanged)
    Q_PROPERTY(QString toastLevel READ toastLevel NOTIFY toastChanged)

public:
    explicit PlayerController(QObject *parent = nullptr);

    void setDaemonBinaryHint(const QString &path);
    void setStartupFile(const QString &path);
    void start();

    ThemeManager *theme() { return &m_theme; }
    QueueListModel *queueModel() { return &m_queueModel; }
    TrackLineListModel *libraryTracksModel() { return &m_libraryTracksModel; }
    TrackLineListModel *searchResultsModel() { return &m_searchResultsModel; }
    PlaylistListModel *playlistsModel() { return &m_playlistsModel; }
    PlaylistSongsModel *selectedPlaylistSongsModel() { return &m_selectedPlaylistSongsModel; }
    LyricsListModel *lyricsModel() { return &m_lyricsModel; }

    bool connected() const { return m_connected; }
    QString connectionReason() const { return m_connectionReason; }
    quint32 daemonPid() const { return m_daemonPid; }

    QString status() const { return m_status; }
    bool isPlaying() const { return m_isPlaying; }
    bool isPaused() const { return m_isPaused; }
    bool isStopped() const { return !m_isPlaying && !m_isPaused; }

    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString album() const { return m_album; }
    QString genre() const { return m_genre; }
    QString year() const { return m_year; }
    QString codec() const { return m_codec; }
    QString trackPath() const { return m_trackPath; }
    QString coverPath() const { return m_coverPath; }
    QUrl coverUrl() const { return m_coverUrl; }

    double position() const { return m_position; }
    double duration() const { return m_duration; }
    double volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    QString repeatMode() const { return m_repeatMode; }
    qint64 activePlaylistId() const { return m_activePlaylistId; }
    QString activePlaylistName() const;
    int playingIndex() const { return m_playingIndex; }

    QVariantList visualizerBars() const { return m_visualizerBars; }

    bool hasLyrics() const { return !m_lyricTrack.lines.isEmpty(); }
    int currentLyricIndex() const { return m_currentLyricIndex; }
    qint64 lyricsOffsetMs() const { return m_lyricsOffsetMs; }

    QString queueFilter() const { return m_queueFilter; }
    void setQueueFilter(const QString &filter);

    QStringList libraryArtists() const { return m_libraryArtists; }
    QStringList libraryAlbums() const { return m_libraryAlbums; }
    QString selectedArtist() const { return m_selectedArtist; }
    QString selectedAlbum() const { return m_selectedAlbum; }
    QString librarySearchQuery() const { return m_librarySearchQuery; }
    QStringList libraryPaths() const { return m_libraryPaths; }
    bool scanning() const { return m_scanning; }
    int scanScanned() const { return m_scanScanned; }
    int scanChangedCount() const { return m_scanChangedCount; }

    qint64 selectedPlaylistId() const { return m_selectedPlaylistId; }
    QString selectedPlaylistName() const;

    int visualizerNumBars() const { return m_config.numBars; }
    double visualizerSmoothing() const { return m_config.smoothing; }
    int seekStepSecs() const { return m_config.seekStepSmallSecs; }
    double defaultVolume() const { return m_config.defaultVolume; }

    QString toastMessage() const { return m_toastMessage; }
    QString toastLevel() const { return m_toastLevel; }

    // QML-invokable controls
    Q_INVOKABLE void togglePlayPause();
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void prev();
    Q_INVOKABLE void seekTo(double targetSecs);
    Q_INVOKABLE void seekRelative(double deltaSecs);
    Q_INVOKABLE void setSeekingPreview(bool active, double previewSecs);
    Q_INVOKABLE void setVolume(double volume);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void cycleRepeatMode();
    Q_INVOKABLE void setRepeatMode(const QString &mode);

    Q_INVOKABLE void playFile(const QString &path);
    Q_INVOKABLE void playUrl(const QUrl &url);
    Q_INVOKABLE void enqueueFile(const QString &path);
    Q_INVOKABLE void enqueueUrl(const QUrl &url);
    Q_INVOKABLE void removeFromQueue(const QString &path);
    Q_INVOKABLE void handleDroppedUrls(const QList<QUrl> &urls);

    Q_INVOKABLE void requestLibraryArtists();
    Q_INVOKABLE void selectArtist(const QString &artist);
    Q_INVOKABLE void selectAlbum(const QString &artist, const QString &album);
    Q_INVOKABLE void searchLibrary(const QString &query);
    Q_INVOKABLE void clearLibrarySearch();
    Q_INVOKABLE void addLibraryPath(const QString &path);
    Q_INVOKABLE void addLibraryUrl(const QUrl &url);
    Q_INVOKABLE void removeLibraryPath(const QString &path);
    Q_INVOKABLE void indexLibrary();
    Q_INVOKABLE void cancelScan();

    Q_INVOKABLE void selectPlaylist(qint64 id);
    Q_INVOKABLE void createPlaylist(const QString &name);
    Q_INVOKABLE void deletePlaylist(qint64 id);
    Q_INVOKABLE void addSongToPlaylist(qint64 id, const QString &path);
    Q_INVOKABLE void addUrlToPlaylist(qint64 id, const QUrl &url);
    Q_INVOKABLE void removeSongFromPlaylist(qint64 id, int index);
    Q_INVOKABLE void playPlaylist(qint64 id);
    Q_INVOKABLE void setActivePlaylist(qint64 id);
    Q_INVOKABLE void importM3uUrl(const QUrl &url);
    Q_INVOKABLE void exportM3u(qint64 id);

    Q_INVOKABLE void adjustLyricsOffset(int deltaMs);
    Q_INVOKABLE void resetLyricsOffset();
    Q_INVOKABLE void seekToLyricLine(int index);

    Q_INVOKABLE void setTheme(const QString &themeId);
    Q_INVOKABLE void setAmbientBackdrop(bool enabled);
    Q_INVOKABLE void setVisualizerParams(int numBars, double smoothing);
    Q_INVOKABLE void setSeekStepSecs(int secs);
    Q_INVOKABLE void setDefaultVolume(double vol);

    Q_INVOKABLE void disconnectOnly();
    Q_INVOKABLE void shutdownDaemon();
    Q_INVOKABLE void showToast(const QString &message, const QString &level = QStringLiteral("info"));
    Q_INVOKABLE QString formatTime(double secs) const;

    // Exposed for unit testing snapshot/event handling without a live daemon
    void applyEvent(const QJsonObject &event);

signals:
    void connectionChanged();
    void stateChanged();
    void positionChanged();
    void visualizerChanged();
    void lyricsChanged();
    void lyricsIndexChanged();
    void queueFilterChanged();
    void libraryArtistsChanged();
    void libraryAlbumsChanged();
    void librarySelectionChanged();
    void searchResultsChanged();
    void libraryPathsChanged();
    void scanChanged();
    void playlistsChanged();
    void selectedPlaylistChanged();
    void configChanged();
    void toastChanged();
    void daemonRequestedExit();

private slots:
    void onConnectedChanged(bool connected, const QString &reason);
    void onHandshakeComplete(quint32 pid);
    void onEventReceived(const QJsonObject &event);
    void onInterpolateTick();

private:
    void sendTag(const QString &tag);
    void applySnapshot(const QJsonObject &obj);
    void loadLyricsForTrack(const QString &path);
    void syncLyricsProgress();
    void syncSelectedPlaylistSongs();
    void updateCoverUrl(const QString &coverPath);

    IpcClient m_ipc;
    GuiConfig m_config;
    ThemeManager m_theme;

    QueueListModel m_queueModel;
    TrackLineListModel m_libraryTracksModel;
    TrackLineListModel m_searchResultsModel;
    PlaylistListModel m_playlistsModel;
    PlaylistSongsModel m_selectedPlaylistSongsModel;
    LyricsListModel m_lyricsModel;

    bool m_connected = false;
    QString m_connectionReason;
    quint32 m_daemonPid = 0;
    QString m_startupFile;
    bool m_startupFileSent = false;

    QString m_status = QStringLiteral("Stopped");
    bool m_isPlaying = false;
    bool m_isPaused = false;
    QString m_title = QStringLiteral("未播放曲目");
    QString m_artist = QStringLiteral("tmper");
    QString m_album;
    QString m_genre;
    QString m_year;
    QString m_codec;
    QString m_trackPath;
    QString m_coverPath;
    QUrl m_coverUrl;
    quint64 m_coverRev = 0;

    double m_position = 0.0;
    double m_duration = 0.0;
    double m_volume = 0.8;
    double m_preMuteVolume = 0.8;
    bool m_muted = false;
    QString m_repeatMode = QStringLiteral("Sequential");
    qint64 m_activePlaylistId = -1;
    int m_playingIndex = -1;
    qint64 m_lyricsOffsetMs = 0;

    bool m_userSeeking = false;
    QElapsedTimer m_seekHoldTimer;
    QElapsedTimer m_positionAnchorTimer;
    double m_positionAnchorSecs = 0.0;
    QTimer m_interpolateTimer;

    QVariantList m_visualizerBars;

    LyricTrack m_lyricTrack;
    int m_currentLyricIndex = -1;

    QString m_queueFilter;
    QStringList m_libraryArtists;
    QStringList m_libraryAlbums;
    QString m_selectedArtist;
    QString m_selectedAlbum;
    QString m_librarySearchQuery;
    QStringList m_libraryPaths;
    bool m_scanning = false;
    int m_scanScanned = 0;
    int m_scanChangedCount = 0;

    QVector<PlaylistEntry> m_playlists;
    qint64 m_selectedPlaylistId = -1;
    qint64 m_pendingPlaylistPlayId = -1;

    QString m_toastMessage;
    QString m_toastLevel = QStringLiteral("info");
    QTimer m_toastTimer;
};
