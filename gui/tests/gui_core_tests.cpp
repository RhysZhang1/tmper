#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "config_store.h"
#include "ipc_client.h"
#include "lyrics_parser.h"
#include "player_controller.h"

class GuiCoreTests : public QObject {
    Q_OBJECT

private slots:
    void ipcRoundTripsPlainAndChunkedFrames() {
        QJsonObject small;
        small.insert(QStringLiteral("t"), QStringLiteral("toggle"));
        const QByteArray smallBytes = IpcClient::encodeFrame(small);
        QVERIFY(smallBytes.endsWith('\n'));

        IpcClient client;
        const auto smallRes = client.feedBytes(smallBytes);
        QVERIFY(smallRes.error.isEmpty());
        QCOMPARE(smallRes.events.size(), 1);
        QCOMPARE(smallRes.events.first().value(QStringLiteral("t")).toString(),
                 QStringLiteral("toggle"));

        // Large payload (> 1 MiB) exercises Protocol 2 chunking
        QJsonObject large;
        large.insert(QStringLiteral("t"), QStringLiteral("queue"));
        large.insert(QStringLiteral("rev"), 9);
        QJsonArray tracks;
        const QString longName(2048, QLatin1Char('a'));
        for (int i = 0; i < 650; ++i) {
            QJsonObject t;
            t.insert(QStringLiteral("path"), QStringLiteral("/music/%1_%2.flac").arg(i).arg(longName));
            t.insert(QStringLiteral("title"), QStringLiteral("Song %1").arg(i));
            t.insert(QStringLiteral("artist"), QStringLiteral("Artist"));
            t.insert(QStringLiteral("duration_secs"), 120.0);
            tracks.push_back(t);
        }
        large.insert(QStringLiteral("tracks"), tracks);

        const QByteArray chunked = IpcClient::encodeFrame(large);
        QVERIFY(chunked.size() > IpcClient::kMaxLineBytes);
        QVERIFY(chunked.contains("_tmper_chunk"));

        const qsizetype splitAt = chunked.size() / 2;
        const auto part1 = client.feedBytes(chunked.left(splitAt));
        QVERIFY(part1.error.isEmpty());
        QCOMPARE(part1.events.size(), 0);

        const auto part2 = client.feedBytes(chunked.mid(splitAt));
        QVERIFY(part2.error.isEmpty());
        QCOMPARE(part2.events.size(), 1);
        QCOMPARE(part2.events.first().value(QStringLiteral("t")).toString(),
                 QStringLiteral("queue"));
        QCOMPARE(part2.events.first().value(QStringLiteral("tracks")).toArray().size(), 650);
    }

    void lyricsParserSupportsEnhancedWordsAndOffset() {
        const QString lrc = QStringLiteral(
            "[ti:Test]\n[offset:500]\n[0:01][0:11]Intro <0:01.5>你好 <0:02.05>world");
        const LyricTrack track = LyricsParser::parseContent(lrc);
        QCOMPARE(track.title, QStringLiteral("Test"));
        QCOMPARE(track.globalOffsetMs, 500);
        QCOMPARE(track.lines.size(), 2);
        QCOMPARE(track.lines[0].text, QStringLiteral("Intro 你好 world"));
        QCOMPARE(track.lines[0].words.size(), 2);
        QCOMPARE(track.lines[0].words[0].text, QStringLiteral("你好 "));
        QCOMPARE(track.lines[1].words[0].timestampSecs, 11.5);

        const double adjusted = LyricsParser::adjustedPosition(track, 1.0, -200);
        QVERIFY(qAbs(adjusted - 1.3) < 0.001);
        QCOMPARE(LyricsParser::activeLineIndex(track, 1.5), 0);
        QCOMPARE(LyricsParser::activeLineIndex(track, 12.0), 1);
    }

    void configStorePreservesTuiSettings() {
        const QString existing = QStringLiteral(
            "# user comment\n"
            "[playback]\n"
            "default_volume = 0.7\n"
            "seek_step_small_secs = 5\n\n"
            "[visualizer]\n"
            "num_bars = 32\n"
            "frame_rate = 30\n"
            "smoothing = 0.35\n\n"
            "[ui]\n"
            "theme = \"nord\"\n"
            "show_cover_art = false\n"
            "cell_px = [10, 20]\n");

        GuiConfig cfg = ConfigStore::parseToml(existing);
        QVERIFY(qAbs(cfg.defaultVolume - 0.7) < 0.001);
        QCOMPARE(cfg.guiTheme, QStringLiteral("system"));

        cfg.numBars = 48;
        cfg.guiTheme = QStringLiteral("tokyo-night");
        cfg.ambientBackdrop = false;

        const QString updated = ConfigStore::updateToml(existing, cfg);
        QVERIFY(updated.contains(QStringLiteral("# user comment")));
        QVERIFY(updated.contains(QStringLiteral("frame_rate = 30")));
        QVERIFY(updated.contains(QStringLiteral("cell_px = [10, 20]")));
        QVERIFY(updated.contains(QStringLiteral("show_cover_art = false")));
        QVERIFY(updated.contains(QStringLiteral("num_bars = 48")));
        QVERIFY(updated.contains(QStringLiteral("theme = \"tokyo-night\"")));
        QVERIFY(updated.contains(QStringLiteral("ambient_backdrop = false")));

        const GuiConfig reparsed = ConfigStore::parseToml(updated);
        QCOMPARE(reparsed.numBars, 48);
        QCOMPARE(reparsed.guiTheme, QStringLiteral("tokyo-night"));
        QCOMPARE(reparsed.ambientBackdrop, false);
    }

    void playerControllerAppliesSnapshotsAndQueueFilters() {
        PlayerController ctrl;

        QJsonObject snap;
        snap.insert(QStringLiteral("t"), QStringLiteral("snapshot"));
        snap.insert(QStringLiteral("status"), QStringLiteral("Playing"));
        snap.insert(QStringLiteral("path"), QStringLiteral("/music/song_a.flac"));
        snap.insert(QStringLiteral("title"), QStringLiteral("Midnight City"));
        snap.insert(QStringLiteral("artist"), QStringLiteral("M83"));
        snap.insert(QStringLiteral("album"), QStringLiteral("Hurry Up"));
        snap.insert(QStringLiteral("codec"), QStringLiteral("FLAC"));
        snap.insert(QStringLiteral("duration_secs"), 243.0);
        snap.insert(QStringLiteral("position_secs"), 15.0);
        snap.insert(QStringLiteral("volume"), 0.65);
        snap.insert(QStringLiteral("repeat"), QStringLiteral("Shuffle"));
        snap.insert(QStringLiteral("playing_index"), 0);

        ctrl.applyEvent(snap);
        QVERIFY(ctrl.isPlaying());
        QCOMPARE(ctrl.title(), QStringLiteral("Midnight City"));
        QCOMPARE(ctrl.artist(), QStringLiteral("M83"));
        QCOMPARE(ctrl.repeatMode(), QStringLiteral("Shuffle"));
        QCOMPARE(ctrl.formatTime(243.0), QStringLiteral("04:03"));

        QJsonObject queue;
        queue.insert(QStringLiteral("t"), QStringLiteral("queue"));
        queue.insert(QStringLiteral("rev"), 1);
        QJsonArray tracks;
        QJsonObject t1;
        t1.insert(QStringLiteral("path"), QStringLiteral("/music/song_a.flac"));
        t1.insert(QStringLiteral("title"), QStringLiteral("Midnight City"));
        t1.insert(QStringLiteral("artist"), QStringLiteral("M83"));
        t1.insert(QStringLiteral("duration_secs"), 243.0);
        QJsonObject t2;
        t2.insert(QStringLiteral("path"), QStringLiteral("/music/song_b.flac"));
        t2.insert(QStringLiteral("title"), QStringLiteral("Starlight"));
        t2.insert(QStringLiteral("artist"), QStringLiteral("Muse"));
        t2.insert(QStringLiteral("duration_secs"), 240.0);
        tracks.push_back(t1);
        tracks.push_back(t2);
        queue.insert(QStringLiteral("tracks"), tracks);

        ctrl.applyEvent(queue);
        QCOMPARE(ctrl.queueModel()->totalCount(), 2);
        QCOMPARE(ctrl.queueModel()->filteredCount(), 2);

        ctrl.setQueueFilter(QStringLiteral("muse"));
        QCOMPARE(ctrl.queueModel()->totalCount(), 2);
        QCOMPARE(ctrl.queueModel()->filteredCount(), 1);
    }
};

QTEST_MAIN(GuiCoreTests)
#include "gui_core_tests.moc"
