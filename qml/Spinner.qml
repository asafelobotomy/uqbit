import QtQuick
import QtQuick.Controls
import Uqbit

// "Working on it": an arc in the accent colour going round. (The Basic style's BusyIndicator
// draws in the palette's dark colour, which doesn't show on uQ's dark themes.)
BusyIndicator {
    id: spin
    /// The arc's colour (on an accent fill, use Theme.selectText).
    property color tone: Theme.accent
    implicitWidth: 22
    implicitHeight: 22
    visible: running
    contentItem: Item {
        Canvas {
            id: arc
            anchors.fill: parent
            property color tone: spin.tone
            onToneChanged: requestPaint()
            onPaint: {
                const c = getContext("2d");
                c.reset();
                c.lineWidth = Math.max(2, width / 9);
                c.lineCap = "round";
                c.strokeStyle = tone;
                c.beginPath();
                c.arc(width / 2, height / 2, width / 2 - c.lineWidth, 0, Math.PI * 1.4);
                c.stroke();
            }
            RotationAnimator on rotation {
                from: 0
                to: 360
                duration: 900
                loops: Animation.Infinite
                running: spin.running && spin.visible
            }
        }
    }
}
