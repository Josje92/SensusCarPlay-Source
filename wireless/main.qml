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
    property int ptActive: 0; property int ptStopping: 0; property int ptCount: 0; property int ptElapsed: 0
    property int ptReceiver: 0; property int ptReceiverError: 0; property int ptBt: 0; property int ptBtError: 0
    property int ptApMode: 0; property int ptApKnown: 0; property int ptApChanged: 0; property int ptApError: 0
    property int ptPort: 0; property int ptBonjour: 0; property int ptDiscovered: 0; property int ptSyn: 0; property int ptJoined: 0
    property int ptSession: 0; property int ptLive: 0; property int ptMain: 0; property int ptMap: 0; property int ptLaunchError: 0
    property int hwStatus: 0; property int hwFiles: 0; property int hwParsed: 0; property int hwBits: 0
    property int hwDriverError: -1; property int hwDrivers: 0; property int hwWifiHints: 0
    property int hwNet0: -1; property int hwNet1: -1; property int hwNet2: -1
    property int hwHot0: -1; property int hwHot1: -1; property int hwHot2: -1
    property int netActive: 0; property int netAddr: 0; property int netStage: 0; property int netErr: 0
    property int netAccepted: 0; property int netHttp: 0; property int netSyn: 0; property int netEstablished: 0; property int netTcpTable: 0
    property int netReverse: 0; property int netReverseErr: 0; property int netElapsed: 0; property int netCount: 0
    function netIp(n) { return ((n>>>24)&255)+"."+((n>>>16)&255)+"."+((n>>>8)&255)+"."+(n&255) }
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
        qrMode=mode; reportView=3; root.probe(mode===5?18:mode===4?14:4+mode)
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
                Text { text: "0.5.0  •  IHU 3.2  •  Wireless prototype"; color: "#94a9bb"; font.pixelSize: 19 }
                Text { width: parent.width; text: "Park the car. Unplug the phone and close CarPlay Full. No vehicle network settings are changed by this app."; color: "#e5bf74"; font.pixelSize: 21; wrapMode: Text.WordWrap }
                Rectangle { width: parent.width; height: 65; radius: 8; color: "#245143"
                    Text { anchors.centerIn: parent; text: "Wireless CarPlay test"; color: "white"; font.pixelSize: 24 }
                    MouseArea { anchors.fill: parent; onClicked: root.reportView=6 }
                }
                Rectangle { width: parent.width; height: 65; radius: 8; color: "#254965"
                    Text { anchors.centerIn: parent; text: "Wi-Fi capability survey"; color: "white"; font.pixelSize: 24 }
                    MouseArea { anchors.fill: parent; onClicked: root.reportView=5 }
                }
                Rectangle { width: parent.width; height: 65; radius: 8; color: "#254965"
                    Text { anchors.centerIn: parent; text: "Run connectivity tests"; color: "white"; font.pixelSize: 24 }
                    MouseArea { anchors.fill: parent; onClicked: root.reportView=4 }
                }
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
                Text { width: parent.width; text: "A route alone does not prove that the phone can reach the IHU. Use Run connectivity tests above to verify reachability."; color: "#91a4b3"; font.pixelSize: 18; wrapMode: Text.WordWrap }
                Rectangle {
                    width: parent.width; height: 65; radius: 8; color: mx.pressed?"#40515e":"#2b3741"; opacity: root.exportStatus===4?0.45:1
                    Text { anchors.centerIn: parent; text: root.exportStatus===4?"Exporting…":"Export log to USB"; color: "white"; font.pixelSize: 23 }
                    MouseArea { id: mx; anchors.fill: parent; enabled: root.exportStatus!==4; onClicked: root.probe(3) }
                }
                Text { width: parent.width; color: root.exportStatus===1?"#86c7ac":"#a8b7c5"; font.pixelSize: 20; wrapMode: Text.WordWrap; text: root.exportStatus===1?"Saved to SensusWireless/wireless.log":root.exportStatus===2?"No writable USB drive.":root.exportStatus===3?"Export failed. Try another USB stick.":root.exportStatus===4?"Wait until the export finishes.":"Logs omit full IP addresses, network names and passwords." }
            }
        }
        Flickable {
            anchors.fill: parent; clip: true; visible: root.full===1 && root.reportView===4
            contentHeight: testPanel.height+40
            Column {
                id: testPanel; x: 24; y: 20; width: panel.width-48; spacing: 12
                Rectangle { width: parent.width; height: 55; radius: 8; color: "#2b3741"
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 22; text: "‹ Back to diagnostics" }
                    MouseArea { anchors.fill: parent; onClicked: { root.probe(9); root.reportView=0 } }
                }
                Text { text: "Connectivity tests"; color: "white"; font.pixelSize: 32; font.bold: true }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#e5bf74"; font.pixelSize: 20; text: "Parked only. Close CarPlay Full. Use Bluetooth internet and connect your iPad to Volvo Wi-Fi. Test runs for 120 seconds or until stopped." }
                Rectangle { width: parent.width; height: 62; radius: 8; color: root.netActive?"#75402c":"#245143"
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: root.netActive?"Stop & save test":"Start test" }
                    MouseArea { anchors.fill: parent; onClicked: root.probe(root.netActive?9:8) }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 23; color: "#b7c8d6"; text: root.netStage===0?"Ready":root.netStage===4?"Setup failed: "+root.netErr+(root.netErr===3?" (no private adapter)":""):root.netActive?"Listening • "+(120-root.netElapsed)+"s left":"Test saved" }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 23; color: "white"; text: root.netActive?"Open in iPad Safari:\nhttp://"+root.netIp(root.netAddr)+":18765/":"Start to show the private test URL." }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#a8c9dc"; font.pixelSize: 22; text: "TCP accepted: "+root.netAccepted+"  •  HTTP replies: "+root.netHttp+"\nTCP SYN / established peak: "+(root.netTcpTable?root.netSyn+" / "+root.netEstablished:"unavailable") }
                Rectangle { width: parent.width; height: 1; color: "#35424c" }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 23; color: "white"; text: "Optional Mac return test"; font.bold: true }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 19; color: "#b7c8d6"; text: "Connect Mac to Volvo Wi-Fi and run the test server from the repo. Select its IP's last number (192.168.55.x)." }
                Row { spacing: 8; width: parent.width
                    Rectangle { width: 75; height: 54; radius: 6; color: "#2b3741"; Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 28; text: "−" } MouseArea { anchors.fill: parent; onClicked: macHost.n=Math.max(2,macHost.n-1) } }
                    Rectangle { id: macHost; property int n: 9; width: 195; height: 54; radius: 6; color: "#19252e"; Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 22; text: "192.168.55."+macHost.n } }
                    Rectangle { width: 75; height: 54; radius: 6; color: "#2b3741"; Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 28; text: "+" } MouseArea { anchors.fill: parent; onClicked: macHost.n=Math.min(14,macHost.n+1) } }
                    Rectangle { width: Math.max(100,testPanel.width-369); height: 54; radius: 6; color: "#254965"; opacity: root.netActive?1:0.4; Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 21; text: "Test" } MouseArea { anchors.fill: parent; enabled: root.netActive; onClicked: root.probe(100+macHost.n) } }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 20; color: "#a8c9dc"; text: "Return: "+(["Not run","Connecting","TCP connected","Waiting HTTP","HTTP OK","Socket error","Timeout","Invalid reply"][root.netReverse]||"Unknown")+" ("+root.netReverseErr+")" }
                Rectangle { width: parent.width; height: 62; radius: 8; color: "#245143"; opacity: root.netCount>0?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: "Show test QR ("+root.netCount+")" }
                    MouseArea { anchors.fill: parent; enabled: root.netCount>0; onClicked: {root.probe(9);root.showQr(3)} }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 18; color: "#91a4b3"; text: "No firewall, route, Bluetooth or DIM changes. Test IP shown locally only; QR contains masked addresses and results." }
            }
        }
        Flickable {
            anchors.fill: parent; clip: true; visible: root.full===1 && root.reportView===5
            contentHeight: hwPanel.height+40
            Column {
                id: hwPanel; x: 24; y: 20; width: panel.width-48; spacing: 10
                Rectangle { width: parent.width; height: 55; radius: 8; color: "#2b3741"
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 22; text: "‹ Back to diagnostics" }
                    MouseArea { anchors.fill: parent; onClicked: root.reportView=0 }
                }
                Text { text: "Wi-Fi capability survey"; color: "white"; font.pixelSize: 30; font.bold: true }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#e5bf74"; font.pixelSize: 20; text: "Parked only. Close CarPlay Full. Reads known file metadata and driver descriptors; never changes vehicle settings." }
                Rectangle { width: parent.width; height: 62; radius: 8; color: "#245143"; opacity: root.hwStatus===1?0.45:1
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: root.hwStatus===1?"Reading capabilities…":root.hwStatus===2?"Repeat inventory":"Read capabilities" }
                    MouseArea { anchors.fill: parent; enabled: root.hwStatus!==1; onClicked: root.probe(10) }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#a8c9dc"; font.pixelSize: 19; text: root.hwStatus===2?("Files visible: "+root.hwFiles+" / 15 • PE readable: "+root.hwParsed+"\nActive driver entries: "+(root.hwDriverError===0?root.hwDrivers:"unavailable")+" • Wi-Fi name hints: "+root.hwWifiHints):root.hwStatus===3?"Inventory could not start.":"Inventory has no vehicle commands or password reads." }
                Rectangle { width: parent.width; height: 1; color: "#35424c" }
                Text { width: parent.width; color: "white"; font.pixelSize: 23; font.bold: true; text: "Network comparison" }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#b7c8d6"; font.pixelSize: 19; text: "Use normal Sensus settings. Return here for each capture; you can skip any unavailable scenario." }
                Repeater { model: 3
                    Rectangle { width: hwPanel.width; height: 76; radius: 8; color: "#254965"
                        Column { anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter; color: "white"; font.pixelSize: 21; text: ["1. Hotspot OFF • BT internet OFF","2. Hotspot ON • BT internet OFF","3. Hotspot ON • BT internet ON"][index] }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; color: "#b7d5e8"; font.pixelSize: 18; property int n: [root.hwNet0,root.hwNet1,root.hwNet2][index]; property int h: [root.hwHot0,root.hwHot1,root.hwHot2][index]; text: n===-1?"Tap to capture":n===-2?"Route read failed • tap to retry":"Saved: "+n+" routes, "+h+" hotspot • tap to repeat" }
                        }
                        MouseArea { anchors.fill: parent; onClicked: root.probe(11+index) }
                    }
                }
                Rectangle { width: parent.width; height: 62; radius: 8; color: "#245143"; opacity: root.hwStatus!==1&&(root.hwStatus===2||root.hwNet0!==-1||root.hwNet1!==-1||root.hwNet2!==-1)?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: "Show Wi-Fi report QR" }
                    MouseArea { anchors.fill: parent; enabled: parent.opacity===1; onClicked: root.showQr(4) }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#91a4b3"; font.pixelSize: 18; text: "Return to your original Sensus settings. Exported data is counts and known API flags only. API presence does not prove access point support." }
            }
        }
        Flickable {
            anchors.fill: parent; clip: true; visible: root.full===1 && root.reportView===6
            contentHeight: ptPanel.height+40
            Column {
                id: ptPanel; x: 24; y: 20; width: panel.width-48; spacing: 10
                Rectangle { width: parent.width; height: 55; radius: 8; color: "#2b3741"; opacity: root.ptActive?0.45:1
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 22; text: "‹ Back to diagnostics" }
                    MouseArea { anchors.fill: parent; enabled: !root.ptActive; onClicked: root.reportView=0 }
                }
                Text { text: "Wireless CarPlay test"; color: "white"; font.pixelSize: 30; font.bold: true }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#e5bf74"; font.pixelSize: 19; text: "PARKED ONLY. Unplug iPhone; close other CarPlay apps. Both tests may turn on the Volvo hotspot. No audio, display, firewall or internet-source changes. Stop before driving." }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#b7c8d6"; font.pixelSize: 19; text: "Set Bluetooth internet OFF for A, ON for B in the normal settings before starting. Keep Bluetooth enabled on iPhone. Unlock and accept the CarPlay prompt if shown." }
                Row { width: parent.width; spacing: 8
                    Repeater { model: 2
                        Rectangle { width: (ptPanel.width-8)/2; height: 66; radius: 8; color: "#245143"; opacity: root.ptActive?0.45:1
                            Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 21; text: index===0?"A: No BT internet":"B: With BT internet" }
                            MouseArea { anchors.fill: parent; enabled: !root.ptActive; onClicked: root.probe(15+index) }
                        }
                    }
                }
                Rectangle { width: parent.width; height: 62; radius: 8; color: "#75402c"; opacity: root.ptActive&&!root.ptStopping?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 23; text: root.ptStopping?"Stopping helpers…":"Stop & save test" }
                    MouseArea { anchors.fill: parent; enabled: root.ptActive&&!root.ptStopping; onClicked: root.probe(17) }
                }
                Text { width: parent.width; color: "#a8c9dc"; font.pixelSize: 19; wrapMode: Text.WordWrap; text: root.ptLaunchError?"Start error: "+root.ptLaunchError:root.ptActive?("Test running • "+Math.max(0,180-root.ptElapsed)+" s left"):root.ptCount?"Test saved":"Ready" }
                Text { width: parent.width; color: "white"; font.pixelSize: 21; wrapMode: Text.WordWrap; text: "Bluetooth: "+(["Not started","Starting","Service available","Phone connected","iAP2 replies","Identity accepted","MFi trusted","CarPlay requested","Wi-Fi sent","Start sent"][root.ptBt]||"Unknown")+" ("+root.ptBtError+")\nHotspot: "+(["Unknown","Off","Client mode","On"][root.ptApMode]||"Unknown")+" • credentials available: "+(root.ptApKnown?"yes":"no")+" • error "+root.ptApError }
                Text { width: parent.width; color: "white"; font.pixelSize: 21; wrapMode: Text.WordWrap; text: "Receiver: "+(["Not started","Starting","Waiting for private adapter","Listening","Session live","Stopped with error","Stopped"][root.ptReceiver]||"Unknown")+" ("+root.ptReceiverError+")\nPrivate port: "+(root.ptPort||"none")+" • Bonjour: "+root.ptBonjour+" • discovered: "+root.ptDiscovered+"\nTCP SYN / accepted: "+root.ptSyn+" / "+root.ptJoined+" • sessions: "+root.ptSession+"\nFrames received — main: "+root.ptMain+" • DIM: "+root.ptMap }
                Rectangle { width: parent.width; height: 62; radius: 8; color: "#245143"; opacity: !root.ptActive&&root.ptCount?1:0.45
                    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: "Show wireless test QR ("+root.ptCount+")" }
                    MouseArea { anchors.fill: parent; enabled: !root.ptActive&&root.ptCount>0; onClicked: root.showQr(5) }
                }
                Text { width: parent.width; wrapMode: Text.WordWrap; color: "#91a4b3"; font.pixelSize: 18; text: "Restore your original Volvo hotspot setting after testing. No actual screen drawing in this prototype. If the test cannot stop, restart Sensus while parked." }
            }
        }
        Flickable {
            anchors.fill: parent; clip: true
            visible: root.full===1 && root.reportView!==0 && root.reportView!==4 && root.reportView!==5 && root.reportView!==6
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
                        model: 6
                        Rectangle {
                            width: (reportContent.width-40)/6; height: 56; radius: 8
                            color: index===root.qrMode?"#245143":"#2b3741"
                            Text { anchors.centerIn: parent; text: ["Both","Base","Hotspot","TCP","Wi-Fi","Air"][index]; color: "white"; font.pixelSize: 21 }
                            MouseArea { anchors.fill: parent; enabled: (index!==4||root.hwStatus!==1)&&(index!==5||!root.ptActive); onClicked: root.showQr(index) }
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
