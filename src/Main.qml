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
    readonly property bool themed: Qt.platform.os === "linux" && theme.available
    readonly property color panel: themed ? theme.background : "#ffffff"
    readonly property color ink: themed ? theme.foreground : "#172235"
    readonly property color accent: themed ? theme.accent : "#1962f6"
    readonly property color accentText: themed ? theme.accentForeground : "white"
    function alpha(c, opacity) { return Qt.rgba(c.r, c.g, c.b, opacity) }
    function shade(c, opacity) { return Qt.tint(panel, alpha(c, opacity)) }
    readonly property color muted: themed ? shade(ink, 0.78) : "#586579"
    readonly property color line: themed ? shade(ink, 0.22) : "#dce2ec"
    readonly property color disabledInk: themed ? shade(ink, 0.48) : "#b1b9c6"
    readonly property color canvasColor: themed ? shade(ink, 0.055) : "#eef3f9"
    readonly property color dots: themed ? shade(ink, 0.22) : "#cad6e6"
    readonly property color selectedTile: themed ? shade(accent, 0.22) : "#dfebff"
    readonly property color hoveredTile: themed ? shade(ink, 0.10) : "#eaf0fa"
    readonly property color includedTile: themed ? shade(accent, 0.08) : "#f5f7fb"
    readonly property bool compact: width < 940
    readonly property bool narrow: width < 800
    FontLoader { id: geist; source: "qrc:/fonts/Geist-Variable.ttf" }
    FontLoader { id: mono; source: "qrc:/fonts/GeistMono-Variable.ttf" }
    font.family: geist.name
    font.pixelSize: 14
    color: win.panel
    Material.theme: themed && !theme.light ? Material.Dark : Material.Light
    Material.foreground: ink
    Material.background: panel
    Material.accent: accent
    property string activeUrl: ""
    readonly property int activeIndex: selected.findIndex(s => String(s.url) === activeUrl)
    function activate(i) { activeUrl = i >= 0 && i < selected.length ? String(selected[i].url) : "" }
    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    Shortcut { sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    property url inspecting: ""
    property var selected: []
    property var history: []
    property var future: []
    readonly property int maxWidth: backend.dimensions.width
    readonly property int totalHeight: backend.dimensions.height
    function arrange() { backend.arrange(selected.map(s => s.url), autoCrop.checked, merge.checked) }
    onSelectedChanged: {
        if (settle.running) preview.resetDrag()
        if (activeIndex < 0) activate(selected.length-1)
        arrange()
    }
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
        if (i < 0) activeUrl = String(shot.url)
        change(i < 0 ? selected.concat([shot]) : selected.filter((s,j) => i !== j))
    }
    function move(i, delta) {
        activate(i)
        const list = selected.slice()
        list.splice(i+delta, 0, list.splice(i,1)[0])
        change(list)
    }
    function output(save) { if (!preview.reordering) backend.output(save) }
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
        id: undoKey
        sequence: "Ctrl+Z"
        enabled: win.history.length > 0
        onActivated: {
            win.future = win.future.concat([win.selected])
            win.selected = win.history[win.history.length-1]
            win.history = win.history.slice(0,-1)
        }
    }
    Shortcut {
        id: redoKey
        sequence: "Ctrl+Shift+Z"
        enabled: win.future.length > 0
        onActivated: {
            win.history = win.history.concat([win.selected])
            win.selected = win.future[win.future.length-1]
            win.future = win.future.slice(0,-1)
        }
    }

    component Action: Button {
        id: action
        property string symbol
        property string hint
        property color tint: win.ink
        property color surface: "transparent"
        property bool outlined: false
        property int glyph: 18
        implicitWidth: Math.max(32,implicitContentWidth + (text ? 16 : 0))
        implicitHeight: 32
        padding: 0
        leftPadding: 0
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0
        topInset: 0
        bottomInset: 0
        spacing: 9
        flat: true
        font.family: geist.name
        font.pixelSize: 14
        font.weight: Font.DemiBold
        icon.source: symbol ? "qrc:/icons/" + symbol + ".svg" : ""
        icon.width: glyph
        icon.height: glyph
        icon.color: enabled ? tint : win.disabledInk
        Material.foreground: enabled ? tint : win.disabledInk
        Accessible.name: hint || text
        ToolTip.text: hint
        ToolTip.delay: 550
        ToolTip.visible: hovered && !!hint
        background: Rectangle {
            radius: 10
            color: action.surface
            border.color: action.visualFocus ? win.accent : action.outlined ? win.line : "transparent"
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: win.themed ? win.alpha(action.tint, action.down ? 0.13 : action.hovered ? 0.07 : 0)
                                  : action.down ? "#210d2750" : action.hovered ? "#100d2750" : "transparent"
            }
        }
    }

    component Toggle: AbstractButton {
        id: toggle
        checkable: true
        checked: true
        implicitHeight: 32
        implicitWidth: label.implicitWidth + 53
        onToggled: win.arrange()
        contentItem: Row {
            spacing: 18
            Label { id: label; text: toggle.text; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 14 }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 35; height: 21; radius: 11
                color: toggle.checked ? win.accent : win.themed ? win.disabledInk : "#a0acbe"
                border.color: toggle.visualFocus ? win.ink : "transparent"
                Rectangle {
                    x: toggle.checked ? 17 : 3; y: 3; width: 15; height: 15; radius: 8
                    color: toggle.checked ? win.accentText : win.panel
                    Behavior on x { NumberAnimation { duration: 100 } }
                }
            }
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            id: toolbar
            anchors { left: parent.left; right: parent.right; margins: win.compact ? 12 : 24 }
            height: 72
            spacing: win.compact ? 5 : 12
            Image { source: "qrc:/threader.svg"; sourceSize: Qt.size(32,32) }
            Label { text: "Threader"; font.pixelSize: 23; font.bold: true; visible: !win.narrow }
            Rectangle { Layout.leftMargin: 12; Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: win.line }
            Action { objectName: "undo"; symbol: "undo-2"; glyph: 20; hint: qsTr("Undo"); enabled: undoKey.enabled; onClicked: undoKey.activated() }
            Action { objectName: "redo"; symbol: "redo-2"; glyph: 20; hint: qsTr("Redo"); enabled: redoKey.enabled; onClicked: redoKey.activated() }
            Action { symbol: "keyboard"; glyph: 22; tint: win.muted; Layout.leftMargin: 10; hint: qsTr("Show or hide the shortcuts"); onClicked: help.open() }
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.rightMargin: win.compact ? 0 : 26
                font.family: mono.name; font.pixelSize: 13
                color: win.muted
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignRight
                text: win.totalHeight ? win.maxWidth + " × " + win.totalHeight + " px" : ""
            }
            Action {
                text: qsTr("Save PNG"); symbol: "download"; outlined: true
                Layout.preferredWidth: Math.max(122,implicitWidth); Layout.preferredHeight: 40
                enabled: win.totalHeight > 0 && !backend.busy && !preview.reordering
                onClicked: win.output(true)
            }
            Action {
                text: qsTr("Copy image"); symbol: "copy"; tint: win.accentText
                surface: enabled ? win.accent : win.line
                Layout.preferredWidth: Math.max(143,implicitWidth); Layout.preferredHeight: 40
                enabled: win.totalHeight > 0 && !backend.busy && !preview.reordering
                onClicked: win.output(false)
            }
        }
        Rectangle { y: 72; width: parent.width; height: 1; color: win.line }
        Item {
            id: sidebar
            anchors { top: toolbar.bottom; bottom: parent.bottom; left: parent.left }
            width: 200
            Label {
                x: 14; y: 20; width: 151; height: 20
                text: qsTr("Recent screenshots")
                font.pixelSize: 15; font.bold: true
                fontSizeMode: Text.HorizontalFit; minimumPixelSize: 11
                verticalAlignment: Text.AlignVCenter
            }
            Action { x: 161; y: 15; symbol: "refresh-cw"; glyph: 15; tint: win.muted; hint: qsTr("Refresh"); onClicked: backend.refresh() }
            ListView {
                id: gallery
                x: 12
                anchors { top: parent.top; topMargin: 58; bottom: sideFooter.top; bottomMargin: 8 }
                width: parent.width - 12
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                spacing: 5
                model: backend.recent
                ScrollBar.vertical: ScrollBar {}
                delegate: AbstractButton {
                    id: tile
                    required property int index
                    required property var modelData
                    objectName: "shot" + index
                    readonly property int order: win.position(modelData)
                    readonly property int lines: backend.lines[String(modelData.url)] || 0
                    width: 176; height: 51
                    onClicked: win.toggle(modelData)
                    background: Rectangle {
                        radius: 6
                        color: tile.order >= 0 && tile.order === win.activeIndex ? win.selectedTile
                               : tile.hovered ? win.hoveredTile : tile.order >= 0 ? win.includedTile : win.panel
                        border.color: tile.visualFocus ? win.accent : "transparent"
                    }
                    Rectangle {
                        x: 5; y: 4; width: 79; height: 43; radius: 5
                        color: win.themed ? (tile.order >= 0 ? win.selectedTile : win.canvasColor)
                                          : tile.order >= 0 ? "#dbe7ff" : "#f1f4f8"
                        border.color: tile.order >= 0 ? win.accent : win.line
                        border.width: tile.order >= 0 ? 1.5 : 1
                        Image {
                            anchors.fill: parent; anchors.margins: 2
                            source: tile.modelData.url
                            sourceSize.width: 180
                            asynchronous: true
                            fillMode: Image.PreserveAspectFit
                        }
                    }
                    Label { x: 96; y: 6; text: Qt.formatTime(tile.modelData.date,"h:mm AP"); font.weight: Font.DemiBold; font.pixelSize: 14 }
                    Label {
                        x: 96; y: 26; color: win.muted; font.pixelSize: 12
                        text: tile.lines ? qsTr("%Ln lines","",tile.lines) : tile.modelData.h + " px"
                    }
                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.RightButton
                        onPressed: win.inspecting = tile.modelData.url
                        onReleased: win.inspecting = ""
                        onCanceled: win.inspecting = ""
                    }
                }
                Label {
                    visible: !gallery.count
                    width: parent.width; padding: 14
                    wrapMode: Text.Wrap
                    text: qsTr("No images in %1").arg(backend.folder)
                }
            }
            Rectangle {
                id: sideFooter
                anchors.bottom: parent.bottom; width: parent.width; height: 62
                color: win.panel
                Rectangle { width: parent.width; height: 1; color: win.line }
                Label {
                    anchors.centerIn: parent; width: parent.width - 30
                    font.pixelSize: 13; color: win.muted; wrapMode: Text.Wrap
                    text: qsTr("Hold right-click to inspect")
                }
            }
        }
        Rectangle {
            id: board
            anchors { left: sidebar.right; right: parent.right; top: toolbar.bottom; topMargin: 1; bottom: parent.bottom }
            color: win.canvasColor
            readonly property bool wrapped: actions.width + options.width + 65 > width
            Canvas {
                anchors.fill: parent
                property color dotColor: win.dots
                onDotColorChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0,0,width,height)
                    ctx.fillStyle = dotColor
                    for (let y = height/2 % 32; y < height; y+=32)
                        for (let x = width/2 % 32; x < width; x+=32)
                            ctx.fillRect(x,y,1.2,1.2)
                }
            }
            Row {
                id: actions
                x: 24; y: 16; spacing: 12
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("%1 selected").arg(win.selected.length)
                    font.pixelSize: 16; font.bold: true
                }
                Action { text: qsTr("Clear"); tint: win.muted; font.weight: Font.Medium; enabled: win.selected.length > 0; onClicked: win.change([]) }
                Action {
                    text: qsTr("Reverse"); symbol: "arrow-down-up"; glyph: 17; font.weight: Font.Medium
                    enabled: win.selected.length > 1; onClicked: win.change(win.selected.slice().reverse())
                }
            }
            Row {
                id: options
                x: board.wrapped ? 24 : parent.width - width - 24
                y: board.wrapped ? 52 : 16; spacing: 26
                Toggle { id: autoCrop; objectName: "autoCrop"; text: qsTr("Auto crop") }
                Toggle { id: merge; objectName: "merge"; text: qsTr("Merge overlaps") }
            }
            Flickable {
                id: preview
                objectName: "preview"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; top: options.bottom; bottomMargin: 8 }
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                property real zoom: 0
                readonly property real gap: Math.max(10,Math.min(20,(height-10-18*strips.count)/Math.max(1,strips.count-1)))
                // Keep the drag handle usable even at low zoom.
                readonly property real fit: {
                    const rows = backend.rows
                    const available = height-10-gap*Math.max(0,rows.length-1)
                    let high = Math.min(1,(width-180)/Math.max(1,cardWidth))
                    if (rows.length*18 > available)
                        return Math.min(high,18/Math.max(1,...rows.map(r => r.slice.height)))
                    let low = 0
                    for (let step=0;step<18;step++) {
                        const mid = (high+low)/2
                        const needed = rows.reduce((h,r) => h+Math.max(18,r.slice.height*mid),0)
                        if (needed > available) high = mid
                        else low = mid
                    }
                    return low > 0.99999 ? 1 : low
                }
                readonly property real ratio: zoom || fit
                readonly property real cardWidth: backend.rows[0]?.slice.width ?? 0
                readonly property real paperWidth: Math.max(1,cardWidth*ratio)
                contentWidth: Math.max(width,paperWidth+180)
                contentHeight: Math.max(height,stack.height+10)
                ScrollBar.vertical: ScrollBar {}
                ScrollBar.horizontal: ScrollBar {}
                function resizeView(factor) {
                    const cx = (contentX+width/2)/contentWidth
                    const cy = (contentY+height/2)/contentHeight
                    zoom = factor ? Math.min(3,Math.max(0.01,ratio*factor)) : 0
                    Qt.callLater(() => {
                        contentX = Math.max(0,Math.min(contentWidth-width,cx*contentWidth-width/2))
                        contentY = Math.max(0,Math.min(contentHeight-height,cy*contentHeight-height/2))
                    })
                }
                // Slots stay fixed during a drag. Hit testing their original positions
                // keeps unequal-height cards from swapping back and forth mid-animation.
                property int grabbed: -1
                property int destination: -1
                property point origin
                property point pointer
                property real scrollStart
                readonly property real dy: pointer.y-origin.y+contentY-scrollStart
                readonly property real dx: pointer.x-origin.x
                readonly property bool reordering: grabbed >= 0
                property bool settling: false
                function resetDrag() {
                    settle.stop()
                    grabbed = -1
                    destination = -1
                    settling = false
                }
                function track() {
                    const source = strips.itemAt(grabbed)
                    if (!source || settling) return
                    let target = grabbed
                    for (let i=0; i<strips.count; i++) {
                        const other = strips.itemAt(i)
                        const middle = other.y + other.height/2
                        if (i < grabbed && source.y + dy < middle) {
                            target = i
                            break
                        }
                        if (i > grabbed && source.y + source.height + dy > middle)
                            target = i
                    }
                    destination = target
                }
                function shift(index) {
                    if (!reordering) return 0
                    if (index === grabbed) return destination - grabbed
                    if (index > grabbed && index <= destination) return -1
                    if (index < grabbed && index >= destination) return 1
                    return 0
                }
                Timer {
                    id: settle
                    interval: 155
                    onTriggered: {
                        const from = preview.grabbed
                        const to = preview.destination
                        if (from !== to) { stop(); win.move(from,to-from) }
                        else preview.resetDrag()
                    }
                }
                Timer {
                    interval: 16
                    repeat: true
                    running: preview.reordering && !preview.settling
                    onTriggered: {
                        const y = preview.pointer.y
                        const speed = Math.min(0,y-32)+Math.max(0,y-preview.height+32)
                        if (!speed) return
                        preview.contentY = Math.max(0,Math.min(preview.contentHeight-preview.height,
                            preview.contentY+Math.max(-16,Math.min(16,speed/3))))
                        preview.track()
                    }
                }
                Connections {
                    target: backend
                    function onRendered() { preview.resetDrag() }
                }
                component PickUp: MouseArea {
                    id: handle
                    required property int sourceIndex
                    property point start
                    property bool armed: false
                    preventStealing: true
                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    enabled: !preview.settling && !backend.busy
                    onPressed: mouse => {
                        armed = true
                        win.activate(sourceIndex)
                        start = mapToItem(preview,mouse.x,mouse.y)
                        preview.scrollStart = preview.contentY
                    }
                    onPositionChanged: mouse => {
                        if (!pressed || !armed || strips.count < 2) return
                        const p = mapToItem(preview,mouse.x,mouse.y)
                        if (!preview.reordering) {
                            if (Math.hypot(p.x-start.x,p.y-start.y) < 5) return
                            preview.origin = start
                            preview.destination = sourceIndex
                            preview.grabbed = sourceIndex
                        }
                        preview.pointer = p
                        preview.track()
                    }
                    Shortcut { sequence: "Escape"; enabled: handle.pressed && handle.armed; onActivated: { handle.armed = false; preview.resetDrag() } }
                    onReleased: {
                        armed = false
                        if (!preview.reordering) return
                        preview.settling = true
                        settle.start()
                    }
                    onCanceled: if (!preview.settling) preview.resetDrag()
                }
                Column {
                    id: stack
                    width: preview.paperWidth
                    x: (preview.contentWidth-width)/2
                    y: Math.max(5,(preview.height-height)/2)
                    spacing: preview.gap
                    Repeater {
                        id: strips
                        model: backend.rows
                        delegate: Item {
                            id: slot
                            required property var modelData
                            required property int index
                            width: stack.width
                            readonly property real cardHeight: modelData.slice.height*preview.ratio
                            readonly property real inset: (height-cardHeight)/2
                            height: Math.max(18,cardHeight)
                            readonly property bool lifted: preview.grabbed === index
                            readonly property int shift: preview.shift(index)
                            readonly property real offset: {
                                if (!shift) return 0
                                const source = strips.itemAt(preview.grabbed)
                                const target = strips.itemAt(preview.destination)
                                if (!source || !target) return 0
                                if (!lifted) return shift*(source.height+stack.spacing)
                                return target.y-y+(shift>0 ? target.height-height : 0)
                            }
                            z: lifted ? 5 : 1
                            Rectangle {
                                visible: slot.index > 0 && !preview.reordering
                                width: Math.max(2,Math.min(5,stack.width/112))
                                readonly property real previousInset: {
                                    const previous = slot.index > 0 ? backend.rows[slot.index-1] : null
                                    return previous ? Math.max(0,(18-previous.slice.height*preview.ratio)/2) : 0
                                }
                                height: stack.spacing+previousInset+slot.inset+1
                                y: -stack.spacing-previousInset-0.5
                                anchors.horizontalCenter: parent.horizontalCenter
                                color: win.themed ? win.muted : "#344260"
                            }
                            Rectangle {
                                visible: slot.lifted && !preview.settling
                                y: slot.offset; width: parent.width; height: parent.height
                                radius: row.corner
                                color: win.alpha(win.accent, 20/255); border.color: win.alpha(win.accent, 0.4)
                                Behavior on y { NumberAnimation { duration: 135; easing.type: Easing.OutCubic } }
                            }
                            Item {
                                id: row
                                objectName: "card"+slot.index
                                readonly property int index: slot.index
                                readonly property bool current: win.activeIndex === index
                                readonly property bool held: slot.lifted && !preview.settling
                                readonly property real corner: Math.max(Math.min(12,width/4,height/4),18*preview.ratio)
                                width: slot.width; height: slot.cardHeight
                                x: held ? preview.dx : 0
                                y: slot.inset + (held ? preview.dy : slot.offset)
                                Behavior on x { enabled: !row.held; NumberAnimation { duration: 145; easing.type: Easing.OutCubic } }
                                Behavior on y { enabled: !row.held; NumberAnimation { duration: 145; easing.type: Easing.OutCubic } }
                                scale: held ? 1.025 : 1
                                Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }
                                Repeater {
                                    model: 5
                                    Rectangle {
                                        required property int index
                                        readonly property real spread: (index+1)*(row.held ? 2.4 : 1)
                                        x: -spread; y: spread*0.15
                                        width: row.width+spread*2; height: row.height+spread*1.5
                                        radius: row.corner+spread
                                        color: win.themed ? Qt.rgba(0,0,0,row.held ? 0.06 : 0.03)
                                                          : row.held ? "#0c10213c" : "#0610213c"
                                    }
                                }
                                ThreadSlice {
                                    width: parent.width
                                    height: parent.height
                                    anchors.centerIn: parent
                                    image: slot.modelData.image
                                    slice: slot.modelData.slice
                                }
                                Rectangle {
                                    readonly property real thickness: Math.max(2,Math.min(6,row.width/80))
                                    anchors.fill: parent; anchors.margins: -thickness
                                    radius: row.corner+thickness; color: "transparent"
                                    border.width: thickness; border.color: win.accent
                                    visible: row.current
                                }
                                PickUp {
                                    objectName: "body"+row.index
                                    sourceIndex: row.index
                                    anchors.fill: parent; anchors.leftMargin: -14
                                }
                                Item {
                                    x: -42; width: 28; height: Math.min(32,row.height+stack.spacing)
                                    anchors.verticalCenter: parent.verticalCenter
                                    Action { anchors.centerIn: parent; symbol: "grip-vertical"; glyph: 16; tint: win.muted; width: 20; height: 20; focusPolicy: Qt.NoFocus }
                                    PickUp { objectName: "drag"+row.index; sourceIndex: row.index; anchors.fill: parent }
                                }
                                Rectangle {
                                    visible: row.current && strips.count > 1 && !preview.reordering && !backend.busy
                                    x: row.width+20
                                    y: Math.max(-slot.y-slot.inset,Math.min(row.height/2-32,stack.height-slot.y-slot.inset-64))
                                    width: 33; height: 64; radius: 10; color: win.panel; border.color: win.line
                                    Action { objectName: "up"+row.index; symbol: "arrow-up"; glyph: 16; enabled: row.index > 0; onClicked: win.move(row.index,-1) }
                                    Action { objectName: "down"+row.index; y: 32; symbol: "arrow-down"; glyph: 16; enabled: row.index+1 < strips.count; onClicked: win.move(row.index,1) }
                                }
                            }
                        }
                    }
                }
            }
            Column {
                anchors.centerIn: parent
                spacing: 8
                visible: !win.selected.length
                Label { text: qsTr("Select screenshots in reading order"); font.bold: true; font.pixelSize: 16 }
                Label { text: qsTr("Click again to remove one."); color: win.muted; anchors.horizontalCenter: parent.horizontalCenter }
            }
            Rectangle {
                anchors { right: parent.right; bottom: parent.bottom; rightMargin: 14; bottomMargin: 18 }
                color: win.themed ? win.canvasColor : "#eeedf3fa"; radius: 10
                visible: win.totalHeight > 0
                width: zoomTools.width; height: 34
                Row {
                    id: zoomTools
                    spacing: 4
                    Action { symbol: "minus"; tint: win.muted; hint: qsTr("Zoom out"); onClicked: preview.resizeView(0.8) }
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        color: win.muted; font.family: mono.name; font.weight: Font.Medium
                        text: Math.round(preview.ratio*100) + "%"
                    }
                    Action { objectName: "zoomIn"; symbol: "plus"; tint: win.muted; hint: qsTr("Zoom in"); onClicked: preview.resizeView(1.25) }
                    Action { objectName: "fit"; symbol: "scan"; tint: win.muted; hint: qsTr("Zoom to fit"); onClicked: preview.resizeView(0) }
                }
            }
        }
    }
    Shortcut { sequence: "Ctrl++"; onActivated: preview.resizeView(1.25) }
    Shortcut { sequence: "Ctrl+-"; onActivated: preview.resizeView(0.8) }
    Shortcut { sequence: "Ctrl+0"; onActivated: preview.resizeView(0) }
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
        color: win.panel
        background: Rectangle { color: win.ink; radius: 10 }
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
            color: win.panel
            border.color: win.line
            radius: 10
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
                    { keys: "Ctrl++", action: qsTr("Zoom in") },
                    { keys: "Ctrl+-", action: qsTr("Zoom out") },
                    { keys: "Ctrl+0", action: qsTr("Zoom to fit") },
                    { keys: "F5", action: qsTr("Refresh") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 110
                        text: Qt.platform.os === "osx" ? modelData.keys.replace("Ctrl+", "⌘") : modelData.keys
                        color: win.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
