import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: root

    Rectangle {
        anchors.fill: parent
        color: theme.windowBg
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.min(parent.width - 48, 760)
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 18

            Item { Layout.preferredHeight: 8 }

            Label {
                text: "设置"
                color: theme.textPrimary
                font.pixelSize: 22
                font.weight: Font.Bold
            }

            // ── Appearance Card ──
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: appearanceCol.implicitHeight + 32
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1

                ColumnLayout {
                    id: appearanceCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 14

                    Label {
                        text: "外观与主题"
                        color: theme.textPrimary
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: 10
                        rowSpacing: 10

                        Repeater {
                            model: theme.availableThemes
                            delegate: Rectangle {
                                id: themeCard
                                required property var modelData
                                readonly property bool selected: theme.themeId === modelData.id
                                Layout.fillWidth: true
                                implicitHeight: 46
                                radius: 10
                                color: selected
                                           ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                                           : theme.windowBg
                                border.color: selected ? theme.accent : theme.borderColor
                                border.width: selected ? 2 : 1

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: controller.setTheme(themeCard.modelData.id)
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 10

                                    Rectangle {
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: themeCard.modelData.bg
                                        border.color: themeCard.modelData.accent
                                        border.width: 3
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: themeCard.modelData.label
                                        color: selected ? theme.accent : theme.textPrimary
                                        font.pixelSize: 12
                                        font.weight: selected ? Font.DemiBold : Font.Normal
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: "专辑封面环境光背景"
                                color: theme.textPrimary
                                font.pixelSize: 13
                            }
                            Label {
                                text: "在正在播放与歌词视图下渲染柔和的封面模糊光晕"
                                color: theme.textMuted
                                font.pixelSize: 11
                            }
                        }
                        Switch {
                            checked: theme.ambientBackdrop
                            onToggled: controller.setAmbientBackdrop(checked)
                        }
                    }
                }
            }

            // ── Visualizer Card ──
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: visCol.implicitHeight + 32
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1

                ColumnLayout {
                    id: visCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 14

                    Label {
                        text: "频谱可视化（实时同步到后台引擎）"
                        color: theme.textPrimary
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: "频谱柱数量：" + controller.visualizerNumBars
                            color: theme.textSecondary
                            font.pixelSize: 13
                        }
                        RowLayout {
                            spacing: 6
                            Repeater {
                                model: [16, 24, 32, 48, 64]
                                delegate: Button {
                                    required property int modelData
                                    text: modelData.toString()
                                    checkable: true
                                    checked: controller.visualizerNumBars === modelData
                                    onClicked: controller.setVisualizerParams(
                                                   modelData, controller.visualizerSmoothing)
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: "平滑系数：" + controller.visualizerSmoothing.toFixed(2)
                            color: theme.textSecondary
                            font.pixelSize: 13
                            Layout.preferredWidth: 140
                        }
                        Slider {
                            id: smoothSlider
                            Layout.fillWidth: true
                            from: 0.10
                            to: 0.80
                            stepSize: 0.05
                            value: controller.visualizerSmoothing
                            onMoved: controller.setVisualizerParams(
                                         controller.visualizerNumBars, value)
                        }
                    }
                }
            }

            // ── Playback & Daemon Card ──
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: playCol.implicitHeight + 32
                radius: 14
                color: theme.surfaceBg
                border.color: theme.borderColor
                border.width: 1

                ColumnLayout {
                    id: playCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 14

                    Label {
                        text: "播放与后台进程"
                        color: theme.textPrimary
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: "快进 / 快退步长：" + controller.seekStepSecs + " 秒"
                            color: theme.textSecondary
                            font.pixelSize: 13
                        }
                        RowLayout {
                            spacing: 6
                            Repeater {
                                model: [3, 5, 10, 15, 30]
                                delegate: Button {
                                    required property int modelData
                                    text: modelData + "s"
                                    checkable: true
                                    checked: controller.seekStepSecs === modelData
                                    onClicked: controller.setSeekStepSecs(modelData)
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: theme.borderColor
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: controller.connected
                                          ? ("后台播放引擎运行中（PID " + controller.daemonPid + "）")
                                          : "正在连接后台播放引擎…"
                                color: controller.connected ? theme.success : theme.warning
                                font.pixelSize: 13
                                font.weight: Font.Medium
                            }
                            Label {
                                text: "直接关闭窗口（Ctrl+Q）仅退出界面，音乐会在后台与 MPRIS2 托盘继续播放。"
                                color: theme.textMuted
                                font.pixelSize: 11
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }

                        Button {
                            text: "停止播放并退出后台"
                            icon.name: "application-exit"
                            onClicked: controller.shutdownDaemon()
                        }
                    }
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
