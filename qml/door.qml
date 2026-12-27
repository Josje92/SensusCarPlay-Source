import QtQuick 2.0

// The second tile: it opens SensusCarPlay, see src/door.cpp.
Item {
    id: root
    width: 768; height: 1024
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int say: 0
    signal touched()
    Rectangle {
        x: placeX; y: placeY; width: placeWidth; height: placeHeight
        color: "#07131d"; clip: true
        Text {
            objectName: "text"
            anchors.centerIn: parent; width: parent.width-80
            horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; font.pixelSize: 30
            color: say>1 ? "#ffca81" : "white"
            text: ["Opening SensusCarPlay","Tap to open SensusCarPlay","The car did not open SensusCarPlay. Tap to try again, or open it from the app list.","SensusCarPlay is not installed. Install it from Homebrew."][say]
        }
        MouseArea { objectName: "touch"; anchors.fill: parent; onClicked: root.touched() }
    }
}
