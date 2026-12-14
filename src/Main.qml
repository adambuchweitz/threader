import Threader 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1080
    height: 760
    minimumWidth: 700
    minimumHeight: 460
    visible: true
    title: "Threader"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    Shortcut { sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    property url inspecting: ""
    property var selected: []
    property var history: []
    property var future: []
    readonly property int maxWidth: backend.dimensions.width
    readonly property int totalHeight: backend.dimensions.height
    function arrange() { backend.arrange(selected.map(s => s.url), autoCrop.checked) }
    onSelectedChanged: arrange()
    readonly property color wash: Qt.alpha(theme.foreground, 0.055)
    readonly property color line: Qt.alpha(theme.foreground, 0.14)
    function change(list) {
        history = history.concat([selected])
        future = []
        selected = list
    }
    function position(shot) {
        return selected.findIndex(s => String(s.url) === String(shot.url))
    }
    function toggle(shot) {
        const i = position(shot)
        change(i < 0 ? selected.concat([shot]) : selected.filter((s,j) => i !== j))
    }
    function move(i, delta) {
        const list = selected.slice()
        list.splice(i+delta, 0, list.splice(i,1)[0])
        change(list)
    }
    function output(save) { backend.output(save) }
    Shortcut { sequence: "Ctrl+C"; onActivated: win.output(false) }
    Shortcut { sequence: "Ctrl+S"; onActivated: win.output(true) }
    Shortcut { sequence: "Space"; onActivated: win.output(false) }
    Shortcut { sequence: "1"; enabled: backend.recent.length > 0; onActivated: win.toggle(backend.recent[0]) }
    Shortcut { sequence: "2"; enabled: backend.recent.length > 1; onActivated: win.toggle(backend.recent[1]) }
    Shortcut { sequence: "3"; enabled: backend.recent.length > 2; onActivated: win.toggle(backend.recent[2]) }
    Shortcut { sequence: "4"; enabled: backend.recent.length > 3; onActivated: win.toggle(backend.recent[3]) }
    Shortcut { sequence: "5"; enabled: backend.recent.length > 4; onActivated: win.toggle(backend.recent[4]) }
    Shortcut { sequence: "6"; enabled: backend.recent.length > 5; onActivated: win.toggle(backend.recent[5]) }
    Shortcut { sequence: "7"; enabled: backend.recent.length > 6; onActivated: win.toggle(backend.recent[6]) }
    Shortcut { sequence: "8"; enabled: backend.recent.length > 7; onActivated: win.toggle(backend.recent[7]) }
    Shortcut { sequence: "9"; enabled: backend.recent.length > 8; onActivated: win.toggle(backend.recent[8]) }
    Shortcut { sequence: "0"; enabled: backend.recent.length > 9; onActivated: win.toggle(backend.recent[9]) }
    Shortcut { sequence: "F5"; onActivated: backend.refresh() }
    Shortcut {
        sequence: "Ctrl+Z"
        enabled: win.history.length > 0
        onActivated: {
            win.future = win.future.concat([win.selected])
            win.selected = win.history[win.history.length-1]
            win.history = win.history.slice(0,-1)
        }
    }
    Shortcut {
        sequence: "Ctrl+Shift+Z"
        enabled: win.future.length > 0
        onActivated: {
            win.history = win.history.concat([win.selected])
            win.selected = win.future[win.future.length-1]
            win.future = win.future.slice(0,-1)
        }
    }

    component ActionButton: AbstractButton {
        id: btn
        property bool primary: false
        implicitHeight: 36
        implicitWidth: Math.max(32, caption.implicitWidth + 24)
        opacity: enabled ? 1 : 0.38
        background: Rectangle {
            color: btn.primary ? theme.accent : btn.hovered ? win.line : win.wash
            border.color: btn.visualFocus ? theme.accent : "transparent"
            radius: theme.radius
            opacity: btn.down ? 0.65 : 1
        }
        contentItem: Label {
            id: caption
            text: btn.text
            color: btn.primary ? theme.accentForeground : theme.foreground
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            spacing: 10
            Image { source: "qrc:/threader.svg"; sourceSize: Qt.size(32,32) }
            Label { text: "Threader"; font.pixelSize: 21; font.bold: true }
            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignRight
                opacity: 0.7
                text: win.totalHeight ? win.maxWidth + " × " + win.totalHeight + " px" : ""
            }
            ActionButton { text: "?"; onClicked: help.open() }
            ActionButton {
                text: qsTr("Save PNG")
                enabled: win.totalHeight > 0 && !backend.busy
                onClicked: win.output(true)
            }
            ActionButton {
                text: backend.busy ? "…" : qsTr("Copy image")
                primary: true
                enabled: win.totalHeight > 0 && !backend.busy
                onClicked: win.output(false)
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: win.line }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            ColumnLayout {
                Layout.preferredWidth: Math.min(460, win.width * 0.41)
                Layout.maximumWidth: Math.min(460, win.width * 0.41)
                Layout.fillHeight: true
                Layout.margins: 16
                spacing: 12
                RowLayout {
                    Label { text: qsTr("Recent screenshots"); font.bold: true; Layout.fillWidth: true }
                    ActionButton { text: "↻"; Accessible.name: qsTr("Refresh"); onClicked: backend.refresh() }
                }
                GridLayout {
                    columns: 2
                    columnSpacing: 10
                    rowSpacing: 10
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Repeater {
                        model: 10
                        delegate: AbstractButton {
                            id: tile
                            required property int index
                            objectName: "shot" + index
                            readonly property var shot: backend.recent[index] || null
                            readonly property int order: shot ? win.position(shot) : -1
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.preferredHeight: 1
                            enabled: !!shot
                            opacity: shot ? 1 : 0
                            onClicked: win.toggle(shot)
                            MouseArea {
                                anchors.fill: parent
                                acceptedButtons: Qt.RightButton
                                onPressed: win.inspecting = tile.shot.url
                                onReleased: win.inspecting = ""
                                onCanceled: win.inspecting = ""
                            }
                            ToolTip.delay: 650
                            ToolTip.visible: hovered && !win.inspecting.toString()
                            ToolTip.text: qsTr("Hold right click to enlarge")
                            background: Rectangle {
                                color: tile.hovered ? win.line : win.wash
                                radius: theme.radius
                                border.width: tile.order >= 0 || tile.visualFocus ? 2 : 1
                                border.color: border.width === 2 ? theme.accent : win.line
                            }
                            Image {
                                anchors.fill: parent
                                anchors.margins: 5
                                anchors.bottomMargin: 23
                                source: tile.shot ? tile.shot.url : ""
                                asynchronous: true
                                sourceSize.width: 440
                                fillMode: Image.PreserveAspectFit
                            }
                            Label {
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 5
                                anchors.horizontalCenter: parent.horizontalCenter
                                font.pixelSize: 11
                                text: tile.shot ? Qt.formatDateTime(tile.shot.date,"MMM d  ·  HH:mm:ss") : ""
                            }
                            Rectangle {
                                visible: tile.order >= 0
                                anchors { top: parent.top; right: parent.right; margins: 6 }
                                width: 24; height: 24; radius: 12
                                color: theme.accent
                                Label { anchors.centerIn: parent; color: theme.accentForeground; font.bold: true; text: tile.order+1 }
                            }
                        }
                    }
                }
                Label {
                    visible: !backend.recent.length
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: qsTr("No images in Pictures/Screenshots")
                }
            }
            Rectangle { implicitWidth: 1; Layout.fillHeight: true; color: win.line }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: win.wash
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12
                    RowLayout {
                        Label { text: qsTr("Thread") + "  ·  " + win.selected.length; font.bold: true; Layout.fillWidth: true }
                        ActionButton { text: qsTr("Reverse"); enabled: win.selected.length > 1; onClicked: win.change(win.selected.slice().reverse()) }
                        ActionButton { text: qsTr("Clear"); enabled: win.selected.length > 0; onClicked: win.change([]) }
                    }
                    CheckBox {
                        id: autoCrop
                        objectName: "autoCrop"
                        text: qsTr("Auto crop")
                        checked: true
                        onToggled: win.arrange()
                    }
                    Flickable {
                        id: preview
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentHeight: Math.max(height, stack.height)
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}
                        Column {
                            id: stack
                            width: preview.width
                            Repeater {
                                model: backend.rows
                                delegate: Item {
                                    id: row
                                    required property var modelData
                                    required property int index
                                    readonly property real ratio: Math.min(1, (width-88)/Math.max(1,win.maxWidth))
                                    width: stack.width
                                    height: modelData.slice.height * ratio
                                    ThreadSlice {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: row.modelData.slice.width * row.ratio
                                        height: parent.height
                                        image: row.modelData.image
                                        slice: row.modelData.slice
                                    }
                                    Label { x: 6; anchors.verticalCenter: parent.verticalCenter; text: row.index+1; font.bold: true }
                                    Column {
                                        anchors.right: parent.right
                                        anchors.rightMargin: 6
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: row.height >= 62
                                        spacing: 2
                                        ActionButton { width: 30; height: 28; text: "↑"; enabled: row.index > 0; onClicked: win.move(row.index,-1) }
                                        ActionButton { width: 30; height: 28; text: "↓"; enabled: row.index < win.selected.length-1; onClicked: win.move(row.index,1) }
                                    }
                                }
                            }
                        }
                        Column {
                            visible: !win.selected.length
                            anchors.centerIn: parent
                            width: parent.width - 20
                            spacing: 10
                            Image { source: "qrc:/threader.svg"; sourceSize: Qt.size(56,56); anchors.horizontalCenter: parent.horizontalCenter }
                            Label { text: qsTr("Select screenshots in reading order"); width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; font.bold: true }
                            Label { text: qsTr("Click again to remove one."); width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; opacity: 0.7 }
                        }
                    }
                }
            }
        }
    }
    Rectangle {
        anchors.fill: parent
        visible: win.inspecting.toString().length > 0
        color: "#dd101015"
        Image {
            anchors.fill: parent
            anchors.margins: 24
            source: win.inspecting
            asynchronous: true
            fillMode: Image.PreserveAspectFit
        }
    }
    Connections {
        target: backend
        function onMessage(text) { notice.text = text; timeout.restart() }
    }
    Label {
        id: notice
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        visible: text.length > 0
        width: Math.min(implicitWidth,win.width-32)
        wrapMode: Text.WrapAnywhere
        padding: 12
        color: theme.background
        background: Rectangle { color: theme.foreground; radius: theme.radius }
        Timer { id: timeout; interval: 4000; onTriggered: notice.text = "" }
    }
    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "1–9, 0", action: qsTr("Recent screenshots") },
                    { keys: "Space, Ctrl+C", action: qsTr("Copy image") },
                    { keys: "Ctrl+S", action: qsTr("Save PNG") },
                    { keys: "Ctrl+Z", action: qsTr("Undo") },
                    { keys: "Ctrl+Shift+Z", action: qsTr("Redo") },
                    { keys: "F5", action: qsTr("Refresh") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 110
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
