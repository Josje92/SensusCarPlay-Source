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
    property int detailStage: 0; property int detailEpoch: 0
    property int rowKind: 0; property int rowAddrClass: 0; property int rowAddrMasked: 0
    property int rowPrefix: 0; property int rowViaClass: 0; property int rowViaMasked: 0
    property int rowInterface: 0; property int rowMetric: 0; property int rowType: 0; property int rowSerial: 0
    property int ipReceived: 0; property int ipNoRoute: 0
    property int adapterError: 0; property int routeError: 0; property int ipError: 0
    property bool qrImageReady: qrImage.status === Image.Ready
    property bool qrImageFailed: qrImage.status === Image.Error
    property int qrEpoch: 0; property int qrSize: 0; property int qrError: 0
    property int reportView: 0
    property int qrMode: 0
    property var baselineRows: []; property var hotspotRows: []
    onDetailEpochChanged: {
        if(detailStage===1) baselineRows=[]
        if(detailStage===2) hotspotRows=[]
    }
    function addr(c,m) {
        if(m>0) return ((m>>16)&255)+"."+((m>>8)&255)+"."+(m&255)+".*"
        return ["any","hotspot","internal","private","local/multicast","other","unknown"][c] || "unknown"
    }
    onRowSerialChanged: {
        var row = rowKind===1 ? "Adapter: "+addr(rowAddrClass,rowAddrMasked)+"/"+(rowPrefix===255?"?":rowPrefix)+" via "+addr(rowViaClass,rowViaMasked) : addr(rowAddrClass,rowAddrMasked)+"/"+rowPrefix+" via "+addr(rowViaClass,rowViaMasked)+" | if "+(rowInterface>>>0)+" | metric "+(rowMetric>>>0)+" | type "+rowType
        if(detailStage===1) baselineRows=baselineRows.concat([row])
        if(detailStage===2) hotspotRows=hotspotRows.concat([row])
    }
    function showQr(mode) {
        qrMode=mode; reportView=3; root.probe(4+mode)
    }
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
            visible: root.full === 1 && root.reportView === 0
            clip: true
            contentHeight: content.height+56
            Column {
                id: content
                x: 28; y: 24; width: panel.width-56
                spacing: 15
                Text { text: "Sensus Wireless"; color: "#f3f5f8"; font.pixelSize: 34; font.bold: true }
                Text { text: "0.2.0  •  IHU 3.2  •  Network diagnostics"; color: "#94a9bb"; font.pixelSize: 19 }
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
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: "#245143"
                    opacity: root.sampleCount>0?1:0.4
                    Text { anchors.centerIn: parent; text: "Show report QR"; color: "white"; font.pixelSize: 24 }
                    MouseArea { anchors.fill: parent; enabled: root.sampleCount>0; onClicked: root.showQr(0) }
                }
                Row {
                    width: parent.width; spacing: 10
                    Repeater {
                        model: 2
                        Rectangle {
                            width: (content.width-10)/2; height: 58; radius: 8; color: "#2b3741"
                            Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 20; text: index===0?"Baseline details":"Hotspot details" }
                            MouseArea { anchors.fill: parent; onClicked: root.reportView=index+1 }
                        }
                    }
                }
                Text { width: parent.width; text: "A route alone does not prove that the phone can reach the IHU. No active connection test is performed."; color: "#91a4b3"; font.pixelSize: 18; wrapMode: Text.WordWrap }
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: mx.pressed?"#40515e":"#2b3741"; opacity: root.exportStatus===4?0.45:1
                    Text { anchors.centerIn: parent; text: root.exportStatus===4?"Exporting…":"Export log to USB"; color: "white"; font.pixelSize: 23 }
                    MouseArea { id: mx; anchors.fill: parent; enabled: root.exportStatus!==4; onClicked: root.probe(3) }
                }
                Text { width: parent.width; color: root.exportStatus===1?"#86c7ac":"#a8b7c5"; font.pixelSize: 20; wrapMode: Text.WordWrap; text: root.exportStatus===1?"Saved to SensusWireless/wireless.log":root.exportStatus===2?"No writable USB drive.":root.exportStatus===3?"Export failed. Try another USB stick.":root.exportStatus===4?"Wait until the export finishes.":"Logs omit full IP addresses, network names and passwords." }
            }
        }
        Flickable {
            anchors.fill: parent; clip: true
            visible: root.full===1 && root.reportView!==0
            contentHeight: reportContent.height+40
            Column {
                id: reportContent
                x: 24; y: 20; width: panel.width-48; spacing: 12
                Rectangle {
                    width: parent.width; height: 55; radius: 8; color: "#2b3741"
                    Text { anchors.centerIn: parent; text: "‹ Back to diagnostics"; color: "white"; font.pixelSize: 22 }
                    MouseArea { anchors.fill: parent; onClicked: root.reportView=0 }
                }
                Text { width: parent.width; color: "white"; font.pixelSize: 29; font.bold: true; text: root.reportView===3?"Offline report QR":root.reportView===1?"Baseline routes":"Hotspot routes" }
                Text { visible: root.reportView===3; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 20; color: "#b7c8d6"; text: root.qrError?"Report too large or image write failed. Try baseline or hotspot separately.":root.qrImageFailed?"QR image could not load. Return and try again.":"Photograph the QR or scan it. It contains JSON only, no full IP addresses or passwords." }
                Image {
                    id: qrImage
                    visible: root.reportView===3 && root.qrEpoch>0 && !root.qrError
                    width: Math.min(parent.width,root.qrSize); height: width
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: root.qrEpoch>0?"../../data/report-"+(root.qrEpoch%2)+".bmp":""
                    cache: false; smooth: false; fillMode: Image.PreserveAspectFit
                }
                Row {
                    visible: root.reportView===3; width: parent.width; spacing: 8
                    Repeater {
                        model: 3
                        Rectangle {
                            width: (reportContent.width-16)/3; height: 56; radius: 8
                            color: index===root.qrMode?"#245143":"#2b3741"
                            Text { anchors.centerIn: parent; text: ["Both","Baseline","Hotspot"][index]; color: "white"; font.pixelSize: 21 }
                            MouseArea { anchors.fill: parent; onClicked: root.showQr(index) }
                        }
                    }
                }
                Text {
                    width: parent.width; visible: root.reportView!==3; wrapMode: Text.WordWrap
                    color: "#b7c8d6"; font.pixelSize: 19; text: "Masked private addresses. Interface, metric and route type as returned by the IHU."
                }
                Repeater {
                    model: root.reportView===1?root.baselineRows:root.reportView===2?root.hotspotRows:[]
                    Rectangle {
                        width: reportContent.width; height: rowText.implicitHeight+20; color: index%2?"#17212b":"#202d36"; radius: 5
                        Text { id: rowText; x: 10; y: 10; width: parent.width-20; text: modelData; color: "white"; font.pixelSize: 20; wrapMode: Text.WordWrap }
                    }
                }
                Text { visible: root.reportView!==3 && (root.reportView===1?root.baselineRows.length:root.hotspotRows.length)===0; color: "#b7c8d6"; font.pixelSize: 22; text: "No route details captured yet." }
            }
        }
    }
}
