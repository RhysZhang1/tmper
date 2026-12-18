#include "lyrics_parser.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringDecoder>
#include <algorithm>
#include <cerrno>
#include <iconv.h>

namespace {

QString nonEmptyEnv(const char *name) {
    const QByteArray val = qgetenv(name);
    return val.isEmpty() ? QString() : QString::fromUtf8(val);
}

QString dataDir() {
    const QString overrideDir = nonEmptyEnv("TMPER_DATA_DIR");
    if (!overrideDir.isEmpty()) {
        return overrideDir;
    }
    const QString xdgData = nonEmptyEnv("XDG_DATA_HOME");
    if (!xdgData.isEmpty()) {
        return QDir(xdgData).filePath(QStringLiteral("tmper"));
    }
    return QDir::home().filePath(QStringLiteral(".local/share/tmper"));
}

bool iconvConvert(const QByteArray &bytes, const char *fromEncoding, QString *out) {
    iconv_t cd = iconv_open("UTF-8", fromEncoding);
    if (cd == reinterpret_cast<iconv_t>(-1)) {
        return false;
    }

    QByteArray src = bytes;
    char *inBuf = src.data();
    size_t inBytesLeft = static_cast<size_t>(src.size());

    QByteArray dst(bytes.size() * 4 + 16, '\0');
    char *outBuf = dst.data();
    size_t outBytesLeft = static_cast<size_t>(dst.size());

    const size_t rc = iconv(cd, &inBuf, &inBytesLeft, &outBuf, &outBytesLeft);
    iconv_close(cd);
    if (rc == static_cast<size_t>(-1) || inBytesLeft != 0) {
        return false;
    }
    const qsizetype written = dst.size() - static_cast<qsizetype>(outBytesLeft);
    *out = QString::fromUtf8(dst.constData(), written);
    return true;
}

QString decodeWithFallback(const QByteArray &bytes) {
    if (bytes.startsWith("\xEF\xBB\xBF")) {
        return QString::fromUtf8(bytes.constData() + 3, bytes.size() - 3);
    }
    if (bytes.startsWith("\xFF\xFE")) {
        QStringDecoder dec(QStringDecoder::Utf16LE);
        const QString s = dec.decode(bytes.mid(2));
        if (!dec.hasError()) {
            return s;
        }
    }
    if (bytes.startsWith("\xFE\xFF")) {
        QStringDecoder dec(QStringDecoder::Utf16BE);
        const QString s = dec.decode(bytes.mid(2));
        if (!dec.hasError()) {
            return s;
        }
    }

    {
        QStringDecoder utf8(QStringDecoder::Utf8);
        const QString decoded = utf8.decode(bytes);
        if (!utf8.hasError()) {
            return decoded;
        }
    }

    QString out;
    for (const char *enc : {"GB18030", "GBK", "SHIFT-JIS"}) {
        if (iconvConvert(bytes, enc, &out)) {
            return out;
        }
    }

    return QString::fromUtf8(bytes);
}

double parseStampSecs(const QString &minStr, const QString &secStr, const QString &fracStr) {
    const double min = minStr.toDouble();
    const double sec = secStr.toDouble();
    double millis = 0.0;
    if (!fracStr.isEmpty()) {
        double scale = 1.0;
        for (int i = fracStr.size(); i < 3; ++i) {
            scale *= 10.0;
        }
        millis = fracStr.toDouble() * scale;
    }
    return min * 60.0 + sec + millis / 1000.0;
}

} // namespace

QString LyricsParser::findLyricsFile(const QString &audioPath) {
    if (audioPath.isEmpty()) {
        return {};
    }
    const QFileInfo audioInfo(audioPath);
    const QString stem = audioInfo.completeBaseName();
    if (stem.isEmpty()) {
        return {};
    }

    const QString sidecar = QDir(audioInfo.absolutePath()).filePath(stem + QStringLiteral(".lrc"));
    if (QFileInfo::exists(sidecar)) {
        return sidecar;
    }

    const QString fallback =
        QDir(dataDir()).filePath(QStringLiteral("Lyrics/") + stem + QStringLiteral(".lrc"));
    if (QFileInfo::exists(fallback)) {
        return fallback;
    }
    return {};
}

LyricTrack LyricsParser::parseContent(const QString &content) {
    static const QRegularExpression tagRe(
        QStringLiteral(R"(\[(ti|ar|al|by|offset|length):(.+?)\])"));
    static const QRegularExpression timeRe(
        QStringLiteral(R"(\[(\d{1,3}):(\d{2})(?:\.(\d{1,3}))?\])"));
    static const QRegularExpression wordRe(
        QStringLiteral(R"(<(\d{1,3}):(\d{2})(?:\.(\d{1,3}))?>)"));

    LyricTrack track;
    const QStringList rawLines = content.split(QRegularExpression(QStringLiteral("\r?\n")));
    for (const QString &lineRaw : rawLines) {
        const QString line = lineRaw.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        auto tagIt = tagRe.globalMatch(line);
        while (tagIt.hasNext()) {
            const auto cap = tagIt.next();
            const QString key = cap.captured(1);
            const QString val = cap.captured(2);
            if (key == QLatin1String("ti")) {
                track.title = val;
            } else if (key == QLatin1String("ar")) {
                track.artist = val;
            } else if (key == QLatin1String("offset")) {
                track.globalOffsetMs = val.toLongLong();
            }
        }

        QVector<QPair<double, qsizetype>> stamps;
        auto timeIt = timeRe.globalMatch(line);
        while (timeIt.hasNext()) {
            const auto cap = timeIt.next();
            stamps.push_back({parseStampSecs(cap.captured(1), cap.captured(2), cap.captured(3)),
                              cap.capturedEnd()});
        }
        if (stamps.isEmpty()) {
            continue;
        }

        const QString rawText = line.mid(stamps.last().second).trimmed();
        struct RawWord {
            double stamp;
            qsizetype endPos;
        };
        QVector<RawWord> rawWords;
        auto wordIt = wordRe.globalMatch(rawText);
        while (wordIt.hasNext()) {
            const auto cap = wordIt.next();
            rawWords.push_back({parseStampSecs(cap.captured(1), cap.captured(2), cap.captured(3)),
                                cap.capturedEnd()});
        }

        QVector<qsizetype> wordStarts;
        auto startIt = wordRe.globalMatch(rawText);
        while (startIt.hasNext()) {
            wordStarts.push_back(startIt.next().capturedStart());
        }

        QString plainText = rawText;
        plainText.remove(wordRe);
        const double baseTime = stamps.first().first;

        for (const auto &stampPair : stamps) {
            LyricLine parsed;
            parsed.timestampSecs = stampPair.first;
            parsed.text = plainText;

            for (int i = 0; i < rawWords.size(); ++i) {
                const qsizetype textEnd =
                    (i + 1 < wordStarts.size()) ? wordStarts[i + 1] : rawText.size();
                const qsizetype textStart = rawWords[i].endPos;
                LyricWord word;
                word.text = rawText.mid(textStart, textEnd - textStart);
                word.timestampSecs = qMax(0.0, rawWords[i].stamp + stampPair.first - baseTime);
                parsed.words.push_back(std::move(word));
            }
            track.lines.push_back(std::move(parsed));
        }
    }

    std::stable_sort(track.lines.begin(), track.lines.end(),
                     [](const LyricLine &a, const LyricLine &b) {
                         return a.timestampSecs < b.timestampSecs;
                     });
    return track;
}

LyricTrack LyricsParser::loadFromFile(const QString &lrcPath, bool *ok) {
    QFile file(lrcPath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (ok) {
            *ok = false;
        }
        return {};
    }
    const QByteArray bytes = file.readAll();
    if (ok) {
        *ok = true;
    }
    return parseContent(decodeWithFallback(bytes));
}

LyricTrack LyricsParser::loadForAudio(const QString &audioPath, bool *found) {
    const QString lrcPath = findLyricsFile(audioPath);
    if (lrcPath.isEmpty()) {
        if (found) {
            *found = false;
        }
        return {};
    }
    bool ok = false;
    LyricTrack track = loadFromFile(lrcPath, &ok);
    if (found) {
        *found = ok;
    }
    return track;
}

double LyricsParser::adjustedPosition(const LyricTrack &track, double positionSecs,
                                      qint64 userOffsetMs) {
    return qMax(0.0, positionSecs + static_cast<double>(track.globalOffsetMs + userOffsetMs) / 1000.0);
}

int LyricsParser::activeLineIndex(const LyricTrack &track, double adjustedPosSecs) {
    if (track.lines.isEmpty()) {
        return -1;
    }
    int lo = 0;
    int hi = static_cast<int>(track.lines.size()) - 1;
    int result = 0;
    while (lo <= hi) {
        const int mid = lo + (hi - lo) / 2;
        if (track.lines[mid].timestampSecs <= adjustedPosSecs) {
            result = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return result;
}

QString LyricsParser::lineRichText(const LyricLine &line, double adjustedPosSecs,
                                     const QString &activeHex, const QString &inactiveHex) {
    if (line.words.isEmpty()) {
        return line.text.toHtmlEscaped();
    }
    QString html;
    for (const LyricWord &word : line.words) {
        const bool reached = adjustedPosSecs >= word.timestampSecs;
        const QString &color = reached ? activeHex : inactiveHex;
        html += QStringLiteral("<span style=\"color:%1;\">%2</span>")
                    .arg(color, word.text.toHtmlEscaped());
    }
    return html;
}
