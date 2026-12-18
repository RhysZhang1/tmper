import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: root

    FileDialog {
        id: importM3uDialog
        title: "导入 M3U 歌单"
        fileMode: FileDialog.OpenFile
        nameFilters: ["M3U 歌单 (*.m3u *.m3u8)", "所有文件 (*)"]
        onAccepted: controller.importM3uUrl(selectedFile)
    }

    FileDialog {
        id: addSongsDialog
        title: "添加歌曲到当前歌单"
        fileMode: FileDialog.OpenFiles
        nameFilters: ["音频文件 (*.mp3 *.flac *.ogg *.wav *.aac *.m4a *.aiff)", "所有文件 (*)"]
        onAccepted: {
            if (controller.selectedPlaylistId < 0) return
            for (var i = 0; i < selectedFiles.length; ++i) {
                controller.addUrlToPlaylist(controller.selectedPlaylistId, selectedFiles[i])
            }
        }
    }

    Dialog {
        id: newPlaylistDialog
        title: "新建歌单"
        modal: true
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Ok | Dialog.Cancel
        width: 360

        onAccepted: {
            if (newNameField.text.trim().length > 0) {
                controller.createPlaylist(newNameField.text)
                newNameField.text = ""
            }
        }
        onOpened: newNameField.forceActiveFocus()

        ColumnLayout {
            width: parent.width
            spacing: 8
            Label {
                text: "请输入新歌单名称："
                color: theme.textSecondary
            }
            TextField {
                id: newNameField
                Layout.fillWidth: true
                placeholderText: "例如：深夜循环"
                onAccepted: newPlaylistDialog.accept()
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: theme.windowBg
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            ColumnLayout {
                spacing: 2
                Label {
                    text: "歌单管理"
                    color: theme.textPrimary
                    font.pixelSize: 22
                    font.weight: Font.Bold
                }
                Label {
                    text: "与后台守护进程和 TUI 实时共享同一份歌单"
                    color: theme.textMuted
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: "新建歌单"
                icon.name: "list-add"
                onClicked: newPlaylistDialog.open()
            }
            Button {
                text: "导入 M3U"
                icon.name: "document-import"
                onClicked: importM3uDialog.open()
            }
            Button {
                text: "导出全部"
                icon.name: "document-export"
                enabled: controller.playlistsModel.count > 0
                onClicked: controller.exportM3u(-1)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14

            // ── Left: Playlists List ──
            Rectangle {
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ListView {
                    anchors.fill: parent
                    anchors.margins: 8
                    model: controller.playlistsModel
                    clip: true
                    spacing: 4
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Rectangle {
                        id: plCard
                        required property var playlistId
                        required property string name
                        required property int songCount
                        required property bool isActive

                        readonly property bool selected: playlistId === controller.selectedPlaylistId
                        width: ListView.view.width
                        height: 52
                        radius: 10
                        color: selected
                                   ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                   : (plHover.hovered ? theme.surfaceHover : "transparent")
                        border.color: selected
                                          ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.35)
                                          : "transparent"
                        border.width: 1

                        HoverHandler { id: plHover }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: controller.selectPlaylist(plCard.playlistId)
                            onDoubleClicked: controller.playPlaylist(plCard.playlistId)
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 8

                            Kirigami.Icon {
                                implicitWidth: 18
                                implicitHeight: 18
                                source: plCard.isActive ? "media-playback-start" : "view-media-playlist"
                                color: plCard.isActive || plCard.selected ? theme.accent : theme.textSecondary
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Label {
                                    Layout.fillWidth: true
                                    text: plCard.name
                                    color: plCard.selected ? theme.accent : theme.textPrimary
                                    font.pixelSize: 13
                                    font.weight: plCard.selected ? Font.DemiBold : Font.Normal
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: plCard.songCount + " 首曲目" + (plCard.isActive ? " · 正在轮播" : "")
                                    color: theme.textMuted
                                    font.pixelSize: 11
                                }
                            }

                            ToolButton {
                                visible: plHover.hovered
                                icon.name: "edit-delete"
                                ToolTip.visible: hovered
                                ToolTip.text: "删除歌单"
                                onClicked: controller.deletePlaylist(plCard.playlistId)
                            }
                        }
                    }
                }
            }

            // ── Right: Selected Playlist Detail ──
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12
                    visible: controller.selectedPlaylistId >= 0

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: controller.selectedPlaylistName
                                color: theme.textPrimary
                                font.pixelSize: 18
                                font.weight: Font.Bold
                            }
                            Label {
                                text: controller.selectedPlaylistSongsModel.count + " 首曲目"
                                color: theme.textMuted
                                font.pixelSize: 12
                            }
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            text: "播放歌单"
                            icon.name: "media-playback-start"
                            onClicked: controller.playPlaylist(controller.selectedPlaylistId)
                        }
                        Button {
                            text: "添加歌曲…"
                            icon.name: "list-add"
                            onClicked: addSongsDialog.open()
                        }
                        Button {
                            text: "导出 M3U"
                            icon.name: "document-export"
                            onClicked: controller.exportM3u(controller.selectedPlaylistId)
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: controller.selectedPlaylistSongsModel
                        clip: true
                        spacing: 4
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            id: songRow
                            required property int songIndex
                            required property string path
                            required property string fileName
                            required property string directory
                            required property bool isPlaying

                            width: ListView.view.width
                            height: 48
                            radius: 8
                            color: isPlaying
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.14)
                                       : (sHover.hovered ? theme.surfaceHover : "transparent")

                            HoverHandler { id: sHover }

                            MouseArea {
                                anchors.fill: parent
                                onDoubleClicked: {
                                    controller.setActivePlaylist(controller.selectedPlaylistId)
                                    controller.playFile(songRow.path)
                                }
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 8
                                spacing: 10

                                Label {
                                    Layout.preferredWidth: 24
                                    text: (songRow.songIndex + 1).toString()
                                    color: songRow.isPlaying ? theme.accent : theme.textMuted
                                    font.pixelSize: 12
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        Layout.fillWidth: true
                                        text: songRow.fileName
                                        color: songRow.isPlaying ? theme.accent : theme.textPrimary
                                        font.pixelSize: 13
                                        font.weight: songRow.isPlaying ? Font.Bold : Font.Normal
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: songRow.directory
                                        color: theme.textMuted
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                ToolButton {
                                    visible: sHover.hovered
                                    icon.name: "media-playback-start"
                                    onClicked: {
                                        controller.setActivePlaylist(controller.selectedPlaylistId)
                                        controller.playFile(songRow.path)
                                    }
                                }
                                ToolButton {
                                    visible: sHover.hovered
                                    icon.name: "edit-delete"
                                    onClicked: controller.removeSongFromPlaylist(
                                                   controller.selectedPlaylistId, songRow.songIndex)
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    visible: controller.selectedPlaylistId < 0
                    spacing: 8
                    Kirigami.Icon {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 48
                        implicitHeight: 48
                        source: "view-media-playlist"
                        color: theme.textMuted
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "暂无歌单，点击右上角「新建歌单」或「导入 M3U」"
                        color: theme.textSecondary
                        font.pixelSize: 14
                    }
                }
            }
        }
    }
}
