import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: root

    AmbientBackdrop {
        anchors.fill: parent
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 16

        // ── Header + Offset Toolbar ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    Layout.fillWidth: true
                    text: controller.title
                    color: theme.textPrimary
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: controller.artist + (controller.album.length > 0 ? " — " + controller.album : "")
                    color: theme.textSecondary
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                radius: 10
                color: theme.cardBg
                border.color: theme.borderColor
                border.width: 1
                implicitWidth: offsetRow.implicitWidth + 16
                implicitHeight: 38

                RowLayout {
                    id: offsetRow
                    anchors.centerIn: parent
                    spacing: 4

                    Label {
                        text: "歌词偏移"
                        color: theme.textMuted
                        font.pixelSize: 12
                        Layout.rightMargin: 4
                    }
                    ToolButton {
                        text: "-2s"
                        onClicked: controller.adjustLyricsOffset(-2000)
                    }
                    ToolButton {
                        text: "-0.5s"
                        onClicked: controller.adjustLyricsOffset(-500)
                    }
                    ToolButton {
                        text: (controller.lyricsOffsetMs >= 0 ? "+" : "") +
                              (controller.lyricsOffsetMs / 1000.0).toFixed(1) + "s"
                        ToolTip.visible: hovered
                        ToolTip.text: "点击重置偏移"
                        onClicked: controller.resetLyricsOffset()
                    }
                    ToolButton {
                        text: "+0.5s"
                        onClicked: controller.adjustLyricsOffset(500)
                    }
                    ToolButton {
                        text: "+2s"
                        onClicked: controller.adjustLyricsOffset(2000)
                    }
                }
            }
        }

        // ── Main Karaoke Scroll List ──
        ListView {
            id: fullLyricsList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            visible: controller.hasLyrics
            model: controller.lyricsModel
            spacing: 14
            preferredHighlightBegin: height * 0.38
            preferredHighlightEnd: height * 0.52
            highlightRangeMode: ListView.StrictlyEnforceRange
            highlightMoveDuration: 300
            currentIndex: controller.currentLyricIndex

            delegate: MouseArea {
                required property int index
                required property string richText
                required property string timeText
                required property bool isCurrent

                width: fullLyricsList.width
                height: lineText.implicitHeight + 16
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: controller.seekToLyricLine(index)

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: 32
                    anchors.rightMargin: 32
                    radius: 12
                    color: parent.containsMouse ? theme.surfaceHover : "transparent"

                    Label {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: timeText
                        color: theme.textMuted
                        font.pixelSize: 11
                        font.family: "monospace"
                        opacity: parent.parent.containsMouse || isCurrent ? 0.9 : 0.0
                        Behavior on opacity { NumberAnimation { duration: 150 } }
                    }

                    Text {
                        id: lineText
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 140, 760)
                        text: richText
                        textFormat: Text.RichText
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        color: isCurrent ? theme.accent : theme.textSecondary
                        opacity: isCurrent ? 1.0 : 0.52
                        font.pixelSize: isCurrent ? 26 : 18
                        font.weight: isCurrent ? Font.Bold : Font.Normal
                        Behavior on opacity { NumberAnimation { duration: 200 } }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !controller.hasLyrics
            spacing: 10

            Item { Layout.fillHeight: true }
            Kirigami.Icon {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 56
                implicitHeight: 56
                source: "view-media-lyrics"
                color: theme.textMuted
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: "当前曲目没有可用的 LRC 歌词"
                color: theme.textSecondary
                font.pixelSize: 16
                font.weight: Font.Medium
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: "支持标准 LRC、逐字增强 LRC 及 UTF-8 / GBK / Shift-JIS 编码"
                color: theme.textMuted
                font.pixelSize: 12
            }
            Item { Layout.fillHeight: true }
        }
    }
}
