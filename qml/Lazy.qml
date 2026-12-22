import QtQuick

// A dialog or menu that is built the first time it is wanted, so opening the window doesn't wait
// for it: `Lazy { id: about; AboutDialog {} }`, then `about.get().open()`. It fills the window because
// the popups centre and size themselves in their parent.
Loader {
    id: lazy
    default property alias wanted: lazy.sourceComponent
    anchors.fill: parent
    active: false
    function get() {
        active = true;
        return item;
    }
}
