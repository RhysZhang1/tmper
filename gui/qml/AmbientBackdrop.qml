import QtQuick
import QtQuick.Effects

Item {
    id: root
    clip: true

    readonly property bool hasCover: controller.coverUrl.toString().length > 0

    Rectangle {
        anchors.fill: parent
        color: theme.windowBg
    }

    Image {
        id: sourceCover
        anchors.fill: parent
        source: controller.coverUrl
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: false
        visible: false
        sourceSize.width: 256
        sourceSize.height: 256
    }

    MultiEffect {
        anchors.fill: parent
        source: sourceCover
        visible: theme.ambientBackdrop && root.hasCover
        blurEnabled: true
        blurMax: 64
        blur: 1.0
        saturation: 0.25
        opacity: theme.isDark ? 0.24 : 0.14
    }

    Rectangle {
        anchors.fill: parent
        visible: theme.ambientBackdrop
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: Qt.rgba(theme.coverAccent.r, theme.coverAccent.g, theme.coverAccent.b,
                               theme.isDark ? 0.18 : 0.10)
            }
            GradientStop {
                position: 0.55
                color: Qt.rgba(theme.windowBg.r, theme.windowBg.g, theme.windowBg.b,
                               theme.isDark ? 0.72 : 0.78)
            }
            GradientStop {
                position: 1.0
                color: Qt.rgba(theme.windowBg.r, theme.windowBg.g, theme.windowBg.b, 0.96)
            }
        }
    }
}
