#include "config_store.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringList>
#include <algorithm>

namespace {

QString nonEmptyEnv(const char *name) {
    const QByteArray val = qgetenv(name);
    return val.isEmpty() ? QString() : QString::fromUtf8(val);
}

QString stripInlineComment(const QString &raw) {
    bool inQuotes = false;
    QString out;
    for (int i = 0; i < raw.size(); ++i) {
        const QChar c = raw.at(i);
        if (c == QLatin1Char('"') && (i == 0 || raw.at(i - 1) != QLatin1Char('\\'))) {
            inQuotes = !inQuotes;
        } else if (c == QLatin1Char('#') && !inQuotes) {
            break;
        }
        out.append(c);
    }
    return out.trimmed();
}

QString unquoteString(const QString &val) {
    QString t = val.trimmed();
    if (t.size() >= 2 && t.startsWith(QLatin1Char('"')) && t.endsWith(QLatin1Char('"'))) {
        return t.mid(1, t.size() - 2);
    }
    return t;
}

QString formatFloat2(double v) {
    return QString::number(qRound(v * 100.0) / 100.0, 'g', 4);
}

struct TomlEntry {
    QString section;
    QString key;
    QString value;
};

void upsertTomlKey(QStringList &lines, const QString &section, const QString &key,
                   const QString &formattedValue) {
    static const QRegularExpression secRe(QStringLiteral(R"(^\s*\[([^\[\]]+)\]\s*(?:#.*)?$)"));
    const QRegularExpression keyRe(
        QStringLiteral(R"(^\s*%1\s*=.*$)").arg(QRegularExpression::escape(key)));

    int sectionStart = -1;
    int sectionEnd = lines.size();
    for (int i = 0; i < lines.size(); ++i) {
        const auto m = secRe.match(lines.at(i));
        if (m.hasMatch()) {
            const QString secName = m.captured(1).trimmed();
            if (sectionStart >= 0) {
                sectionEnd = i;
                break;
            }
            if (secName == section) {
                sectionStart = i;
            }
        }
    }

    const QString replacementLine = QStringLiteral("%1 = %2").arg(key, formattedValue);
    if (sectionStart >= 0) {
        for (int i = sectionStart + 1; i < sectionEnd; ++i) {
            if (keyRe.match(lines.at(i)).hasMatch()) {
                lines[i] = replacementLine;
                return;
            }
        }
        int insertAt = sectionEnd;
        while (insertAt > sectionStart + 1 && lines.at(insertAt - 1).trimmed().isEmpty()) {
            --insertAt;
        }
        lines.insert(insertAt, replacementLine);
        return;
    }

    if (!lines.isEmpty() && !lines.last().trimmed().isEmpty()) {
        lines.append(QString());
    }
    lines.append(QStringLiteral("[%1]").arg(section));
    lines.append(replacementLine);
}

} // namespace

void GuiConfig::clamp() {
    defaultVolume = std::clamp(defaultVolume, 0.0, 1.0);
    seekStepSmallSecs = std::clamp(seekStepSmallSecs, 1, 120);
    numBars = std::clamp(numBars, 8, 128);
    smoothing = std::clamp(smoothing, 0.05, 0.95);
    if (guiTheme.trimmed().isEmpty()) {
        guiTheme = QStringLiteral("system");
    }
}

QString ConfigStore::resolveConfigDir() {
    const QString overrideDir = nonEmptyEnv("TMPER_CONFIG_DIR");
    if (!overrideDir.isEmpty()) {
        return overrideDir;
    }
    const QString xdgConfig = nonEmptyEnv("XDG_CONFIG_HOME");
    if (!xdgConfig.isEmpty()) {
        return QDir(xdgConfig).filePath(QStringLiteral("tmper"));
    }
    return QDir::home().filePath(QStringLiteral(".config/tmper"));
}

QString ConfigStore::resolveConfigPath() {
    return QDir(resolveConfigDir()).filePath(QStringLiteral("config.toml"));
}

GuiConfig ConfigStore::parseToml(const QString &tomlText) {
    GuiConfig cfg;
    static const QRegularExpression secRe(QStringLiteral(R"(^\s*\[([^\[\]]+)\]\s*(?:#.*)?$)"));

    QString section;
    const QStringList lines = tomlText.split(QRegularExpression(QStringLiteral("\r?\n")));
    for (const QString &rawLine : lines) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const auto secMatch = secRe.match(trimmed);
        if (secMatch.hasMatch()) {
            section = secMatch.captured(1).trimmed();
            continue;
        }
        const qsizetype eq = trimmed.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = trimmed.left(eq).trimmed();
        const QString val = stripInlineComment(trimmed.mid(eq + 1));

        bool ok = false;
        if (section == QLatin1String("playback")) {
            if (key == QLatin1String("default_volume")) {
                const double parsed = val.toDouble(&ok);
                if (ok) {
                    cfg.defaultVolume = parsed;
                }
            } else if (key == QLatin1String("seek_step_small_secs")) {
                const int parsed = val.toInt(&ok);
                if (ok) {
                    cfg.seekStepSmallSecs = parsed;
                }
            }
        } else if (section == QLatin1String("visualizer")) {
            if (key == QLatin1String("num_bars")) {
                const int parsed = val.toInt(&ok);
                if (ok) {
                    cfg.numBars = parsed;
                }
            } else if (key == QLatin1String("smoothing")) {
                const double parsed = val.toDouble(&ok);
                if (ok) {
                    cfg.smoothing = parsed;
                }
            }
        } else if (section == QLatin1String("gui")) {
            if (key == QLatin1String("theme")) {
                const QString parsed = unquoteString(val);
                if (!parsed.isEmpty()) {
                    cfg.guiTheme = parsed;
                }
            } else if (key == QLatin1String("ambient_backdrop")) {
                if (val == QLatin1String("true")) {
                    cfg.ambientBackdrop = true;
                } else if (val == QLatin1String("false")) {
                    cfg.ambientBackdrop = false;
                }
            }
        }
    }

    cfg.clamp();
    return cfg;
}

QString ConfigStore::updateToml(const QString &existingToml, const GuiConfig &rawConfig) {
    GuiConfig cfg = rawConfig;
    cfg.clamp();

    QStringList lines = existingToml.isEmpty()
                            ? QStringList{QStringLiteral("[playback]"),
                                          QStringLiteral("default_volume = 0.8"),
                                          QStringLiteral("seek_step_small_secs = 5"),
                                          QString(),
                                          QStringLiteral("[visualizer]"),
                                          QStringLiteral("num_bars = 32"),
                                          QStringLiteral("frame_rate = 30"),
                                          QStringLiteral("smoothing = 0.35"),
                                          QString(),
                                          QStringLiteral("[ui]"),
                                          QStringLiteral("theme = \"tokyo-night\""),
                                          QStringLiteral("show_cover_art = true")}
                            : existingToml.split(QRegularExpression(QStringLiteral("\r?\n")));

    upsertTomlKey(lines, QStringLiteral("playback"), QStringLiteral("default_volume"),
                  formatFloat2(cfg.defaultVolume));
    upsertTomlKey(lines, QStringLiteral("playback"), QStringLiteral("seek_step_small_secs"),
                  QString::number(cfg.seekStepSmallSecs));
    upsertTomlKey(lines, QStringLiteral("visualizer"), QStringLiteral("num_bars"),
                  QString::number(cfg.numBars));
    upsertTomlKey(lines, QStringLiteral("visualizer"), QStringLiteral("smoothing"),
                  formatFloat2(cfg.smoothing));
    upsertTomlKey(lines, QStringLiteral("gui"), QStringLiteral("theme"),
                  QStringLiteral("\"%1\"").arg(cfg.guiTheme));
    upsertTomlKey(lines, QStringLiteral("gui"), QStringLiteral("ambient_backdrop"),
                  cfg.ambientBackdrop ? QStringLiteral("true") : QStringLiteral("false"));

    QString joined = lines.join(QLatin1Char('\n'));
    if (!joined.endsWith(QLatin1Char('\n'))) {
        joined.append(QLatin1Char('\n'));
    }
    return joined;
}

GuiConfig ConfigStore::loadOrDefault(const QString &overridePath) {
    const QString path = overridePath.isEmpty() ? resolveConfigPath() : overridePath;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        GuiConfig cfg;
        cfg.clamp();
        return cfg;
    }
    return parseToml(QString::fromUtf8(file.readAll()));
}

bool ConfigStore::save(const GuiConfig &config, const QString &overridePath) {
    const QString path = overridePath.isEmpty() ? resolveConfigPath() : overridePath;
    const QFileInfo info(path);
    QDir().mkpath(info.absolutePath());

    QString existing;
    QFile in(path);
    if (in.open(QIODevice::ReadOnly | QIODevice::Text)) {
        existing = QString::fromUtf8(in.readAll());
        in.close();
    }

    const QString updated = updateToml(existing, config);
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    out.write(updated.toUtf8());
    return out.commit();
}
