#pragma once

#include <QString>

struct GuiConfig {
    double defaultVolume = 0.8;
    int seekStepSmallSecs = 5;
    int numBars = 32;
    double smoothing = 0.35;
    QString guiTheme = QStringLiteral("system");
    bool ambientBackdrop = true;

    void clamp();
};

class ConfigStore {
public:
    static QString resolveConfigDir();
    static QString resolveConfigPath();

    static GuiConfig loadOrDefault(const QString &overridePath = QString());
    static bool save(const GuiConfig &config, const QString &overridePath = QString());

    static GuiConfig parseToml(const QString &tomlText);
    static QString updateToml(const QString &existingToml, const GuiConfig &config);
};
