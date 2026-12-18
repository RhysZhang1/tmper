import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import TmperGui

Item {
    id: root
    signal openLyricsRequested()
    signal openFileDialogRequested()

    AmbientBackdrop {
        anchors.fill: parent
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 22

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 28

            // ── Left: Cover Art + Track Info ──
            ColumnLayout {
                Layout.fillWidth: false
                Layout.minimumWidth: 230
                Layout.preferredWidth: Math.min(340, Math.max(240, root.width * 0.36))
                Layout.maximumWidth: 360
                Layout.alignment: Qt.AlignVCenter
                spacing: 18

                Item {
                    Layout.preferredWidth: Math.min(300, Math.max(190, root.height * 0.38))
                    Layout.preferredHeight: Layout.preferredWidth
                    Layout.alignment: Qt.AlignHCenter

                    Rectangle {
                        id: coverCard
                        anchors.fill: parent
                        radius: 18
                        color: theme.cardBg
                        border.color: theme.borderColor
                        border.width: 1
                        clip: true

                        Image {
                            id: coverImg
                            anchors.fill: parent
                            source: controller.coverUrl
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            cache: false
                            visible: status === Image.Ready
                        }

                        ColumnLayout {
                            anchors.centerIn: parent
                            spacing: 12
                            visible: controller.coverUrl.toString().length === 0 || coverImg.status !== Image.Ready

                            Kirigami.Icon {
                                Layout.alignment: Qt.AlignHCenter
                                implicitWidth: 72
                                implicitHeight: 72
                                source: "media-optical-audio"
                                color: theme.textMuted
                            }

                            Label {
                                Layout.alignment: Qt.AlignHCenter
                                text: controller.trackPath.length > 0 ? "无内嵌封面" : "拖放音乐文件到此处"
                                color: theme.textMuted
                                font.pixelSize: 12
                            }
                        }

                        layer.enabled: true
                        layer.effect: MultiEffect {
                            shadowEnabled: true
                            shadowBlur: 0.65
                            shadowColor: Qt.rgba(0, 0, 0, 0.45)
                            shadowVerticalOffset: 10
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        Layout.fillWidth: true
                        text: controller.title
                        color: theme.textPrimary
                        font.pixelSize: 22
                        font.weight: Font.Bold
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Label {
                        Layout.fillWidth: true
                        text: controller.artist
                        color: theme.accent
                        font.pixelSize: 15
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: controller.album.length > 0
                        text: controller.album
                        color: theme.textSecondary
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Flow {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 4
                        spacing: 6
                        visible: controller.codec.length > 0 || controller.year.length > 0 || controller.genre.length > 0

                        Repeater {
                            model: {
                                var tags = []
                                if (controller.codec.length > 0) tags.push(controller.codec)
                                if (controller.year.length > 0) tags.push(controller.year)
                                if (controller.genre.length > 0) tags.push(controller.genre)
                                return tags
                            }
                            delegate: Rectangle {
                                required property string modelData
                                radius: 10
                                color: theme.cardBg
                                border.color: theme.borderColor
                                border.width: 1
                                implicitWidth: tagLbl.implicitWidth + 16
                                implicitHeight: 22

                                Label {
                                    id: tagLbl
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: theme.textSecondary
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }

                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 8
                        visible: controller.trackPath.length === 0
                        text: "打开音频文件…"
                        icon.name: "document-open"
                        onClicked: root.openFileDialogRequested()
                    }
                }
            }

            // ── Right: Live Synchronized Lyrics Card ──
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 280
                Layout.preferredWidth: Math.max(320, root.width * 0.55)
                clip: true
                radius: 16
                color: theme.cardBg
                border.color: theme.borderColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            text: "同步歌词"
                            color: theme.textSecondary
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        Item { Layout.fillWidth: true }

                        Label {
                            visible: controller.lyricsOffsetMs !== 0
                            text: "偏移 " + (controller.lyricsOffsetMs > 0 ? "+" : "") +
                                  (controller.lyricsOffsetMs / 1000.0).toFixed(1) + "s"
                            color: theme.accent
                            font.pixelSize: 11
                        }

                        ToolButton {
                            text: "全屏歌词"
                            onClicked: root.openLyricsRequested()
                        }
                    }

                    ListView {
                        id: miniLyricsList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        topMargin: 10
                        bottomMargin: 10
                        visible: controller.hasLyrics
                        model: controller.lyricsModel
                        spacing: 10
                        preferredHighlightBegin: height * 0.36
                        preferredHighlightEnd: height * 0.50
                        highlightRangeMode: ListView.StrictlyEnforceRange
                        highlightMoveDuration: 280
                        currentIndex: controller.currentLyricIndex
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: MouseArea {
                            id: lyricDelegate
                            required property int index
                            required property string richText
                            required property bool isCurrent
                            width: miniLyricsList.width
                            height: Math.max(28, lyricLbl.implicitHeight + 10)
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: controller.seekToLyricLine(index)

                            Rectangle {
                                anchors.fill: parent
                                radius: 8
                                color: lyricDelegate.containsMouse ? theme.surfaceHover : "transparent"
                            }

                            Text {
                                id: lyricLbl
                                width: parent.width - 16
                                anchors.centerIn: parent
                                text: richText
                                textFormat: Text.RichText
                                wrapMode: Text.WordWrap
                                horizontalAlignment: Text.AlignLeft
                                color: isCurrent ? theme.accent : theme.textSecondary
                                opacity: isCurrent ? 1.0 : 0.65
                                font.pixelSize: isCurrent ? 18 : 14
                                font.weight: isCurrent ? Font.Bold : Font.Normal
                                Behavior on opacity { NumberAnimation { duration: 180 } }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: !controller.hasLyrics
                        spacing: 8

                        Item { Layout.fillHeight: true }
                        Kirigami.Icon {
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: 42
                            implicitHeight: 42
                            source: "view-media-lyrics"
                            color: theme.textMuted
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignHCenter
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: "未找到同名 .lrc 歌词文件"
                            color: theme.textMuted
                            font.pixelSize: 13
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignHCenter
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: "将同名 .lrc 放在音频同目录或 ~/.local/share/tmper/Lyrics/"
                            color: theme.textMuted
                            font.pixelSize: 11
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }

        // ── Bottom: Real-Time Spectrum Card ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 108
            radius: 14
            color: theme.cardBg
            border.color: theme.borderColor
            border.width: 1

            SpectrumView {
                anchors.fill: parent
                anchors.margins: 12
                bars: controller.visualizerBars
                active: controller.isPlaying
                lowColor: theme.spectrumLow
                midColor: theme.spectrumMid
                highColor: theme.spectrumHigh
                barRadius: 4
            }
        }
    }
}
