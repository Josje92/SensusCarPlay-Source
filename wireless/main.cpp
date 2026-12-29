/* SPDX-License-Identifier: MIT
 * Diagnostic-only view host derived from upstream src/main.cpp.
 * No decoder, receiver, auto-start, process patching, or shared CarPlay state. */
#include "qt51.h"
enum { SCREEN_W=768, SCREEN_H=1024 };
void operator delete(void *) noexcept {}
void operator delete(void *, unsigned int) noexcept {}
static wchar_t g_dir[260],g_base[260];
#include "diagnostics.h"
#include "report.h"
#include "prototype_ui.h"
#include "export.h"
static volatile unsigned exportState=0;
static DWORD exportThread(void *) {
    unsigned result=stick::run(g_base);
    __atomic_store_n(&exportState,result,__ATOMIC_RELEASE);
    return 0;
}
static QString text(const wchar_t *s) { return QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s)); }

static struct {
  void (*construct)(void *);
  void (*will_done)(const void *, int);
  void (*did_done)(const void *, int);
  void (*full_screen)(const void *);
  void (*describe)(void *, void *name, void *spoken, void *icon, int slider, unsigned, unsigned, unsigned, int);
} ivi;
class SystemUi { public: Layout layout() const; };       /* only to get a method call that returns a struct */
typedef Layout (SystemUi::*LayoutFn)() const;
static LayoutFn ivi_layout;
static void *sysui;

static bool load_ivi()
{
  HANDLE dll = LoadLibraryW(L"IVIExtension.dll");
  if (!dll) { ihu_log(L"[host] IVIExtension.dll: error %u", GetLastError()); return false; }
  void *layout = 0;
  const struct { void **to; const wchar_t *name; } want[] = {
    { (void **)&ivi.construct, L"??0QIVIBuiltInSystemUI@@QAA@XZ" },
    { &layout, L"?getWidgetAttribute@QIVIBuiltInSystemUI@@QBA?AUSystemUI_LayoutInfo@@XZ" },
    { (void **)&ivi.will_done, L"?reportWillSetWidgetStateCompleted@QIVIBuiltInSystemUI@@QBAXW4PausingResult@1@@Z" },
    { (void **)&ivi.did_done, L"?reportDidSetWidgetStateCompleted@QIVIBuiltInSystemUI@@QBAXW4DrawingResult@1@@Z" },
    { (void **)&ivi.full_screen, L"?requestFullScreenView@QIVIBuiltInSystemUI@@QBAXXZ" },
    { (void **)&ivi.describe, L"?registerAppDescriptions@QIVIBuiltInSystemUI@@QAAXVQString@@00W4SliderType@1@III_N@Z" },
  };
  for (unsigned i = 0; i < sizeof want / sizeof *want; i++)
    if (!(*want[i].to = GetProcAddressW(dll, want[i].name))) { ihu_log(L"[host] IVIExtension.dll has no %s", want[i].name); return false; }
  static_assert(sizeof ivi_layout == sizeof layout, "a plain method pointer");
  memcpy(&ivi_layout, &layout, sizeof layout);
  sysui = ihu_alloc(1024);                               /* the real object is far smaller */
  ivi.construct(sysui);
  return true;
}

/* The collapsed tile shows a name and picture that the app gives. The unit would draw them over the open app too, so
 * there they are cleared. The called function takes over the three strings and frees them. */
static void describe(bool collapsed)
{
  wchar_t icon[300];
  void *s[3];
  wsprintfW(icon, L"%stile.png", g_dir);
  new (&s[0]) QString(text(collapsed ? L"Sensus Wireless" : L""));
  new (&s[1]) QString(text(L""));
  new (&s[2]) QString(text(collapsed ? icon : L""));
  ivi.describe(sysui, &s[0], &s[1], &s[2], 0, 0, 0, 0, 0);
}
// Qt 5.1 metadata: last two slots take an int and no arguments respectively.
#define NAMES "TileShell\0onWill\0\0onDid\0onFrame\0onFull\0onProbe\0onDraw"
#define ENTRY(i, at, n) { -1, n, 0, 8 * 16 - i * 16 + at }
static const struct { QByteArrayData d[8]; char s[sizeof NAMES]; } tile_strings = {
  { ENTRY(0,0,9), ENTRY(1,10,6), ENTRY(2,17,0), ENTRY(3,18,5), ENTRY(4,24,7), ENTRY(5,32,6), ENTRY(6,39,7), ENTRY(7,47,6) }, NAMES };
static const unsigned tile_data[] = {
  7,0,0,0,6,14,0,0,0,0,0,0,0,0,
  1,0,44,2,0x0a, 3,0,45,2,0x0a, 4,0,46,2,0x0a, 5,0,47,2,0x0a,
  6,1,48,2,0x0a, 7,0,51,2,0x0a,
  43,43,43,43,43,2,2,43,0 };
static void tile_metacall(QObject *o, QMetaObject::Call c, int id, void **a);
extern const QMetaObject *const object_meta __asm__("__imp_?staticMetaObject@QObject@@2UQMetaObject@@B");
static QMetaObject tile_meta = { 0, &tile_strings, tile_data, tile_metacall, 0, 0 };

enum { COLLAPSED = 2, TILE = 3, FULL = 4 };              /* Layout.state */
class TileShell : public QObject {
public:
    explicit TileShell(QQuickView *v):QObject(0),view(v),last(),shown(false),described(0),settle(0),shots(0) {}
    const QMetaObject *metaObject() const override { return &tile_meta; }
    int qt_metacall(QMetaObject::Call c,int id,void **a) override {
        id=QObject::qt_metacall(c,id,a);
        if(id>=0 && c==QMetaObject::InvokeMetaMethod) { if(id<6) tile_metacall(this,c,id,a); id-=6; }
        return id;
    }
    void onWill() { described=0; settle=15; ivi.will_done(sysui,1); }
    void onDid() { look(); ivi.did_done(sysui,0); settle=15; }
    void onFrame() {}
    void onFull() { if(sysui && last.state==TILE) ivi.full_screen(sysui); }
    void onProbe(int what) {
        if(last.state!=FULL || !shown) return;
        if(what==17){prototype_ui::stop(1);return;}
        if(what==15||what==16){if(!probe::active&&__atomic_load_n(&hardware::runState,__ATOMIC_ACQUIRE)!=1)prototype_ui::start(g_dir,(unsigned)(what-14));publishPrototype();return;}
        if(prototype_ui::active)return;
        if(what==10){if(!probe::active)hardware::start();return;}
        if(what>=11&&what<=13){if(!probe::active){auto s=diag::collect((unsigned)(what-10));hardware::capture((unsigned)(what-11),s);updateHardware();}return;}
        if(what==14 && __atomic_load_n(&hardware::runState,__ATOMIC_ACQUIRE)==1) return;
        if(what==8) { if(!probe::active) {auto s=diag::collect(2);report::capture(2,s);probe::begin(s);updateProbe();} return; }
        if(what==9) {probe::finish(5);updateProbe();return;}
        if(what>=102 && what<=114) {probe::reverse(what-100);updateProbe();return;}
        if((what>=4 && what<=7)||what==14||what==18) {
            unsigned next=qrEpoch+1, dim=report::image(g_base,what==18?5u:what==14?4u:(unsigned)(what-4),next);
            set("qrError",dim==0); if(dim) { qrEpoch=next; set("qrSize",dim); set("qrEpoch",qrEpoch); }
            return;
        }
        if(what==3) {
            if(__atomic_load_n(&exportState,__ATOMIC_ACQUIRE)==4) return;
            __atomic_store_n(&exportState,4u,__ATOMIC_RELEASE); set("exportStatus",4);
            HANDLE h=CreateThread(0,0,exportThread,0,0,0);
            if(h) CloseHandle(h); else __atomic_store_n(&exportState,3u,__ATOMIC_RELEASE);
            return;
        }
        if((what!=1 && what!=2) || shots>=20 || __atomic_load_n(&exportState,__ATOMIC_ACQUIRE)==4) return;
        ++shots;
        diag::Snapshot s=diag::collect((unsigned)what);
        report::capture((unsigned)what,s);
        set("adapterOk",s.adapterError==0); set("routeOk",s.routeError==0); set("ipOk",s.ipError==0);
        set("adapters",s.adapters); set("privateAdapters",s.privateAdapters); set("internalAdapters",s.internalAdapters);
        set("routes",s.routes); set("defaults",s.defaults); set("hotspotRoutes",s.hotspotRoutes); set("interfaces",s.interfaces);
        set("sampleStage",what);
        set("detailStage",what); set("detailEpoch",shots);
        set("ipReceived",s.received); set("ipNoRoute",s.noRoute);
        set("adapterError",s.adapterError); set("routeError",s.routeError); set("ipError",s.ipError);
        for(unsigned i=0;i<diag::adapterDetailCount;i++) {
            const auto &a=diag::adapterDetails[i];
            set("rowKind",1); set("rowAddrClass",a.addrClass); set("rowAddrMasked",a.addrMasked);
            set("rowPrefix",a.mask); set("rowViaClass",a.viaClass); set("rowViaMasked",a.viaMasked);
            set("rowSerial",++rowSerial);
        }
        for(unsigned i=0;i<diag::routeDetailCount;i++) {
            const auto &r=diag::routeDetails[i];
            set("rowKind",2); set("rowAddrClass",r.dstClass); set("rowAddrMasked",r.dstMasked);
            set("rowPrefix",r.prefix); set("rowViaClass",r.viaClass); set("rowViaMasked",r.viaMasked);
            set("rowInterface",r.iface); set("rowMetric",r.metric); set("rowType",r.type);
            set("rowSerial",++rowSerial);
        }
        set("sampleCount",shots);
    }
    void begin() { look(); settle=20; startTimer(100,Qt::CoarseTimer); }
protected:
    void timerEvent(QTimerEvent *) override {
        if(settle>0) { --settle; look(); }
        if(probe::active) {look();if(last.state!=FULL||!shown)probe::finish(5);else probe::tick();}
        if(prototype_ui::active){look();prototype_ui::tick(last.state==FULL&&shown);}
        publishPrototype();updateProbe();updateHardware();
        unsigned e=__atomic_load_n(&exportState,__ATOMIC_ACQUIRE);
        if(e!=reportedExport) { reportedExport=e; set("exportStatus",e); }
    }
private:
    void publishPrototype(){const auto &r=prototype_ui::last;set("ptActive",prototype_ui::active);set("ptStopping",prototype_ui::stopping);set("ptCount",experiment::count);set("ptElapsed",r.elapsed);set("ptReceiver",r.receiver);set("ptReceiverError",r.receiverError);set("ptBt",r.bt);set("ptBtError",r.btError);set("ptApMode",r.apMode);set("ptApKnown",r.apKnown);set("ptApChanged",r.apChanged);set("ptApError",r.apError);set("ptPort",r.port);set("ptBonjour",r.bonjour);set("ptDiscovered",r.discovered);set("ptSyn",r.syn);set("ptJoined",r.joined);set("ptSession",r.session);set("ptLive",r.live);set("ptMain",r.main);set("ptMap",r.map);set("ptLaunchError",r.launchError);}
    void updateHardware() {
        unsigned status=__atomic_load_n(&hardware::runState,__ATOMIC_ACQUIRE);
        set("hwStatus",status);
        if(status==2) {const auto &h=hardware::inventory;unsigned files=0,parsed=0,bits=0;for(unsigned i=0;i<hardware::FileCount;i++){if(h.f[i].state)++files;if(h.f[i].state>=3)++parsed;bits|=h.f[i].bits|h.f[i].loadedBits;}set("hwFiles",files);set("hwParsed",parsed);set("hwBits",bits);set("hwDriverError",h.registryError);set("hwDrivers",h.driverCount);set("hwWifiHints",h.hints[0]);}
        for(unsigned i=0;i<3;i++){const auto &n=hardware::network[i];set(i==0?"hwNet0":i==1?"hwNet1":"hwNet2",n.valid?(n.routeError?-2:(int)n.routes):-1);set(i==0?"hwHot0":i==1?"hwHot1":"hwHot2",n.valid&&!n.routeError?(int)n.hotspotRoutes:-1);}
    }
    void updateProbe() {
        const auto &r=probe::result;
        set("netActive",probe::active);set("netAddr",probe::addr);set("netStage",r.stage);set("netErr",r.err);
        set("netAccepted",r.accepted);set("netHttp",r.http);set("netSyn",r.syn);set("netEstablished",r.established);set("netTcpTable",r.tcpTableOk);
        set("netReverse",r.reverse);set("netReverseErr",r.reverseErr);set("netElapsed",r.elapsed);set("netCount",probe::count);
    }
    void set(const char *name,int v) { QObject *r=reinterpret_cast<QObject*>(view->rootObject()); if(r) r->setProperty(name,QVariant(v)); }
    void look() {
        Layout l=(reinterpret_cast<SystemUi*>(sysui)->*ivi_layout)();
        int now=l.state==COLLAPSED?1:2;
        if(described!=now) { described=now; describe(now==1); }
        bool visible=(l.state==TILE || l.state==FULL) && l.w>0 && l.h>0;
        if(memcmp(&l,&last,sizeof l)) {
            last=l;
            if(visible) {
                int y=l.y,h=l.h;
                if(l.state==TILE && l.free_y>l.y && l.free_y<l.y+l.h) { h-=l.free_y-l.y; y=l.free_y; }
                set("placeX",l.x); set("placeY",y); set("placeWidth",l.w>SCREEN_W?SCREEN_W:l.w);
                set("placeHeight",h>SCREEN_H?SCREEN_H:h); set("full",l.state==FULL);
            }
        }
        if(visible==shown) return;
        shown=visible; set("activePane",visible);
        if(visible) { view->as<QWindow>()->show(); view->as<QWindow>()->requestActivate(); }
        else view->as<QWindow>()->hide();
    }
    QQuickView *view; Layout last; bool shown; int described,settle; unsigned shots,reportedExport=0,rowSerial=0,qrEpoch=0;
};
static void tile_metacall(QObject *o,QMetaObject::Call c,int id,void **a) {
    if(c!=QMetaObject::InvokeMetaMethod) return;
    TileShell *t=static_cast<TileShell*>(o);
    switch(id) { case 0:t->onWill();break;case 1:t->onDid();break;case 2:t->onFrame();break;case 3:t->onFull();break;case 4:t->onProbe(*(int*)a[1]);break;case 5:break; }
}
static void link(void *from, const char *signal, TileShell *to, const char *slot)
{
  /* "2" and "1" are what Qt's SIGNAL and SLOT macros put in front */
  QMetaObject::Connection c = QObject::connect(reinterpret_cast<QObject *>(from), signal, to, slot, Qt::AutoConnection);
  if (!c.d) {
    wchar_t w[64];
    int i = 0;
    for (; signal[i] && i < 63; i++) w[i] = signal[i];
    w[i] = 0;
    ihu_log(L"[host] NOT connected: %s", w);
  }
}

static void on_qt_message(QtMsgType kind, const QMessageLogContext &, const QString &s) { ihu_log(L"[qt %d] %s", (int)kind, (const wchar_t *)s.utf16()); }

/* ---- start ---- */

/* QtArbiter passes the ID of this run and the package ID. Qt reads them to register the process with the unit, so they
 * must reach it; CE leaves the program's name out of the command line, and it is put back in front. */
static char *g_argv[18];
static int g_argc;
static void read_arguments()
{
  static char buf[1200];
  int o = 0;
  bool quoted = false;
  g_argv[g_argc++] = buf;
  const char *name = "SensusWireless.exe";
  while ((buf[o++] = *name++)) {}
  for (const wchar_t *c = ihu_cmdline; c && *c && g_argc < 17 && o < 1190;) {
    if (*c == ' ' || *c == '\t') { c++; continue; }
    g_argv[g_argc++] = buf + o;
    for (; *c && o < 1190 && (quoted || (*c != ' ' && *c != '\t')); c++) {
      if (*c == '"') quoted = !quoted;
      else buf[o++] = *c < 128 ? (char)*c : '?';
    }
    buf[o++] = 0;
  }
}
extern "C" int ihu_main(void) {
    wchar_t path[320];
    int n=(int)GetModuleFileNameW(0,g_dir,260);
    if(n<=0 || n>=260) return 1;
    while(n>0 && g_dir[n-1]!=L'\\') --n;
    if(n<2) return 1;
    g_dir[n]=0;
    for(--n;n>0 && g_dir[n-1]!=L'\\';--n) {}
    for(int i=0;i<n;i++) g_base[i]=g_dir[i];
    wsprintfW(path,L"%sdata",g_base); CreateDirectoryW(path,0);
    wsprintfW(path,L"%sdata\\wireless.log",g_base);
    HANDLE old=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(old!=INVALID_HANDLE_VALUE) { DWORD size=GetFileSize(old,0); CloseHandle(old); if(size>150000) DeleteFileW(path); }
    ihu_log_to_file(path); ihu_log(L"Sensus Wireless 0.5.0; manual wireless prototype");
    read_arguments();
    qInstallMessageHandler(on_qt_message);
    new(ihu_alloc(1024)) QGuiApplication(g_argc,g_argv,0x050100);
    QQuickView *view=new(ihu_alloc(1024)) QQuickView(0);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->as<QWindow>()->resize(SCREEN_W,SCREEN_H);
    view->as<QQuickWindow>()->setColor(QColor(Qt::transparent));
    if(!load_ivi()) return 2;
    tile_meta.superdata=object_meta;
    TileShell *shell=new(ihu_alloc(sizeof(TileShell)+64)) TileShell(view);
    link(view,"2frameSwapped()",shell,"1onFrame()");
    link(sysui,"2notifyWillSetWidgetState()",shell,"1onWill()");
    link(sysui,"2notifyDidSetWidgetState()",shell,"1onDid()");
    wsprintfW(path,L"%sqml\\main.qml",g_dir);
    view->setSource(QUrl::fromLocalFile(text(path)));
    if(!view->rootObject()) { wsprintfW(path,L"%sqml\\problem.qml",g_dir); view->setSource(QUrl::fromLocalFile(text(path))); }
    if(!view->rootObject()) return 1;
    link(view->rootObject(),"2wantsFullScreen()",shell,"1onFull()");
    link(view->rootObject(),"2probe(int)",shell,"1onProbe(int)");
    shell->begin();
    return QGuiApplication::exec();
}

