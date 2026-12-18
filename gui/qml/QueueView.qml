import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: root

    function focusSearch() {
        searchField.forceActiveFocus()
    }

    FileDialog {
        id: addFilesDialog
        title: "选择音频文件加入队列"
        fileMode: FileDialog.OpenFiles
        nameFilters: ["音频文件 (*.mp3 *.flac *.ogg *.wav *.aac *.m4a *.aiff)", "所有文件 (*)"]
        onAccepted: {
            for (var i = 0; i < selectedFiles.length; ++i) {
                controller.enqueueUrl(selectedFiles[i])
            }
            if (selectedFiles.length > 0) {
                controller.showToast("已将 " + selectedFiles.length + " 个文件加入队列")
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

        // ── Header ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                spacing: 2
                Label {
                    text: "播放队列"
                    color: theme.textPrimary
                    font.pixelSize: 22
                    font.weight: Font.Bold
                }
                Label {
                    text: controller.queueModel.totalCount + " 首曲目 · 总时长 " +
                          controller.formatTime(controller.queueModel.totalDurationSecs)
                    color: theme.textMuted
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            TextField {
                id: searchField
                Layout.preferredWidth: 250
                placeholderText: "过滤队列 (标题 / 歌手 / 路径)…"
                text: controller.queueFilter
                onTextChanged: controller.queueFilter = text
            }

            Button {
                text: "添加音频…"
                icon.name: "list-add"
                onClicked: addFilesDialog.open()
            }
        }

        // ── Queue List ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 14
            color: theme.surfaceBg
            border.color: theme.borderColor
            border.width: 1
            clip: true

            ListView {
                id: queueList
                anchors.fill: parent
                anchors.margins: 8
                model: controller.queueModel
                clip: true
                spacing: 4
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: rowRect
                    required property int index
                    required property string path
                    required property string title
                    required property string artist
                    required property string durationText
                    required property bool isPlaying

                    width: queueList.width
                    height: 54
                    radius: 10
                    color: isPlaying
                               ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                               : (rowHover.hovered ? theme.surfaceHover : "transparent")
                    border.color: isPlaying
                                      ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.35)
                                      : "transparent"
                    border.width: 1

                    HoverHandler { id: rowHover }

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton
                        onDoubleClicked: controller.playFile(rowRect.path)
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 10
                        spacing: 12

                        Item {
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24

                            Kirigami.Icon {
                                anchors.centerIn: parent
                                width: 16
                                height: 16
                                source: "media-playback-start"
                                color: theme.accent
                                visible: rowRect.isPlaying
                            }

                            Label {
                                anchors.centerIn: parent
                                text: (rowRect.index + 1).toString()
                                color: theme.textMuted
                                font.pixelSize: 12
                                visible: !rowRect.isPlaying
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Label {
                                Layout.fillWidth: true
                                text: rowRect.title
                                color: rowRect.isPlaying ? theme.accent : theme.textPrimary
                                font.pixelSize: 13
                                font.weight: rowRect.isPlaying ? Font.Bold : Font.Medium
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: rowRect.artist
                                color: theme.textSecondary
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }

                        Label {
                            text: rowRect.durationText
                            color: theme.textMuted
                            font.pixelSize: 12
                            font.family: "monospace"
                        }

                        ToolButton {
                            visible: rowHover.hovered || rowRect.isPlaying
                            icon.name: "media-playback-start"
                            ToolTip.visible: hovered
                            ToolTip.text: "立即播放"
                            onClicked: controller.playFile(rowRect.path)
                        }

                        ToolButton {
                            id: plMenuBtn
                            visible: rowHover.hovered && controller.playlistsModel.count > 0
                            icon.name: "list-add"
                            ToolTip.visible: hovered
                            ToolTip.text: "添加到歌单"
                            onClicked: addToPlaylistMenu.popup()

                            Menu {
                                id: addToPlaylistMenu
                                Repeater {
                                    model: controller.playlistsModel
                                    delegate: MenuItem {
                                        required property var playlistId
                                        required property string name
                                        text: name
                                        onTriggered: controller.addSongToPlaylist(playlistId, rowRect.path)
                                    }
                                }
                            }
                        }

                        ToolButton {
                            visible: rowHover.hovered
                            icon.name: "edit-delete"
                            ToolTip.visible: hovered
                            ToolTip.text: "从队列移除"
                            onClicked: controller.removeFromQueue(rowRect.path)
                        }
                    }
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                visible: controller.queueModel.filteredCount === 0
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
                    text: controller.queueModel.totalCount === 0 ? "队列为空" : "没有匹配的曲目"
                    color: theme.textSecondary
                    font.pixelSize: 15
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "从曲库点播，或直接拖入音频文件"
                    color: theme.textMuted
                    font.pixelSize: 12
                }
            }
        }
    }
}
