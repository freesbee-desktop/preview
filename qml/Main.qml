pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Preview

FreesbeeWindow {
    id: window

    required property PreviewController controller
    property bool isFullscreen: false

    width: 940
    height: 644
    minimumWidth: 640
    minimumHeight: 440
    visible: true
    title: window.controller.windowTitle
    appName: qsTr("Preview")
    helpPage: "preview"
    menus: view.menus

    Component.onCompleted: {
        if (window.controller.startDark)
            Theme.dark = true
    }

    function toggleFullscreen() {
        isFullscreen = !isFullscreen
        window.visibility = isFullscreen ? Window.FullScreen : Window.Windowed
    }

    PreviewView {
        id: view
        anchors.fill: parent
        controller: window.controller
        isFullscreen: window.isFullscreen
        onToggleFullscreenRequested: window.toggleFullscreen()
        onCloseWindowRequested: window.close()
    }
}
