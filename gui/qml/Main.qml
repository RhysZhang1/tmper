import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ApplicationWindow {
    id: root
    visible: true
    width: 1180
    height: 760
    minimumWidth: 860
    minimumHeight: 580
    title: controller.trackPath.length > 0
               ? (controller.title + " — " + controller.artist + " · tmper")
               : "tmper — KDE 桌面播放器"
    color: theme.windowBg

    property int currentTab: 0
    readonly property bool typingInInput: root.activeFocusItem !== null &&
                                          root.activeFocusItem.readOnly === false

    function openSearchInView() {
        if (currentTab === 3) {
            libraryView.focusSearch()
        } else {
            currentTab = 2
            queueView.focusSearch()
        }
    }

    FileDialog {
        id: openAudioDialog
        title: "打开音频文件"
        fileMode: FileDialog.OpenFiles
        nameFilters: ["音频文件 (*.mp3 *.flac *.ogg *.wav *.aac *.m4a *.aiff)", "所有文件 (*)"]
        onAccepted: {
            if (selectedFiles.length > 0) {
                controller.playUrl(selectedFiles[0])
                for (var i = 1; i < selectedFiles.length; ++i) {
                    controller.enqueueUrl(selectedFiles[i])
                }
            }
        }
    }

    // ── Desktop Shortcuts (closing window only disconnects GUI; daemon keeps playing) ──
    Shortcut {
        sequence: "Space"
        enabled: !root.typingInInput
        onActivated: controller.togglePlayPause()
    }
    Shortcut {
        sequence: "Left"
        enabled: !root.typingInInput
        onActivated: controller.seekRelative(-controller.seekStepSecs)
    }
    Shortcut {
        sequence: "Right"
        enabled: !root.typingInInput
        onActivated: controller.seekRelative(controller.seekStepSecs)
    }
    Shortcut {
        sequence: "Ctrl+O"
        onActivated: openAudioDialog.open()
    }
    Shortcut {
        sequence: "Ctrl+F"
        onActivated: root.openSearchInView()
    }
    Shortcut { sequence: "Ctrl+1"; onActivated: root.currentTab = 0 }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.currentTab = 1 }
    Shortcut { sequence: "Ctrl+3"; onActivated: root.currentTab = 2 }
    Shortcut { sequence: "Ctrl+4"; onActivated: root.currentTab = 3 }
    Shortcut { sequence: "Ctrl+5"; onActivated: root.currentTab = 4 }
    Shortcut { sequence: "Ctrl+6"; onActivated: root.currentTab = 5 }
    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: root.close()
    }
    Shortcut {
        sequence: "Ctrl+Shift+Q"
        onActivated: controller.shutdownDaemon()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Reconnect Banner ──
        Rectangle {
            Layout.fillWidth: true
            visible: !controller.connected
            implicitHeight: 34
            color: theme.warning

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 8

                Kirigami.Icon {
                    implicitWidth: 16
                    implicitHeight: 16
                    source: "network-disconnect"
                    color: "#1a1b26"
                }

                Label {
                    Layout.fillWidth: true
                    text: controller.connectionReason.length > 0
                              ? controller.connectionReason
                              : "正在连接后台播放服务…"
                    color: "#1a1b26"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
            }
        }

        // ── Main Area: Left Sidebar + Center Stage ──
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Sidebar
            Rectangle {
                Layout.preferredWidth: 236
                Layout.fillHeight: true
                color: theme.sidebarBg

                Rectangle {
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    width: 1
                    color: theme.borderColor
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6

                    // Brand Header
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.bottomMargin: 8
                        spacing: 10

                        Image {
                            source: "qrc:/qt/qml/TmperGui/resources/io.github.rhyszhang1.tmper.svg"
                            Layout.preferredWidth: 32
                            Layout.preferredHeight: 32
                            smooth: true
                        }

                        ColumnLayout {
                            spacing: 0
                            Label {
                                text: "tmper"
                                color: theme.textPrimary
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Label {
                                text: controller.connected ? "后台播放引擎已连接" : "正在重连…"
                                color: controller.connected ? theme.success : theme.warning
                                font.pixelSize: 10
                            }
                        }
                    }

                    // Primary Navigation
                    Repeater {
                        model: [
                            { idx: 0, label: "正在播放", icon: "media-playback-start" },
                            { idx: 1, label: "动态歌词", icon: "view-media-lyrics" },
                            { idx: 2, label: "播放队列", icon: "view-media-playlist" },
                            { idx: 3, label: "音乐曲库", icon: "library-music" },
                            { idx: 4, label: "歌单管理", icon: "folder-music" },
                            { idx: 5, label: "偏好设置", icon: "configure" }
                        ]
                        delegate: Rectangle {
                            id: navBtn
                            required property var modelData
                            readonly property bool active: root.currentTab === modelData.idx
                            Layout.fillWidth: true
                            height: 38
                            radius: 10
                            color: active
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                       : (navHover.hovered ? theme.surfaceHover : "transparent")

                            HoverHandler { id: navHover }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.currentTab = navBtn.modelData.idx
                                    if (navBtn.modelData.idx === 3) {
                                        controller.requestLibraryArtists()
                                    }
                                }
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                Kirigami.Icon {
                                    implicitWidth: 18
                                    implicitHeight: 18
                                    source: navBtn.modelData.icon
                                    color: active ? theme.accent : theme.textSecondary
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: navBtn.modelData.label
                                    color: active ? theme.accent : theme.textPrimary
                                    font.pixelSize: 13
                                    font.weight: active ? Font.DemiBold : Font.Normal
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.topMargin: 8
                        Layout.bottomMargin: 4
                        height: 1
                        color: theme.borderColor
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 6
                        Label {
                            text: "我的歌单"
                            color: theme.textMuted
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                        }
                        Item { Layout.fillWidth: true }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: controller.playlistsModel
                        clip: true
                        spacing: 2
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            id: sidePl
                            required property var playlistId
                            required property string name
                            required property int songCount
                            required property bool isActive

                            width: ListView.view.width
                            height: 32
                            radius: 8
                            color: sideHover.hovered ? theme.surfaceHover : "transparent"

                            HoverHandler { id: sideHover }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    controller.selectPlaylist(sidePl.playlistId)
                                    root.currentTab = 4
                                }
                                onDoubleClicked: controller.playPlaylist(sidePl.playlistId)
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 8
                                spacing: 8

                                Kirigami.Icon {
                                    implicitWidth: 14
                                    implicitHeight: 14
                                    source: sidePl.isActive ? "media-playback-start" : "view-media-playlist"
                                    color: sidePl.isActive ? theme.accent : theme.textMuted
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: sidePl.name
                                    color: sidePl.isActive ? theme.accent : theme.textSecondary
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }

                                Label {
                                    text: sidePl.songCount.toString()
                                    color: theme.textMuted
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        text: "打开音频文件…"
                        icon.name: "document-open"
                        onClicked: openAudioDialog.open()
                    }
                }
            }

            // Center Stage
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.currentTab

                NowPlayingView {
                    onOpenLyricsRequested: root.currentTab = 1
                    onOpenFileDialogRequested: openAudioDialog.open()
                }
                LyricsView {}
                QueueView {
                    id: queueView
                }
                LibraryView {
                    id: libraryView
                }
                PlaylistsView {}
                SettingsView {}
            }
        }

        // ── Bottom Persistent Transport Bar ──
        TransportBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 84
            onOpenNowPlayingRequested: root.currentTab = 0
            onOpenLyricsRequested: root.currentTab = 1
            onOpenQueueRequested: root.currentTab = 2
        }
    }

    // ── Drag & Drop Files / Folders from Dolphin ──
    DropArea {
        anchors.fill: parent
        onDropped: function(drop) {
            if (drop.hasUrls) {
                controller.handleDroppedUrls(drop.urls)
            }
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: 16
            radius: 18
            visible: parent.containsDrag
            color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.14)
            border.color: theme.accent
            border.width: 2

            Label {
                anchors.centerIn: parent
                text: "松开以播放音频文件或将目录加入曲库"
                color: theme.textPrimary
                font.pixelSize: 18
                font.weight: Font.Bold
            }
        }
    }

    // ── Floating Toast Notification ──
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 102
        visible: controller.toastMessage.length > 0
        implicitWidth: toastLbl.implicitWidth + 28
        implicitHeight: 36
        radius: 18
        color: {
            if (controller.toastLevel === "error") return theme.danger
            if (controller.toastLevel === "warn") return theme.warning
            return theme.cardBg
        }
        border.color: theme.borderColor
        border.width: 1

        Label {
            id: toastLbl
            anchors.centerIn: parent
            text: controller.toastMessage
            color: (controller.toastLevel === "error" || controller.toastLevel === "warn")
                       ? "#ffffff"
                       : theme.textPrimary
            font.pixelSize: 12
            font.weight: Font.Medium
        }
    }
}
