import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Rectangle {
    id: root
    color: theme.sidebarBg

    signal openNowPlayingRequested()
    signal openLyricsRequested()
    signal openQueueRequested()

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: theme.borderColor
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 16

        // ── Left: Mini Cover + Track Metadata ──
        MouseArea {
            Layout.preferredWidth: 260
            Layout.maximumWidth: 300
            Layout.fillHeight: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.openNowPlayingRequested()

            RowLayout {
                anchors.fill: parent
                anchors.topMargin: 10
                anchors.bottomMargin: 10
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 54
                    Layout.preferredHeight: 54
                    radius: 8
                    color: theme.surfaceBg
                    border.color: theme.borderColor
                    border.width: 1
                    clip: true

                    Image {
                        anchors.fill: parent
                        source: controller.coverUrl
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: false
                        visible: status === Image.Ready
                    }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 26
                        height: 26
                        source: "media-optical-audio"
                        color: theme.textMuted
                        visible: controller.coverUrl.toString().length === 0
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3

                    Label {
                        Layout.fillWidth: true
                        text: controller.title
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        text: controller.artist
                        color: theme.textSecondary
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: controller.codec.length > 0
                        text: controller.codec + (controller.activePlaylistName.length > 0
                                                      ? " · " + controller.activePlaylistName
                                                      : "")
                        color: theme.textMuted
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // ── Center: Transport Buttons + Seek Slider ──
        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 4

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10

                ToolButton {
                    id: repeatBtn
                    implicitWidth: 34
                    implicitHeight: 34
                    onClicked: controller.cycleRepeatMode()
                    ToolTip.visible: hovered
                    ToolTip.text: {
                        if (controller.repeatMode === "Shuffle") return "随机播放"
                        if (controller.repeatMode === "SingleTrack") return "单曲循环"
                        return "列表循环"
                    }
                    contentItem: Kirigami.Icon {
                        implicitWidth: 18
                        implicitHeight: 18
                        source: {
                            if (controller.repeatMode === "Shuffle") return "media-playlist-shuffle"
                            if (controller.repeatMode === "SingleTrack") return "media-playlist-repeat-song"
                            return "media-playlist-repeat"
                        }
                        color: controller.repeatMode === "Sequential" ? theme.textSecondary : theme.accent
                    }
                    background: Rectangle {
                        radius: 17
                        color: repeatBtn.hovered ? theme.surfaceHover : "transparent"
                    }
                }

                ToolButton {
                    id: prevBtn
                    implicitWidth: 36
                    implicitHeight: 36
                    onClicked: controller.prev()
                    ToolTip.visible: hovered
                    ToolTip.text: "上一首"
                    contentItem: Kirigami.Icon {
                        implicitWidth: 20
                        implicitHeight: 20
                        source: "media-skip-backward"
                        color: theme.textPrimary
                    }
                    background: Rectangle {
                        radius: 18
                        color: prevBtn.hovered ? theme.surfaceHover : "transparent"
                    }
                }

                Button {
                    id: playPauseBtn
                    implicitWidth: 42
                    implicitHeight: 42
                    onClicked: controller.togglePlayPause()
                    ToolTip.visible: hovered
                    ToolTip.text: controller.isPlaying ? "暂停 (Space)" : "播放 (Space)"
                    background: Rectangle {
                        radius: 21
                        color: playPauseBtn.hovered ? Qt.lighter(theme.accent, 1.1) : theme.accent
                        Behavior on color { ColorAnimation { duration: 120 } }
                    }
                    contentItem: Kirigami.Icon {
                        implicitWidth: 20
                        implicitHeight: 20
                        source: controller.isPlaying ? "media-playback-pause" : "media-playback-start"
                        color: theme.accentText
                    }
                }

                ToolButton {
                    id: nextBtn
                    implicitWidth: 36
                    implicitHeight: 36
                    onClicked: controller.next()
                    ToolTip.visible: hovered
                    ToolTip.text: "下一首"
                    contentItem: Kirigami.Icon {
                        implicitWidth: 20
                        implicitHeight: 20
                        source: "media-skip-forward"
                        color: theme.textPrimary
                    }
                    background: Rectangle {
                        radius: 18
                        color: nextBtn.hovered ? theme.surfaceHover : "transparent"
                    }
                }

                ToolButton {
                    id: stopBtn
                    implicitWidth: 34
                    implicitHeight: 34
                    onClicked: controller.stop()
                    ToolTip.visible: hovered
                    ToolTip.text: "停止播放"
                    contentItem: Kirigami.Icon {
                        implicitWidth: 16
                        implicitHeight: 16
                        source: "media-playback-stop"
                        color: theme.textSecondary
                    }
                    background: Rectangle {
                        radius: 17
                        color: stopBtn.hovered ? theme.surfaceHover : "transparent"
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.maximumWidth: 620
                Layout.alignment: Qt.AlignHCenter
                spacing: 10

                Label {
                    Layout.preferredWidth: 42
                    horizontalAlignment: Text.AlignRight
                    text: controller.formatTime(seekSlider.pressed ? seekSlider.value : controller.position)
                    color: theme.textMuted
                    font.pixelSize: 11
                    font.family: "monospace"
                }

                Slider {
                    id: seekSlider
                    Layout.fillWidth: true
                    implicitHeight: 20
                    from: 0
                    to: Math.max(1.0, controller.duration)
                    enabled: controller.duration > 0.0
                    value: pressed ? value : Math.min(controller.position, to)

                    onPressedChanged: {
                        if (pressed) {
                            controller.setSeekingPreview(true, value)
                        } else {
                            controller.setSeekingPreview(false, value)
                            controller.seekTo(value)
                        }
                    }
                    onMoved: {
                        if (pressed) {
                            controller.setSeekingPreview(true, value)
                        }
                    }

                    background: Rectangle {
                        x: seekSlider.leftPadding
                        y: seekSlider.topPadding + seekSlider.availableHeight / 2 - height / 2
                        implicitWidth: 200
                        implicitHeight: seekSlider.hovered || seekSlider.pressed ? 6 : 4
                        width: seekSlider.availableWidth
                        height: implicitHeight
                        radius: height / 2
                        color: theme.borderColor

                        Rectangle {
                            width: seekSlider.visualPosition * parent.width
                            height: parent.height
                            radius: height / 2
                            color: theme.accent
                        }
                    }

                    handle: Rectangle {
                        x: seekSlider.leftPadding + seekSlider.visualPosition * (seekSlider.availableWidth - width)
                        y: seekSlider.topPadding + seekSlider.availableHeight / 2 - height / 2
                        width: seekSlider.hovered || seekSlider.pressed ? 14 : 10
                        height: width
                        radius: width / 2
                        color: theme.accent
                        border.color: theme.windowBg
                        border.width: 2
                        visible: seekSlider.enabled
                    }
                }

                Label {
                    Layout.preferredWidth: 42
                    text: controller.formatTime(controller.duration)
                    color: theme.textMuted
                    font.pixelSize: 11
                    font.family: "monospace"
                }
            }
        }

        // ── Right: Quick Views & Volume ──
        RowLayout {
            Layout.preferredWidth: 220
            Layout.alignment: Qt.AlignVCenter
            spacing: 6

            ToolButton {
                id: lyricsQuickBtn
                implicitWidth: 32
                implicitHeight: 32
                onClicked: root.openLyricsRequested()
                ToolTip.visible: hovered
                ToolTip.text: "歌词视图 (Ctrl+2)"
                contentItem: Kirigami.Icon {
                    implicitWidth: 17
                    implicitHeight: 17
                    source: "view-media-lyrics"
                    color: controller.hasLyrics ? theme.textPrimary : theme.textMuted
                }
                background: Rectangle {
                    radius: 8
                    color: lyricsQuickBtn.hovered ? theme.surfaceHover : "transparent"
                }
            }

            ToolButton {
                id: queueQuickBtn
                implicitWidth: 32
                implicitHeight: 32
                onClicked: root.openQueueRequested()
                ToolTip.visible: hovered
                ToolTip.text: "播放队列 (Ctrl+3)"
                contentItem: Kirigami.Icon {
                    implicitWidth: 17
                    implicitHeight: 17
                    source: "view-media-playlist"
                    color: theme.textPrimary
                }
                background: Rectangle {
                    radius: 8
                    color: queueQuickBtn.hovered ? theme.surfaceHover : "transparent"
                }
            }

            ToolButton {
                id: muteBtn
                implicitWidth: 32
                implicitHeight: 32
                onClicked: controller.toggleMute()
                ToolTip.visible: hovered
                ToolTip.text: controller.muted ? "取消静音" : "静音"
                contentItem: Kirigami.Icon {
                    implicitWidth: 18
                    implicitHeight: 18
                    source: {
                        if (controller.muted || controller.volume <= 0.001) return "audio-volume-muted"
                        if (controller.volume < 0.35) return "audio-volume-low"
                        if (controller.volume < 0.7) return "audio-volume-medium"
                        return "audio-volume-high"
                    }
                    color: theme.textPrimary
                }
                background: Rectangle {
                    radius: 8
                    color: muteBtn.hovered ? theme.surfaceHover : "transparent"
                }
            }

            Slider {
                id: volSlider
                Layout.fillWidth: true
                Layout.minimumWidth: 85
                from: 0.0
                to: 1.0
                value: pressed ? value : controller.volume
                onMoved: controller.setVolume(value)

                background: Rectangle {
                    x: volSlider.leftPadding
                    y: volSlider.topPadding + volSlider.availableHeight / 2 - height / 2
                    implicitWidth: 90
                    implicitHeight: 4
                    width: volSlider.availableWidth
                    height: 4
                    radius: 2
                    color: theme.borderColor

                    Rectangle {
                        width: volSlider.visualPosition * parent.width
                        height: parent.height
                        radius: 2
                        color: theme.accent
                    }
                }

                handle: Rectangle {
                    x: volSlider.leftPadding + volSlider.visualPosition * (volSlider.availableWidth - width)
                    y: volSlider.topPadding + volSlider.availableHeight / 2 - height / 2
                    width: volSlider.hovered || volSlider.pressed ? 13 : 10
                    height: width
                    radius: width / 2
                    color: theme.accent
                    border.color: theme.windowBg
                    border.width: 2
                }
            }

            Label {
                Layout.preferredWidth: 32
                text: Math.round(controller.volume * 100) + "%"
                color: theme.textMuted
                font.pixelSize: 11
                font.family: "monospace"
            }
        }
    }
}
