#include "theme_manager.h"

#include <QEvent>
#include <QGuiApplication>
#include <QImage>
#include <QPalette>
#include <QStyleHints>
#include <QVariantMap>

namespace {

QColor mixColors(const QColor &a, const QColor &b, qreal t) {
    const qreal clamped = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(
        a.redF() + (b.redF() - a.redF()) * clamped,
        a.greenF() + (b.greenF() - a.greenF()) * clamped,
        a.blueF() + (b.blueF() - a.blueF()) * clamped,
        a.alphaF() + (b.alphaF() - a.alphaF()) * clamped);
}

QColor withAlpha(const QColor &c, qreal alpha) {
    QColor copy(c);
    copy.setAlphaF(qBound(0.0, alpha, 1.0));
    return copy;
}

QColor extractDominantAccent(const QImage &img, const QColor &fallback) {
    if (img.isNull()) {
        return fallback;
    }
    const QImage small = img.scaled(24, 24, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_RGBA8888);
    double sumR = 0.0;
    double sumG = 0.0;
    double sumB = 0.0;
    double totalWeight = 0.0;

    for (int y = 0; y < small.height(); ++y) {
        for (int x = 0; x < small.width(); ++x) {
            const QColor px = small.pixelColor(x, y);
            const float sat = px.hsvSaturationF();
            const float val = px.valueF();
            if (val < 0.12f || val > 0.96f) {
                continue;
            }
            const double weight = 0.25 + static_cast<double>(sat) * 2.5;
            sumR += px.redF() * weight;
            sumG += px.greenF() * weight;
            sumB += px.blueF() * weight;
            totalWeight += weight;
        }
    }

    if (totalWeight <= 0.0) {
        return fallback;
    }
    QColor avg = QColor::fromRgbF(sumR / totalWeight, sumG / totalWeight, sumB / totalWeight);
    float h = 0.0f, s = 0.0f, l = 0.0f;
    avg.getHslF(&h, &s, &l);
    if (h < 0.0f) {
        return fallback;
    }
    return QColor::fromHslF(h, qBound(0.32f, s, 0.85f), qBound(0.38f, l, 0.62f));
}

} // namespace

ThemeManager::ThemeManager(QObject *parent) : QObject(parent) {
    if (auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        app->installEventFilter(this);
        if (auto *hints = app->styleHints()) {
            connect(hints, &QStyleHints::colorSchemeChanged, this, [this]() {
                if (m_themeId == QLatin1String("system")) {
                    applyTheme();
                }
            });
        }
    }
    applyTheme();
    m_coverAccent = m_accent;
}

QVariantList ThemeManager::availableThemes() const {
    auto entry = [](const QString &id, const QString &label, const QString &accentHex,
                    const QString &bgHex) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), id);
        map.insert(QStringLiteral("label"), label);
        map.insert(QStringLiteral("accent"), accentHex);
        map.insert(QStringLiteral("bg"), bgHex);
        return map;
    };
    return {
        entry(QStringLiteral("system"), QStringLiteral("KDE Plasma (自动跟随系统)"),
              QStringLiteral("#3daee9"), QStringLiteral("#232629")),
        entry(QStringLiteral("tokyo-night"), QStringLiteral("Tokyo Night"),
              QStringLiteral("#7aa2f7"), QStringLiteral("#1a1b26")),
        entry(QStringLiteral("catppuccin-mocha"), QStringLiteral("Catppuccin Mocha"),
              QStringLiteral("#89b4fa"), QStringLiteral("#1e1e2e")),
        entry(QStringLiteral("dracula"), QStringLiteral("Dracula"),
              QStringLiteral("#8be9fd"), QStringLiteral("#282a36")),
        entry(QStringLiteral("nord"), QStringLiteral("Nord"),
              QStringLiteral("#88c0d0"), QStringLiteral("#2e3440")),
        entry(QStringLiteral("solarized-dark"), QStringLiteral("Solarized Dark"),
              QStringLiteral("#2aa198"), QStringLiteral("#002b36")),
    };
}

void ThemeManager::setTheme(const QString &themeId) {
    const QString normalized = themeId.trimmed().isEmpty() ? QStringLiteral("system") : themeId.trimmed();
    if (m_themeId == normalized) {
        return;
    }
    m_themeId = normalized;
    applyTheme();
    if (m_lastCoverPath.isEmpty()) {
        m_coverAccent = m_accent;
        emit coverAccentChanged();
    }
}

void ThemeManager::setAmbientBackdrop(bool enabled) {
    if (m_ambientBackdrop == enabled) {
        return;
    }
    m_ambientBackdrop = enabled;
    emit ambientBackdropChanged();
}

void ThemeManager::updateCoverAccent(const QString &coverPath) {
    if (coverPath == m_lastCoverPath) {
        return;
    }
    m_lastCoverPath = coverPath;
    if (coverPath.isEmpty()) {
        m_coverAccent = m_accent;
    } else {
        QImage img(coverPath);
        m_coverAccent = extractDominantAccent(img, m_accent);
    }
    emit coverAccentChanged();
}

bool ThemeManager::eventFilter(QObject *watched, QEvent *event) {
    if (m_themeId == QLatin1String("system") &&
        (event->type() == QEvent::ApplicationPaletteChange ||
         event->type() == QEvent::ThemeChange)) {
        applyTheme();
    }
    return QObject::eventFilter(watched, event);
}

void ThemeManager::applyTheme() {
    if (m_themeId == QLatin1String("system")) {
        applySystemPalette();
    } else {
        applyNamedPalette(m_themeId);
    }
    if (m_lastCoverPath.isEmpty()) {
        m_coverAccent = m_accent;
        emit coverAccentChanged();
    }
    emit themeChanged();
}

void ThemeManager::applySystemPalette() {
    const QPalette pal = QGuiApplication::palette();
    const QColor win = pal.color(QPalette::Window);
    const QColor base = pal.color(QPalette::Base);
    const QColor text = pal.color(QPalette::WindowText);
    const QColor highlight = pal.color(QPalette::Highlight);
    const QColor highlightText = pal.color(QPalette::HighlightedText);

    bool dark = win.lightnessF() < 0.5;
    if (auto *hints = QGuiApplication::styleHints()) {
        if (hints->colorScheme() == Qt::ColorScheme::Dark) {
            dark = true;
        } else if (hints->colorScheme() == Qt::ColorScheme::Light) {
            dark = false;
        }
    }

    m_isDark = dark;
    m_windowBg = win;
    m_sidebarBg = dark ? mixColors(win, QColor(0, 0, 0), 0.14) : mixColors(win, base, 0.45);
    m_surfaceBg = dark ? mixColors(win, base, 0.45) : mixColors(base, win, 0.25);
    m_surfaceHover = dark ? mixColors(m_surfaceBg, QColor(255, 255, 255), 0.08)
                          : mixColors(m_surfaceBg, highlight, 0.09);
    m_cardBg = dark ? withAlpha(mixColors(base, win, 0.35), 0.86)
                    : withAlpha(base, 0.88);
    m_borderColor = dark ? withAlpha(text, 0.12) : withAlpha(text, 0.14);
    m_textPrimary = text;
    m_textSecondary = mixColors(text, win, 0.28);
    m_textMuted = mixColors(text, win, 0.52);
    m_accent = highlight.isValid() ? highlight : QColor(QStringLiteral("#3daee9"));
    m_accentText = highlightText.isValid() ? highlightText : QColor(Qt::white);
    m_success = dark ? QColor(QStringLiteral("#27ae60")) : QColor(QStringLiteral("#1f9d55"));
    m_warning = dark ? QColor(QStringLiteral("#f67400")) : QColor(QStringLiteral("#c96b00"));
    m_danger = dark ? QColor(QStringLiteral("#da4453")) : QColor(QStringLiteral("#c0392b"));
    m_spectrumLow = m_accent;
    m_spectrumMid = mixColors(m_accent, QColor(QStringLiteral("#9b59b6")), 0.45);
    m_spectrumHigh = mixColors(m_accent, QColor(QStringLiteral("#1abc9c")), 0.35);
}

void ThemeManager::applyNamedPalette(const QString &id) {
    // Exact hex palettes matching themes/*.toml
    QColor bg(QStringLiteral("#1a1b26"));
    QColor primary(QStringLiteral("#7aa2f7"));
    QColor text(QStringLiteral("#c0caf5"));
    QColor secondary(QStringLiteral("#a9b1d6"));
    QColor muted(QStringLiteral("#565f89"));
    QColor success(QStringLiteral("#9ece6a"));
    QColor warning(QStringLiteral("#e0af68"));
    QColor control(QStringLiteral("#bb9af7"));
    QColor accent(QStringLiteral("#ff9e64"));

    if (id == QLatin1String("catppuccin-mocha")) {
        bg = QColor(QStringLiteral("#1e1e2e"));
        primary = QColor(QStringLiteral("#89b4fa"));
        text = QColor(QStringLiteral("#cdd6f4"));
        secondary = QColor(QStringLiteral("#a6adc8"));
        muted = QColor(QStringLiteral("#585b70"));
        success = QColor(QStringLiteral("#a6e3a1"));
        warning = QColor(QStringLiteral("#f9e2af"));
        control = QColor(QStringLiteral("#cba6f7"));
        accent = QColor(QStringLiteral("#fab387"));
    } else if (id == QLatin1String("dracula")) {
        bg = QColor(QStringLiteral("#282a36"));
        primary = QColor(QStringLiteral("#8be9fd"));
        text = QColor(QStringLiteral("#f8f8f2"));
        secondary = QColor(QStringLiteral("#bd93f9"));
        muted = QColor(QStringLiteral("#6272a4"));
        success = QColor(QStringLiteral("#50fa7b"));
        warning = QColor(QStringLiteral("#f1fa8c"));
        control = QColor(QStringLiteral("#ff79c6"));
        accent = QColor(QStringLiteral("#ffb86c"));
    } else if (id == QLatin1String("nord")) {
        bg = QColor(QStringLiteral("#2e3440"));
        primary = QColor(QStringLiteral("#88c0d0"));
        text = QColor(QStringLiteral("#eceff4"));
        secondary = QColor(QStringLiteral("#d8dee9"));
        muted = QColor(QStringLiteral("#4c566a"));
        success = QColor(QStringLiteral("#a3be8c"));
        warning = QColor(QStringLiteral("#ebcb8b"));
        control = QColor(QStringLiteral("#b48ead"));
        accent = QColor(QStringLiteral("#d08770"));
    } else if (id == QLatin1String("solarized-dark")) {
        bg = QColor(QStringLiteral("#002b36"));
        primary = QColor(QStringLiteral("#2aa198"));
        text = QColor(QStringLiteral("#93a1a1"));
        secondary = QColor(QStringLiteral("#839496"));
        muted = QColor(QStringLiteral("#586e75"));
        success = QColor(QStringLiteral("#859900"));
        warning = QColor(QStringLiteral("#b58900"));
        control = QColor(QStringLiteral("#d33682"));
        accent = QColor(QStringLiteral("#cb4b16"));
    }

    m_isDark = true;
    m_windowBg = bg;
    m_sidebarBg = mixColors(bg, QColor(0, 0, 0), 0.18);
    m_surfaceBg = mixColors(bg, QColor(255, 255, 255), 0.05);
    m_surfaceHover = mixColors(bg, QColor(255, 255, 255), 0.10);
    m_cardBg = withAlpha(mixColors(bg, QColor(255, 255, 255), 0.07), 0.88);
    m_borderColor = withAlpha(text, 0.12);
    m_textPrimary = text;
    m_textSecondary = secondary;
    m_textMuted = muted;
    m_accent = primary;
    m_accentText = bg;
    m_success = success;
    m_warning = warning;
    m_danger = QColor(QStringLiteral("#f7768e"));
    m_spectrumLow = success;
    m_spectrumMid = primary;
    m_spectrumHigh = control.isValid() ? control : accent;
}
