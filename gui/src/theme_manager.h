#pragma once

#include <QColor>
#include <QObject>
#include <QString>
#include <QVariantList>

class ThemeManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString themeId READ themeId NOTIFY themeChanged)
    Q_PROPERTY(bool isDark READ isDark NOTIFY themeChanged)
    Q_PROPERTY(bool ambientBackdrop READ ambientBackdrop NOTIFY ambientBackdropChanged)

    Q_PROPERTY(QColor windowBg READ windowBg NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebarBg READ sidebarBg NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceBg READ surfaceBg NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceHover READ surfaceHover NOTIFY themeChanged)
    Q_PROPERTY(QColor cardBg READ cardBg NOTIFY themeChanged)
    Q_PROPERTY(QColor borderColor READ borderColor NOTIFY themeChanged)
    Q_PROPERTY(QColor textPrimary READ textPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentText READ accentText NOTIFY themeChanged)
    Q_PROPERTY(QColor success READ success NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor spectrumLow READ spectrumLow NOTIFY themeChanged)
    Q_PROPERTY(QColor spectrumMid READ spectrumMid NOTIFY themeChanged)
    Q_PROPERTY(QColor spectrumHigh READ spectrumHigh NOTIFY themeChanged)
    Q_PROPERTY(QColor coverAccent READ coverAccent NOTIFY coverAccentChanged)
    Q_PROPERTY(QVariantList availableThemes READ availableThemes CONSTANT)

public:
    explicit ThemeManager(QObject *parent = nullptr);

    QString themeId() const { return m_themeId; }
    bool isDark() const { return m_isDark; }
    bool ambientBackdrop() const { return m_ambientBackdrop; }

    QColor windowBg() const { return m_windowBg; }
    QColor sidebarBg() const { return m_sidebarBg; }
    QColor surfaceBg() const { return m_surfaceBg; }
    QColor surfaceHover() const { return m_surfaceHover; }
    QColor cardBg() const { return m_cardBg; }
    QColor borderColor() const { return m_borderColor; }
    QColor textPrimary() const { return m_textPrimary; }
    QColor textSecondary() const { return m_textSecondary; }
    QColor textMuted() const { return m_textMuted; }
    QColor accent() const { return m_accent; }
    QColor accentText() const { return m_accentText; }
    QColor success() const { return m_success; }
    QColor warning() const { return m_warning; }
    QColor danger() const { return m_danger; }
    QColor spectrumLow() const { return m_spectrumLow; }
    QColor spectrumMid() const { return m_spectrumMid; }
    QColor spectrumHigh() const { return m_spectrumHigh; }
    QColor coverAccent() const { return m_coverAccent; }
    QVariantList availableThemes() const;

    void setTheme(const QString &themeId);
    void setAmbientBackdrop(bool enabled);
    void updateCoverAccent(const QString &coverPath);

signals:
    void themeChanged();
    void ambientBackdropChanged();
    void coverAccentChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyTheme();
    void applySystemPalette();
    void applyNamedPalette(const QString &id);

    QString m_themeId = QStringLiteral("system");
    bool m_isDark = true;
    bool m_ambientBackdrop = true;

    QColor m_windowBg;
    QColor m_sidebarBg;
    QColor m_surfaceBg;
    QColor m_surfaceHover;
    QColor m_cardBg;
    QColor m_borderColor;
    QColor m_textPrimary;
    QColor m_textSecondary;
    QColor m_textMuted;
    QColor m_accent;
    QColor m_accentText;
    QColor m_success;
    QColor m_warning;
    QColor m_danger;
    QColor m_spectrumLow;
    QColor m_spectrumMid;
    QColor m_spectrumHigh;
    QColor m_coverAccent;
    QString m_lastCoverPath;
};
