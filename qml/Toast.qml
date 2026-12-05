import QtQuick
import QtQuick.Controls
import Uqbit

// A short message at the bottom ("Added to ~/Downloads") that fades by itself. One that says
// something failed has a "Copy to clipboard" button, and stays while the pointer is on it.
Rectangle {
    id: toast
    function show(text) {
        label.text = text;
        toast.opacity = 1;
        hide.restart();
    }

    // "Couldn't change that file: …", "The plugin change failed: …", "<name>: <error>".
    readonly property bool failure: /^(Couldn't|Can't)|failed|: /.test(label.text)

    width: Math.min(label.implicitWidth + 32 + (failure ? copy.width + 8 : 0), parent ? parent.width - 40 : 600)
    height: label.implicitHeight + 18
    radius: Math.min(Theme.radius + 4, height / 2)
    color: Theme.overlay
    border.color: Qt.alpha(Theme.border, 0.6)
    opacity: 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: Theme.motionSlow; easing.type: Theme.easing } }

    HoverHandler { id: hover }
    Label {
        id: label
        anchors.verticalCenter: parent.verticalCenter
        x: 16
        width: Math.min(implicitWidth, toast.width - 32 - (toast.failure ? copy.width + 8 : 0))
        elide: Text.ElideMiddle
        color: Theme.text
        font.family: Theme.fontUi
        font.pointSize: Theme.bodySize
    }
    UqCopy {
        id: copy
        objectName: "toastCopy"
        anchors.verticalCenter: parent.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: 10
        copyText: toast.failure ? label.text : ""
    }
    Timer {
        id: hide
        interval: toast.failure ? 6000 : 2600
        onTriggered: hover.hovered ? restart() : (toast.opacity = 0)
    }
}
