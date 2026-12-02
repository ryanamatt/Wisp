// qml/ThemeSwitcher/ThemeSwitcher.qml

import Quickshell
import Quickshell.Io
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Effects
import "../Colors"
import "../IpcState"
import "../Config"

PanelWindow {
    id: window

    property var wallpapers: []
    property var pendingCommand: null
    property int focusedIndex: 0

    anchors { top: true; bottom: true; left: true; right: true }
    color: "transparent"
    focusable: true

    // Starts closed by default, opens only when IPC command triggers it
    visible: IpcState.themeSwitcher.isOpen

    function applyWallpaper(cmd) {
        if (wallpaperProcess.running) {
            pendingCommand = cmd
            return
        }
        wallpaperProcess.command = cmd
        wallpaperProcess.running = true
    }

    // Builds the change_wallpaper.sh command for a given image path.
    // Shared by manual selection and the shuffle timer.
    function buildWallpaperCommand(path) {
        let shareDir = Quickshell.env("WISP_SHARE_DIR") || "/usr/share/wisp"
        let scriptPath = shareDir + "/scripts/change_wallpaper.sh"
        let cmd = ["bash", scriptPath]
        if (Config.runMatugen) cmd.push("-m")
        cmd.push(path)
        return cmd
    }

    // Shuffle timer: only runs while Config.shuffleWallpaper is true and the
    // interval is above zero. Config.shuffleWallpaperTimeMin is in minutes.
    Timer {
        id: shuffleTimer
        interval: Math.max(1, Config.shuffleWallpaperTimeMin) * 60 * 1000
        repeat: true
        running: Config.shuffleWallpaper && Config.shuffleWallpaperTimeMin > 0
        onTriggered: {
            // Skip this tick if the previous pick is still in flight
            if (shufflePickProcess.running) return
            shufflePickProcess.running = true
        }
    }

    // Picks one random wallpaper straight from disk, so shuffling works even
    // when the switcher is closed and the wallpaper list has not been loaded.
    Process {
        id: shufflePickProcess
        command: ["bash", "-c",
            "find \"$1\" -maxdepth 1 -type f \\( -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.png' -o -iname '*.webp' -o -iname '*.gif' \\) | shuf -n 1",
            "_", Config.wallpaperDirectory]
        stdout: SplitParser {
            onRead: data => {
                let path = data.trim()
                if (path !== "") {
                    window.applyWallpaper(window.buildWallpaperCommand(path))
                }
            }
        }
    }

    // Process to run the wallpaper change script
    Process {
        id: wallpaperProcess
        command: []
        onRunningChanged: {
            if (!running && window.pendingCommand) {
                command = window.pendingCommand
                window.pendingCommand = null
                running = true
            }
        }
    }

    Process {
        id: listWallpapersProcess
        command: ["bash", "-c",
            "find \"$1\" -maxdepth 1 -type f \\( -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.png' -o -iname '*.webp' -o -iname '*.gif' \\) | sort",
            "_", Config.wallpaperDirectory]
        stdout: SplitParser {
            onRead: data => {
                if (data.trim() !== "") {
                    window.wallpapers.push(data.trim())
                    wallpaperModel.append({ filePath: data.trim(), isRandom: false })
                }
            }
        }
        onStarted: {
            window.wallpapers = []
            wallpaperModel.clear()
            wallpaperModel.append({ filePath: "", isRandom: true })
        }
    }

    ListModel {
        id: wallpaperModel
    }

    onVisibleChanged: {
        if (visible) {
            listWallpapersProcess.running = true
            focusedIndex = 0
            focusScope.forceActiveFocus()
        }
    }

    FocusScope {
        id: focusScope
        anchors.fill: parent
        focus: true

        Keys.onEscapePressed: IpcState.themeSwitcher.close()

        Keys.onReturnPressed: {
            confirmSelection()
        }
        Keys.onEnterPressed: {
            confirmSelection()
        }

        function confirmSelection() {
            if (wallpaperModel.count > 0 && focusedIndex >= 0 && focusedIndex < wallpaperModel.count) {
                let entry = wallpaperModel.get(focusedIndex)
                let path

                if (entry.isRandom) {
                    if (window.wallpapers.length === 0) return
                    let randomIdx = Math.floor(Math.random() * window.wallpapers.length)
                    path = window.wallpapers[randomIdx]
                } else {
                    path = entry.filePath
                }

                window.applyWallpaper(window.buildWallpaperCommand(path))
                // Manual pick resets the countdown so shuffle doesn't fire right after
                if (shuffleTimer.running) shuffleTimer.restart()
                IpcState.themeSwitcher.close()
            }
        }

        // Dim Screen behind
        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(Colors.colors.surfaceAlt.r, Colors.colors.surfaceAlt.g, Colors.colors.surfaceAlt.b, 0.2)

            MouseArea {
                anchors.fill: parent
                onClicked: IpcState.themeSwitcher.close()
            }
        }

        Rectangle {
            id: winRect
            anchors.centerIn: parent
            width: Math.min(840, parent.width - 80)
            height: Math.min(360, parent.height - 80)
            radius: width / 8
            color: Colors.colors.background
            border.color: Colors.colors.border
            border.width: 2

            // Swallow clicks so the dim screen's MouseArea doesn't see them
            MouseArea {
                anchors.fill: parent
                onClicked: (mouse) => mouse.accepted = true
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 15

                Text {
                    text: "Select Wallpaper"
                    color: Colors.colors.foreground
                    font.pixelSize: 18
                    font.family: Config.font
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }

                // Horizontal Gallery View showing roughly 5 items at a time
                ListView {
                    id: listView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    orientation: ListView.Horizontal
                    model: wallpaperModel
                    spacing: 10
                    clip: true
                    focus: true

                    currentIndex: window.focusedIndex

                    Keys.onLeftPressed: {
                        if (count > 0) {
                            window.focusedIndex = (window.focusedIndex - 1 + count) % count
                            listView.positionViewAtIndex(window.focusedIndex, ListView.Contain)
                        }
                    }
                    Keys.onRightPressed: {
                        if (count > 0) {
                            window.focusedIndex = (window.focusedIndex + 1) % count
                            listView.positionViewAtIndex(window.focusedIndex, ListView.Contain)
                        }
                    }

                    // Allow mouse wheel scrolling and clicking items directly
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        width: 130
                        height: listView.height

                        readonly property bool isFocused: index === window.focusedIndex

                        Rectangle {
                            id: cardRect
                            anchors.fill: parent
                            radius: width / 4
                            color: Colors.colors.surface
                            border.color: isFocused ? Colors.colors.accent : Colors.colors.borderSoft
                            border.width: isFocused ? 3 : 1

                            // Focused card "pops" up with a springy overshoot
                            // while the others settle slightly smaller
                            scale: isFocused ? 1.0 : 0.92
                            Behavior on scale {
                                NumberAnimation {
                                    duration: 280
                                    easing.type: Easing.OutBack
                                    easing.overshoot: 2.0
                                }
                            }
                            Behavior on border.color {
                                ColorAnimation { duration: 200 }
                            }
                            Behavior on border.width {
                                NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
                            }

                            // Container for the masked image
                            Item {
                                anchors.fill: parent
                                anchors.margins: 4
                                visible: !isRandom

                                // The source image (must be hidden so MultiEffect renders it)
                                Image {
                                    id: wallpaperImage
                                    anchors.fill: parent
                                    source: filePath ? "file://" + filePath : ""
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    cache: true
                                    sourceSize.height: 400
                                    visible: false
                                }

                                // The mask source (must be a separate sibling with layer enabled)
                                Rectangle {
                                    id: maskRect
                                    anchors.fill: parent
                                    radius: cardRect.radius - 4
                                    color: "white"
                                    visible: false
                                    layer.enabled: true
                                }

                                // The MultiEffect combining them
                                MultiEffect {
                                    anchors.fill: parent
                                    source: wallpaperImage
                                    maskEnabled: true
                                    maskSource: maskRect

                                    // Unfocused wallpapers are muted; the focused one blooms into full color
                                    saturation: isFocused ? 0.0 : -0.15
                                    brightness: isFocused ? 0.0 : -0.05
                                    Behavior on saturation {
                                        NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
                                    }
                                    Behavior on brightness {
                                        NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
                                    }
                                }
                            }

                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: 6
                                visible: isRandom === true

                                Text {
                                    text: "🎲"
                                    font.pixelSize: 32
                                    font.family: Config.font
                                    Layout.alignment: Qt.AlignHCenter
                                }
                                Text {
                                    text: "Random"
                                    color: Colors.colors.foreground
                                    font.pixelSize: 13
                                    font.family: Config.font
                                    font.bold: true
                                    Layout.alignment: Qt.AlignHCenter
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    window.focusedIndex = index
                                    focusScope.confirmSelection()
                                }
                            }
                        }
                    }
                }

                Text {
                    text: "Use ← / → arrows to navigate (wraps around), Enter to confirm, Esc to close"
                    color: Colors.colors.foregroundMuted
                    font.pixelSize: 12
                    font.family: Config.font
                    Layout.alignment: Qt.AlignHCenter
                }
            }
        }
    }
}
