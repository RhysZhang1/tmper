#pragma once

#include <QString>
#include <QVector>

struct LyricWord {
    double timestampSecs = 0.0;
    QString text;
};

struct LyricLine {
    double timestampSecs = 0.0;
    QString text;
    QVector<LyricWord> words;
};

struct LyricTrack {
    QString title;
    QString artist;
    qint64 globalOffsetMs = 0;
    QVector<LyricLine> lines;
};

class LyricsParser {
public:
    static QString findLyricsFile(const QString &audioPath);
    static LyricTrack parseContent(const QString &content);
    static LyricTrack loadFromFile(const QString &lrcPath, bool *ok = nullptr);
    static LyricTrack loadForAudio(const QString &audioPath, bool *found = nullptr);

    static double adjustedPosition(const LyricTrack &track, double positionSecs,
                                   qint64 userOffsetMs);
    static int activeLineIndex(const LyricTrack &track, double adjustedPosSecs);
    static QString lineRichText(const LyricLine &line, double adjustedPosSecs,
                                const QString &activeHex, const QString &inactiveHex);
};
