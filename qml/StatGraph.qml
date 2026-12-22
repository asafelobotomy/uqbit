import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqbit
import "logic.js" as Logic

// A small live graph of the last few minutes: two lines (the first one filled), their latest
// values in the heading, and the top of the scale. `kind` is "speed" (bytes/s) or "count".
ColumnLayout {
    id: graph
    property string title
    property string kind: "speed"
    property var secs: []
    property var first: []
    property var second: []
    property string firstLabel
    property string secondLabel
    property color firstColor: Theme.accent
    property color secondColor: Theme.success
    /// How far back the graph reaches, in seconds.
    property real span: 360

    function show(v) { return kind === "speed" ? (Logic.speed(v) || "0 B/s") : String(Math.round(v || 0)); }
    readonly property real scaleTop: Logic.graphTop(first.concat(second), kind)
    onSecsChanged: canvas.requestPaint()
    Layout.fillWidth: true
    spacing: 4

    RowLayout {
        Layout.fillWidth: true
        spacing: 10
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            text: graph.title
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        Label {
            textFormat: Text.PlainText
            text: graph.firstLabel + " " + graph.show(graph.first[graph.first.length - 1])
            color: graph.firstColor
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
        Label {
            textFormat: Text.PlainText
            text: graph.secondLabel + " " + graph.show(graph.second[graph.second.length - 1])
            color: graph.secondColor
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize
        }
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 64
        radius: Theme.radius
        color: Theme.bg
        border.color: Qt.alpha(Theme.border, 0.4)
        Canvas {
            id: canvas
            anchors.fill: parent
            anchors.margins: 4
            onWidthChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                ctx.strokeStyle = Qt.alpha(Theme.border, 0.35);
                ctx.lineWidth = 1;
                for (let i = 1; i < 4; ++i) {
                    const y = Math.round(height * i / 4) + 0.5;
                    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(width, y); ctx.stroke();
                }
                const xs = graph.secs.map(s => width * (1 - Math.min(s, graph.span) / graph.span));
                const line = (values, color, fill) => {
                    if (values.length < 2)
                        return;
                    const ys = values.map(v => height - 1 - (height - 2) * Math.min(1, (Number(v) || 0) / graph.scaleTop));
                    ctx.beginPath();
                    ctx.moveTo(xs[0], ys[0]);
                    for (let i = 1; i < values.length; ++i)
                        ctx.lineTo(xs[i], ys[i]);
                    ctx.strokeStyle = color;
                    ctx.lineWidth = 1.6;
                    ctx.stroke();
                    if (fill) {
                        ctx.lineTo(xs[values.length - 1], height);
                        ctx.lineTo(xs[0], height);
                        ctx.closePath();
                        ctx.fillStyle = Qt.alpha(color, 0.16);
                        ctx.fill();
                    }
                };
                line(graph.first, graph.firstColor, true);
                line(graph.second, graph.secondColor, false);
            }
        }
        Label {
            textFormat: Text.PlainText
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 4
            text: graph.show(graph.scaleTop)
            color: Theme.textMuted
            opacity: 0.8
            font.family: Theme.fontUi
            font.pointSize: Theme.smallSize - 1
        }
    }
}
