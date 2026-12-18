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

    FolderDialog {
        id: addFolderDialog
        title: "添加音乐目录到曲库"
        onAccepted: controller.addLibraryUrl(selectedFolder)
    }

    Rectangle {
        anchors.fill: parent
        color: theme.windowBg
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        // ── Header & Actions ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            ColumnLayout {
                spacing: 2
                Label {
                    text: "音乐曲库"
                    color: theme.textPrimary
                    font.pixelSize: 22
                    font.weight: Font.Bold
                }
                Label {
                    text: controller.libraryArtists.length + " 位艺术家 · " +
                          controller.libraryPaths.length + " 个曲库目录"
                    color: theme.textMuted
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            TextField {
                id: searchField
                Layout.preferredWidth: 260
                placeholderText: "FTS5 全文搜索 (标题/歌手/专辑/流派)…"
                onTextChanged: {
                    if (text.trim().length === 0) {
                        controller.clearLibrarySearch()
                    } else {
                        searchDebounce.restart()
                    }
                }
                onAccepted: controller.searchLibrary(text)
            }

            Timer {
                id: searchDebounce
                interval: 220
                onTriggered: controller.searchLibrary(searchField.text)
            }

            Button {
                text: "添加目录…"
                icon.name: "folder-add"
                onClicked: addFolderDialog.open()
            }

            Button {
                text: "重新索引"
                icon.name: "view-refresh"
                enabled: !controller.scanning
                onClicked: controller.indexLibrary()
            }
        }

        // ── Scan Progress Banner ──
        Rectangle {
            Layout.fillWidth: true
            visible: controller.scanning
            implicitHeight: 42
            radius: 10
            color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.14)
            border.color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.35)
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 10

                BusyIndicator {
                    implicitWidth: 20
                    implicitHeight: 20
                    running: controller.scanning
                }

                Label {
                    Layout.fillWidth: true
                    text: "正在扫描曲库… 已检查 " + controller.scanScanned + " 个文件，更新 " +
                          controller.scanChangedCount + " 首"
                    color: theme.textPrimary
                    font.pixelSize: 12
                }

                Button {
                    text: "取消扫描"
                    onClicked: controller.cancelScan()
                }
            }
        }

        // ── Indexed Folder Chips ──
        Flow {
            Layout.fillWidth: true
            spacing: 8
            visible: controller.libraryPaths.length > 0

            Repeater {
                model: controller.libraryPaths
                delegate: Rectangle {
                    required property string modelData
                    radius: 12
                    color: theme.surfaceBg
                    border.color: theme.borderColor
                    border.width: 1
                    implicitWidth: pathRow.implicitWidth + 16
                    implicitHeight: 26

                    RowLayout {
                        id: pathRow
                        anchors.centerIn: parent
                        spacing: 6

                        Kirigami.Icon {
                            implicitWidth: 14
                            implicitHeight: 14
                            source: "folder-music"
                            color: theme.accent
                        }
                        Label {
                            text: modelData
                            color: theme.textSecondary
                            font.pixelSize: 11
                        }
                        ToolButton {
                            implicitWidth: 18
                            implicitHeight: 18
                            padding: 0
                            ToolTip.visible: hovered
                            ToolTip.text: "从曲库移除此路径"
                            contentItem: Kirigami.Icon {
                                implicitWidth: 12
                                implicitHeight: 12
                                source: "window-close"
                                color: theme.textMuted
                            }
                            onClicked: controller.removeLibraryPath(modelData)
                        }
                    }
                }
            }
        }

        // ── Search Results Mode ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: controller.librarySearchQuery.length > 0
            radius: 14
            color: theme.surfaceBg
            border.color: theme.borderColor
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "搜索「" + controller.librarySearchQuery + "」找到 " +
                              controller.searchResultsModel.count + " 首"
                        color: theme.textSecondary
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                    Item { Layout.fillWidth: true }
                    ToolButton {
                        text: "返回浏览"
                        onClicked: {
                            searchField.text = ""
                            controller.clearLibrarySearch()
                        }
                    }
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: controller.searchResultsModel
                    clip: true
                    spacing: 4
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Rectangle {
                        id: searchRow
                        required property string path
                        required property string title
                        required property string artist
                        width: ListView.view.width
                        height: 48
                        radius: 8
                        color: searchHover.hovered ? theme.surfaceHover : "transparent"

                        HoverHandler { id: searchHover }

                        MouseArea {
                            anchors.fill: parent
                            onDoubleClicked: controller.playFile(searchRow.path)
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Label {
                                    Layout.fillWidth: true
                                    text: searchRow.title
                                    color: theme.textPrimary
                                    font.pixelSize: 13
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: searchRow.artist.length > 0 ? searchRow.artist : "Unknown Artist"
                                    color: theme.textMuted
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }

                            ToolButton {
                                visible: searchHover.hovered
                                icon.name: "media-playback-start"
                                ToolTip.visible: hovered
                                ToolTip.text: "播放"
                                onClicked: controller.playFile(searchRow.path)
                            }
                            ToolButton {
                                visible: searchHover.hovered
                                icon.name: "media-playlist-append"
                                ToolTip.visible: hovered
                                ToolTip.text: "加入队列"
                                onClicked: {
                                    controller.enqueueFile(searchRow.path)
                                    controller.showToast("已加入队列：" + searchRow.title)
                                }
                            }
                        }
                    }
                }
            }
        }

        // ── 3-Column Browser: Artists → Albums → Tracks ──
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: controller.librarySearchQuery.length === 0
            spacing: 12

            // Column 1: Artists
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Label {
                        text: "艺术家"
                        color: theme.textMuted
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        Layout.leftMargin: 6
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: controller.libraryArtists
                        clip: true
                        spacing: 3
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            required property string modelData
                            readonly property bool selected: modelData === controller.selectedArtist
                            width: ListView.view.width
                            height: 36
                            radius: 8
                            color: selected
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                       : (artHover.hovered ? theme.surfaceHover : "transparent")

                            HoverHandler { id: artHover }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: controller.selectArtist(modelData)
                            }

                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                verticalAlignment: Text.AlignVCenter
                                text: modelData
                                color: selected ? theme.accent : theme.textPrimary
                                font.pixelSize: 13
                                font.weight: selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            // Column 2: Albums
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Label {
                        text: "专辑"
                        color: theme.textMuted
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        Layout.leftMargin: 6
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: controller.libraryAlbums
                        clip: true
                        spacing: 3
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            required property string modelData
                            readonly property bool selected: modelData === controller.selectedAlbum
                            width: ListView.view.width
                            height: 36
                            radius: 8
                            color: selected
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                       : (albHover.hovered ? theme.surfaceHover : "transparent")

                            HoverHandler { id: albHover }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: controller.selectAlbum(controller.selectedArtist, modelData)
                            }

                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                verticalAlignment: Text.AlignVCenter
                                text: modelData
                                color: selected ? theme.accent : theme.textPrimary
                                font.pixelSize: 13
                                font.weight: selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            // Column 3: Tracks
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1.5
                Layout.fillHeight: true
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    Label {
                        text: "曲目"
                        color: theme.textMuted
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        Layout.leftMargin: 6
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: controller.libraryTracksModel
                        clip: true
                        spacing: 3
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            id: trackRow
                            required property int index
                            required property string path
                            required property string title
                            width: ListView.view.width
                            height: 42
                            radius: 8
                            color: trHover.hovered ? theme.surfaceHover : "transparent"

                            HoverHandler { id: trHover }

                            MouseArea {
                                anchors.fill: parent
                                onDoubleClicked: controller.playFile(trackRow.path)
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 6
                                spacing: 8

                                Label {
                                    text: (trackRow.index + 1).toString()
                                    color: theme.textMuted
                                    font.pixelSize: 11
                                    Layout.preferredWidth: 22
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: trackRow.title
                                    color: theme.textPrimary
                                    font.pixelSize: 13
                                    elide: Text.ElideRight
                                }

                                ToolButton {
                                    visible: trHover.hovered
                                    icon.name: "media-playback-start"
                                    ToolTip.visible: hovered
                                    ToolTip.text: "播放"
                                    onClicked: controller.playFile(trackRow.path)
                                }

                                ToolButton {
                                    visible: trHover.hovered
                                    icon.name: "media-playlist-append"
                                    ToolTip.visible: hovered
                                    ToolTip.text: "加入队列"
                                    onClicked: {
                                        controller.enqueueFile(trackRow.path)
                                        controller.showToast("已加入队列：" + trackRow.title)
                                    }
                                }

                                ToolButton {
                                    visible: trHover.hovered && controller.playlistsModel.count > 0
                                    icon.name: "list-add"
                                    ToolTip.visible: hovered
                                    ToolTip.text: "添加到歌单"
                                    onClicked: libAddMenu.popup()

                                    Menu {
                                        id: libAddMenu
                                        Repeater {
                                            model: controller.playlistsModel
                                            delegate: MenuItem {
                                                required property var playlistId
                                                required property string name
                                                text: name
                                                onTriggered: controller.addSongToPlaylist(playlistId, trackRow.path)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
