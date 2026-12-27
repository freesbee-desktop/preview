pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Preview

Item {
    id: root

    required property PreviewController controller
    property bool isFullscreen: false

    signal toggleFullscreenRequested()
    signal closeWindowRequested()

    property bool showSidebar: true

    readonly property color canvasBg: Theme.dark ? "#0B1520" : "#EAECEF"

    readonly property var menus: [
        {
            label: qsTr("File"),
            items: [
                {
                    label: qsTr("Open…"),
                    shortcut: "Ctrl+O",
                    action: function () { chooser.openFile(qsTr("Open Image or PDF"), root.controller.lastFolder) }
                },
                {
                    label: qsTr("Document Info"),
                    shortcut: "Ctrl+I",
                    enabled: root.controller.hasDocument,
                    action: function () { infoDialog.open() }
                },
                { separator: true },
                {
                    label: qsTr("Quit"),
                    shortcut: "Ctrl+Q",
                    action: function () { root.closeWindowRequested() }
                }
            ]
        },
        {
            label: qsTr("View"),
            items: [
                {
                    label: qsTr("Zoom In"),
                    shortcut: "Ctrl++",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.zoomIn() }
                },
                {
                    label: qsTr("Zoom Out"),
                    shortcut: "Ctrl+-",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.zoomOut() }
                },
                {
                    label: qsTr("Actual Size"),
                    shortcut: "Ctrl+0",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.resetZoom() }
                },
                {
                    label: qsTr("Fit to Window"),
                    shortcut: "Ctrl+9",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.fitToWindow = true }
                },
                { separator: true },
                {
                    label: qsTr("Rotate Left"),
                    shortcut: "Ctrl+L",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.rotateLeft() }
                },
                {
                    label: qsTr("Rotate Right"),
                    shortcut: "Ctrl+R",
                    enabled: root.controller.hasDocument,
                    action: function () { root.controller.rotateRight() }
                },
                { separator: true },
                {
                    label: root.showSidebar ? qsTr("Hide Thumbnails") : qsTr("Show Thumbnails"),
                    shortcut: "Ctrl+B",
                    action: function () { root.showSidebar = !root.showSidebar }
                },
                {
                    label: root.isFullscreen ? qsTr("Exit Full Screen") : qsTr("Full Screen"),
                    shortcut: "F11",
                    action: function () { root.toggleFullscreenRequested() }
                },
                { separator: true },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function () { FreesbeeTheme.setDark(!Theme.dark) }
                }
            ]
        },
        {
            label: qsTr("Go"),
            items: [
                {
                    label: qsTr("Previous"),
                    shortcut: "Left",
                    enabled: root.controller.canGoPrev,
                    action: function () { root.controller.goPrevious() }
                },
                {
                    label: qsTr("Next"),
                    shortcut: "Right",
                    enabled: root.controller.canGoNext,
                    action: function () { root.controller.goNext() }
                },
                { separator: true },
                {
                    label: qsTr("Find in PDF…"),
                    shortcut: "Ctrl+F",
                    enabled: root.controller.isPdf,
                    action: function () { pdfSearch.forceActiveFocus() }
                }
            ]
        },
        {
            label: qsTr("Help"),
            items: [
                {
                    label: qsTr("About Preview"),
                    action: function () { aboutDialog.open() }
                }
            ]
        }
    ]

    Shortcut { sequence: "Ctrl+O"; onActivated: chooser.openFile(qsTr("Open Image or PDF"), root.controller.lastFolder) }
    Shortcut { sequence: "Ctrl+I"; enabled: root.controller.hasDocument; onActivated: infoDialog.open() }
    Shortcut { sequence: "Ctrl++"; enabled: root.controller.hasDocument; onActivated: root.controller.zoomIn() }
    Shortcut { sequence: "Ctrl+="; enabled: root.controller.hasDocument; onActivated: root.controller.zoomIn() }
    Shortcut { sequence: "Ctrl+-"; enabled: root.controller.hasDocument; onActivated: root.controller.zoomOut() }
    Shortcut { sequence: "Ctrl+0"; enabled: root.controller.hasDocument; onActivated: root.controller.resetZoom() }
    Shortcut { sequence: "Ctrl+9"; enabled: root.controller.hasDocument; onActivated: root.controller.fitToWindow = true }
    Shortcut { sequence: "Ctrl+L"; enabled: root.controller.hasDocument; onActivated: root.controller.rotateLeft() }
    Shortcut { sequence: "Ctrl+R"; enabled: root.controller.hasDocument; onActivated: root.controller.rotateRight() }
    Shortcut { sequence: "Ctrl+B"; onActivated: root.showSidebar = !root.showSidebar }
    Shortcut { sequence: "Ctrl+F"; enabled: root.controller.isPdf; onActivated: pdfSearch.forceActiveFocus() }
    Shortcut { sequence: "F11"; onActivated: root.toggleFullscreenRequested() }
    Shortcut { sequence: "Left"; enabled: root.controller.canGoPrev && !pdfSearch.activeFocus; onActivated: root.controller.goPrevious() }
    Shortcut { sequence: "Right"; enabled: root.controller.canGoNext && !pdfSearch.activeFocus; onActivated: root.controller.goNext() }
    Shortcut { sequence: "PgUp"; enabled: root.controller.canGoPrev; onActivated: root.controller.goPrevious() }
    Shortcut { sequence: "PgDown"; enabled: root.controller.canGoNext; onActivated: root.controller.goNext() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: root.closeWindowRequested() }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Top Toolbar ───────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 46
            color: Theme.panel

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.border
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 6

                Button {
                    iconName: Icons.sidebarSimple
                    iconOnly: true
                    variant: root.showSidebar ? Button.Variant.Tonal : Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: root.showSidebar = !root.showSidebar
                }

                Button {
                    text: qsTr("Open")
                    iconName: Icons.folderOpen
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: chooser.openFile(qsTr("Open Image or PDF"), root.controller.lastFolder)
                }

                RowLayout {
                    visible: root.controller.hasDocument && root.controller.itemCount > 1
                    Layout.leftMargin: 4
                    spacing: 4

                    Button {
                        iconName: Icons.caretLeft
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        enabled: root.controller.canGoPrev
                        onClicked: root.controller.goPrevious()
                    }

                    Rectangle {
                        visible: root.controller.isPdf
                        Layout.preferredHeight: 28
                        Layout.preferredWidth: Math.max(58, pageCounterText.implicitWidth + 16)
                        radius: Theme.radiusSm
                        color: Theme.surface
                        border.color: Theme.border
                        border.width: 1

                        Text {
                            id: pageCounterText
                            anchors.centerIn: parent
                            text: String(root.controller.currentIndex + 1) + " / " + String(root.controller.itemCount)
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                    }

                    Button {
                        iconName: Icons.caretRight
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        enabled: root.controller.canGoNext
                        onClicked: root.controller.goNext()
                    }
                }

                Item { Layout.fillWidth: true }

                // Center Zoom controls
                RowLayout {
                    visible: root.controller.hasDocument
                    spacing: 4

                    Button {
                        iconName: Icons.minus
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.zoomOut()
                    }

                    Button {
                        text: root.controller.zoomText
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.resetZoom()
                    }

                    Button {
                        iconName: Icons.plus
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.zoomIn()
                    }

                    Button {
                        text: qsTr("Fit")
                        variant: root.controller.fitToWindow ? Button.Variant.Tonal : Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.fitToWindow = !root.controller.fitToWindow
                    }
                }

                Item { Layout.fillWidth: true }

                // PDF Search box (visible in PDF mode)
                RowLayout {
                    visible: root.controller.isPdf
                    spacing: 4

                    SearchInput {
                        id: pdfSearch
                        Layout.preferredWidth: 168
                        placeholder: qsTr("Find in PDF…")
                        text: root.controller.searchQuery
                        onTextChanged: root.controller.searchQuery = text
                        onCleared: root.controller.searchQuery = ""
                    }

                    Text {
                        visible: root.controller.searchStatusText !== ""
                        text: root.controller.searchStatusText
                        textFormat: Text.PlainText
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 11
                        color: Theme.textSecondary
                    }

                    Button {
                        visible: root.controller.searchMatchCount > 1
                        iconName: Icons.caretUp
                        iconOnly: true
                        variant: Button.Variant.Ghost
                        size: Button.Size.Sm
                        onClicked: root.controller.previousMatch()
                    }

                    Button {
                        visible: root.controller.searchMatchCount > 1
                        iconName: Icons.caretDown
                        iconOnly: true
                        variant: Button.Variant.Ghost
                        size: Button.Size.Sm
                        onClicked: root.controller.nextMatch()
                    }
                }

                // Right tools: Rotate, Info, Fullscreen
                RowLayout {
                    visible: root.controller.hasDocument
                    spacing: 4

                    Button {
                        visible: root.controller.isImage
                        iconName: Icons.arrowCounterClockwise
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.rotateLeft()
                    }

                    Button {
                        visible: root.controller.isImage
                        iconName: Icons.arrowClockwise
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.controller.rotateRight()
                    }

                    Button {
                        text: qsTr("Info")
                        iconName: Icons.info
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: infoDialog.open()
                    }

                    Button {
                        iconName: root.isFullscreen ? Icons.cornersIn : Icons.cornersOut
                        iconOnly: true
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.toggleFullscreenRequested()
                    }
                }
            }
        }

        // ── Error Banner ──────────────────────────────────────────────────────
        Rectangle {
            visible: root.controller.errorMessage !== ""
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            color: Theme.errorSubtle

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.error
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 8
                spacing: 8

                Icon {
                    name: Icons.warningCircle
                    size: 16
                    color: Theme.error
                }

                Text {
                    Layout.fillWidth: true
                    text: root.controller.errorMessage
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }

                Button {
                    iconName: Icons.x
                    iconOnly: true
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: root.controller.clearError()
                }
            }
        }

        // ── Main Split: Thumbnails Sidebar + Viewer Canvas ────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Left Thumbnail Sidebar
            Rectangle {
                visible: root.showSidebar && root.controller.hasDocument && root.controller.itemCount > 0
                Layout.preferredWidth: 164
                Layout.fillHeight: true
                color: Theme.panel

                Rectangle {
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    width: 1
                    color: Theme.border
                }

                ListView {
                    id: thumbList
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 11
                    anchors.topMargin: 10
                    anchors.bottomMargin: 10
                    spacing: 10
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.controller.sidebarItems

                    delegate: Item {
                        id: thumbItem
                        required property var modelData
                        readonly property bool selected: Number(modelData.index) === root.controller.currentIndex

                        width: thumbList.width
                        height: root.controller.isPdf ? 156 : 112

                        Rectangle {
                            anchors.fill: parent
                            radius: Theme.radiusMd
                            color: thumbItem.selected ? Theme.surfaceVariant
                                 : thumbHover.hovered ? Theme.hover : "transparent"
                            border.color: thumbItem.selected ? Theme.primary : "transparent"
                            border.width: thumbItem.selected ? 2 : 0
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 7
                            spacing: 5

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 4
                                color: root.controller.isPdf ? "#FCFCFA" : Theme.surface
                                border.color: Theme.border
                                border.width: 1
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    anchors.margins: root.controller.isPdf ? 1 : 0
                                    source: String(thumbItem.modelData.thumbSource)
                                    fillMode: root.controller.isPdf ? Image.PreserveAspectFit : Image.PreserveAspectCrop
                                    asynchronous: !root.controller.isPdf
                                    cache: false
                                    smooth: true
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: root.controller.isPdf ? Text.AlignHCenter : Text.AlignLeft
                                text: String(thumbItem.modelData.label)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: thumbItem.selected ? Font.DemiBold : Font.Normal
                                color: thumbItem.selected ? Theme.primary : Theme.textSecondary
                            }
                        }

                        HoverHandler {
                            id: thumbHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.controller.selectIndex(Number(thumbItem.modelData.index))
                        }
                    }
                }
            }

            // Viewer Canvas
            Rectangle {
                id: canvasArea
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: root.canvasBg
                clip: true

                // Empty State
                ColumnLayout {
                    visible: !root.controller.hasDocument
                    anchors.centerIn: parent
                    spacing: 12
                    width: Math.min(parent.width - 48, 360)

                    Image {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 64
                        Layout.preferredHeight: 64
                        source: "qrc:/qt/qml/Freesbee/Preview/assets/icons/freesbee-preview.svg"
                        sourceSize.width: 64
                        sourceSize.height: 64
                        smooth: true
                    }

                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: qsTr("Open an Image or PDF")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textLg
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("Drop a PNG, JPEG, WebP, SVG, or PDF file here, or choose one from disk.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textSecondary
                    }

                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 4
                        text: qsTr("Open File…")
                        iconName: Icons.folderOpen
                        variant: Button.Variant.Filled
                        size: Button.Size.Md
                        onClicked: chooser.openFile(qsTr("Open Image or PDF"), root.controller.lastFolder)
                    }
                }

                // Scrollable / Zoomable Document Surface
                Flickable {
                    id: viewerFlick
                    visible: root.controller.hasDocument
                    anchors.fill: parent
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    readonly property real availW: Math.max(64, width - 48)
                    readonly property real availH: Math.max(64, height - 48)
                    readonly property real naturalW: Math.max(1, root.controller.contentPixelWidth)
                    readonly property real naturalH: Math.max(1, root.controller.contentPixelHeight)
                    readonly property real fitScale: Math.min(availW / naturalW, availH / naturalH)
                    readonly property real effectiveScale: root.controller.fitToWindow
                        ? fitScale
                        : root.controller.zoom
                    readonly property real drawW: Math.max(48, Math.round(naturalW * effectiveScale))
                    readonly property real drawH: Math.max(48, Math.round(naturalH * effectiveScale))

                    contentWidth: Math.max(width, drawW + 48)
                    contentHeight: Math.max(height, drawH + 48)

                    Item {
                        width: viewerFlick.contentWidth
                        height: viewerFlick.contentHeight

                        Rectangle {
                            id: pageFrame
                            visible: root.controller.mainImageSource !== ""
                            anchors.centerIn: parent
                            width: viewerFlick.drawW
                            height: viewerFlick.drawH
                            radius: root.controller.isPdf ? 3 : 6
                            color: root.controller.isPdf ? "#FCFCFA" : Theme.surface
                            border.color: Theme.border
                            border.width: 1
                            clip: true

                            Image {
                                anchors.fill: parent
                                source: root.controller.mainImageSource
                                sourceSize.width: Math.min(4096, Math.max(256, Math.round(viewerFlick.drawW * Screen.devicePixelRatio)))
                                sourceSize.height: Math.min(4096, Math.max(256, Math.round(viewerFlick.drawH * Screen.devicePixelRatio)))
                                fillMode: Image.PreserveAspectFit
                                asynchronous: false
                                cache: false
                                smooth: true
                            }
                        }
                    }

                    WheelHandler {
                        acceptedModifiers: Qt.ControlModifier
                        onWheel: function (event) {
                            if (event.angleDelta.y > 0)
                                root.controller.zoomIn()
                            else if (event.angleDelta.y < 0)
                                root.controller.zoomOut()
                            event.accepted = true
                        }
                    }
                }

                // Drag-and-drop local file support
                DropArea {
                    anchors.fill: parent
                    onDropped: function (drop) {
                        if (drop.hasUrls && drop.urls.length > 0) {
                            root.controller.openFile(String(drop.urls[0]))
                        }
                    }
                }
            }
        }

        // ── Bottom Status Bar ─────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 30
            color: Theme.panel

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 1
                color: Theme.border
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 12

                Text {
                    Layout.fillWidth: true
                    text: root.controller.statusLeft
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: 11
                    color: Theme.textSecondary
                }

                Text {
                    visible: root.controller.statusRight !== ""
                    text: root.controller.statusRight
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                    color: Theme.textDisabled
                }
            }
        }
    }

    FileChooser {
        id: chooser
        onAccepted: function (path) {
            root.controller.openFile(path)
        }
    }

    InfoDialog {
        id: infoDialog
        controller: root.controller
    }

    AboutDialog {
        id: aboutDialog
        appVersion: root.controller.appVersion
        onOpenUrlRequested: function (url) { root.controller.openExternalUrl(url) }
    }
}
