import QtQuick 2.0
Item {
    id: root
    width: 768; height: 1024
    property int placeX: 0; property int placeY: 0
    property int placeWidth: 0; property int placeHeight: 0
    property int full: 0; property int activePane: 0
    property int sampleCount: 0; property int sampleStage: 0
    property int adapterOk: 0; property int routeOk: 0; property int ipOk: 0
    property int adapters: 0; property int privateAdapters: 0; property int internalAdapters: 0
    property int routes: 0; property int defaults: 0; property int hotspotRoutes: 0; property int interfaces: 0
    property int exportStatus: 0
    property int beforeRoutes: -1; property int beforeDefaults: -1; property int beforeHotspot: -1
    property int afterRoutes: -1; property int afterDefaults: -1; property int afterHotspot: -1
    signal wantsFullScreen()
    signal probe(int what)
    onSampleCountChanged: {
        if (sampleStage === 1 && routeOk) { beforeRoutes=routes; beforeDefaults=defaults; beforeHotspot=hotspotRoutes }
        if (sampleStage === 2 && routeOk) { afterRoutes=routes; afterDefaults=defaults; afterHotspot=hotspotRoutes }
    }
    function value(n) { return n<0 ? "—" : ""+n }
    function metric(a,b) { return value(a)+"  /  "+value(b) }
    Rectangle {
        id: panel
        x: root.placeX; y: root.placeY
        width: root.placeWidth; height: root.placeHeight
        color: "#101419"
        visible: root.activePane === 1
        Item {
            anchors.fill: parent; visible: root.full === 0
            Text { anchors.centerIn: parent; text: "Sensus Wireless  ›"; color: "#f0f5f8"; font.pixelSize: 28 }
            MouseArea { anchors.fill: parent; onClicked: root.wantsFullScreen() }
        }
        Flickable {
            id: scroll
            anchors.fill: parent
            visible: root.full === 1
            clip: true
            contentHeight: content.height+56
            Column {
                id: content
                x: 28; y: 24; width: panel.width-56
                spacing: 15
                Text { text: "Sensus Wireless"; color: "#f3f5f8"; font.pixelSize: 34; font.bold: true }
                Text { text: "0.1.0  •  IHU 3.2  •  Network diagnostics"; color: "#94a9bb"; font.pixelSize: 19 }
                Text { width: parent.width; text: "Park the car. Unplug the phone and close CarPlay Full. No vehicle network settings are changed by this app."; color: "#e5bf74"; font.pixelSize: 21; wrapMode: Text.WordWrap }
                Rectangle { width: parent.width; height: 1; color: "#35424c" }
                Text { width: parent.width; text: "1. Turn off the car's Wi-Fi hotspot in Sensus settings, then return here."; color: "#e3e7ed"; font.pixelSize: 22; wrapMode: Text.WordWrap }
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: m1.pressed ? "#36709b" : "#254965"; opacity: root.sampleCount<20 && root.exportStatus!==4?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; text: "Capture baseline"; font.pixelSize: 24 }
                    MouseArea { id: m1; anchors.fill: parent; enabled: root.sampleCount<20 && root.exportStatus!==4; onClicked: root.probe(1) }
                }
                Text { width: parent.width; text: "2. Enable the Volvo hotspot and connect your iPhone or Mac. Return here without changing the car's internet source."; color: "#e3e7ed"; font.pixelSize: 22; wrapMode: Text.WordWrap }
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: m2.pressed ? "#36709b" : "#254965"; opacity: root.sampleCount<20 && root.exportStatus!==4?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; text: "Capture with hotspot"; font.pixelSize: 24 }
                    MouseArea { id: m2; anchors.fill: parent; enabled: root.sampleCount<20 && root.exportStatus!==4; onClicked: root.probe(2) }
                }
                Rectangle {
                    width: parent.width; height: 168; radius: 9; color: "#19252e"
                    Column {
                        anchors.fill: parent; anchors.margins: 14; spacing: 9
                        Text { text: "Routing table — baseline / hotspot"; color: "#96b6ce"; font.pixelSize: 21; font.bold: true }
                        Text { text: "Routes: "+root.metric(root.beforeRoutes,root.afterRoutes); color: "white"; font.pixelSize: 22 }
                        Text { text: "Default routes: "+root.metric(root.beforeDefaults,root.afterDefaults); color: "white"; font.pixelSize: 22 }
                        Text { text: "Known hotspot subnet routes: "+root.metric(root.beforeHotspot,root.afterHotspot); color: "white"; font.pixelSize: 22 }
                    }
                }
                Text { width: parent.width; color: "#b7c8d6"; font.pixelSize: 20; wrapMode: Text.WordWrap; text: root.sampleCount===0?"No sample yet.":"Last sample "+root.sampleCount+"/20: "+(root.sampleStage===1?"baseline":"hotspot")+"\nAdapters: "+(root.adapterOk?root.adapters+" ("+root.privateAdapters+" private, "+root.internalAdapters+" internal)":"API unavailable")+"\nRoutes: "+(root.routeOk?root.routes+" across "+root.interfaces+" interface(s)":"API unavailable")+" · IP statistics: "+(root.ipOk?"available":"unavailable") }
                Text { width: parent.width; text: "A route alone does not prove that the phone can reach the IHU. No active connection test is performed."; color: "#91a4b3"; font.pixelSize: 18; wrapMode: Text.WordWrap }
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: mx.pressed?"#40515e":"#2b3741"; opacity: root.exportStatus===4?0.45:1
                    Text { anchors.centerIn: parent; text: root.exportStatus===4?"Exporting…":"Export log to USB"; color: "white"; font.pixelSize: 23 }
                    MouseArea { id: mx; anchors.fill: parent; enabled: root.exportStatus!==4; onClicked: root.probe(3) }
                }
                Text { width: parent.width; color: root.exportStatus===1?"#86c7ac":"#a8b7c5"; font.pixelSize: 20; wrapMode: Text.WordWrap; text: root.exportStatus===1?"Saved to SensusWireless/wireless.log":root.exportStatus===2?"No writable USB drive.":root.exportStatus===3?"Export failed. Try another USB stick.":root.exportStatus===4?"Wait until the export finishes.":"Logs omit full IP addresses, network names and passwords." }
            }
        }
    }
}
