/* SPDX-License-Identifier: MIT
 * The view program of a tile app on the unit: QtArbiter starts it, it opens a see-through Qt window over the whole
 * screen, answers the HMI, and tells qml/main.qml where to draw. The app itself is that QML file.
 *
 * What the HMI expects was learnt from sls13n's sensus-sdk and sensus-capture and from aaayd's SensusDoom; this code is
 * written anew. No Volvo files and no Qt headers are needed to build it. It is the host of apps/slint-showcase without
 * the drawing. */
#include "qt51.h"
enum { SCREEN_W = 768, SCREEN_H = 1024 };

void operator delete(void *) noexcept {}                 /* Qt objects here live as long as the process */
void operator delete(void *, unsigned int) noexcept {}

static wchar_t g_dir[260], g_base[260];                  /* "\HDD3\Qt\0x000000E7\app\" and the folder above it */
#include "shared.h"
#include "decoder.h"
#include "paint.h"
#include "input.h"
#include "export.h"
#include "wipe.h"
#define ihu_log(text,...) ihu_log(L"%u " text,GetTickCount(),##__VA_ARGS__)
#include "voice.h"
#undef ihu_log
#include "shell.h"
// ---- the middle screen's way into the decoder
static hw::Counter watching;                             // the app is on the screen, whole or in its tile, and a session is on
alignas(8) static unsigned char work[projection::LiveInput::Room+projection::Queue::Capacity];
static projection::LiveInput input(work);
static bool resumed=true;
static bool never() { return false; }
static bool mainPaused() { if(watching.get()) return false; resumed=true; return true; }
static void mainWant() { shared::area->wantMain=1; }
static const hw::Byte *mainPeek(hw::U &n,hw::U &w,hw::U &h,bool) {
  if(resumed) { resumed=false; input.attach(shared::area); mainWant(); }
  if(!input.step(GetTickCount())) return 0;
  n=input.size;
  if(projection::inspect(input.data,n).mask&projection::NalSps) { w=(unsigned)input.w; h=(unsigned)input.h; }
  return input.data;
}
static void mainPop() { input.prepared=false; }
static void startDecoder() {
  hw::ended.put(0); hw::broken.put(0); resumed=true;
  hw::source={never,mainPaused,mainPeek,mainPop,mainWant};
  HANDLE h=CreateThread(0,0,hw::run,0,0,0);
  if(h) CloseHandle(h); else { ihu_log(L"[host] no thread for the decoder, error %u",GetLastError()); hw::ended.put(0x10000|116); }
}

/* ---- the object that gets Qt's signals ---- */

class TileShell : public QObject {
public:
  explicit TileShell(QQuickView *v) : QObject(0), view(v), last(), shown(false), changing(false), described(0), frames(0), settle(0), blank(0) {}
  const QMetaObject *metaObject() const override { return &tile_meta; }
  int qt_metacall(QMetaObject::Call c, int id, void **a) override
  {
    id = QObject::qt_metacall(c, id, a);
    if (id >= 0 && c == QMetaObject::InvokeMetaMethod) { if (id < 6) tile_metacall(this, c, id, a); id -= 6; }
    return id;
  }

  // The buttons for play, next and previous come as keys, to the app that has the car's sound. After shell.cpp of
  // SensusAndroidAutoPlus by aaayd. At times only the end of a press is told.
  int pressed=0; unsigned keysLogged=0;
  bool eventFilter(QObject *,QEvent *e) override {
    const int type=e->type();
    if(type!=QEvent::KeyPress && type!=QEvent::KeyRelease) return false;
    QKeyEvent *k=reinterpret_cast<QKeyEvent*>(e);
    const int code=k->key(),key=code==0x01000080 || code==0x01000085 || code==0x01000086 ? 3 : code==0x01000083 ? 4 : code==0x01000082 ? 5 : 0;
    if(keysLogged++<200) ihu_log(L"[host] key %x %s",code,type==QEvent::KeyPress ? L"down" : L"up");
    if(!key) return false;
    if(k->isAutoRepeat()) return true;
    const bool now=type==QEvent::KeyPress || pressed!=key;
    pressed=type==QEvent::KeyPress ? key : 0;
    if(now && shared::area && shared::area->status.now) { shared::press((unsigned)key); voice::again=1; }
    return true;
  }

  /* A change of place begins, or only a swipe: agree, and stay visible until it is known how it ends. */
  void onWill() { changing = true; described = 0; settle = SETTLE; ivi.will_done(sysui, 1 /* no capture */); }
  /* It is done. Answer at once: waiting for a new frame leaves the unit's spinner up. */
  void onDid() { changing = false; look(); ivi.did_done(sysui, 0 /* drawn */); settle = SETTLE; }
  void onFrame() { if (!frames++) ihu_log(L"[host] first frame"); }
  void onFull() { ihu_log(L"[host] asking for full screen"); if (sysui) ivi.full_screen(sysui); }

  check::Status seen={};
  DWORD readAt=0,changedAt=0;
  int running=0;                                         // 1 checking, 2 done, 3 gone without a word, 4 did not start
  void state(int s) { running=s; set("running",s); }
  void publish() {
    const struct { const char *name; unsigned value; } all[]={
      {"ms",seen.ms},{"step",seen.step},{"problem",seen.problem},{"wall",seen.wall},{"shownToPhone",seen.shown},{"phone",seen.phone},{"asked",seen.asked},
      {"joined",seen.joined},{"paired",seen.paired},{"verified",seen.verified},{"chip",seen.chip},{"session",seen.session},{"offers",seen.offers},{"live",seen.live},
      {"mainPictures",seen.main},{"mainWidth",seen.mainWidth},{"mainHeight",seen.mainHeight},{"mapPictures",seen.map},{"mapWidth",seen.mapWidth},{"mapHeight",seen.mapHeight},
      {"exported",seen.exported},{"now",seen.now},{"mapDecoder",seen.decoder},{"mapDrawn",seen.drawn},{"mapDisplay",seen.display},{"soundKind",seen.soundKind},{"sounded",seen.sounded},{"saving",seen.saving}};
    for(auto &v:all) set(v.name,(int)v.value);
  }
  void readStatus() {
    const DWORD now=GetTickCount();
    if(running>1 || now-readAt<500) return;
    readAt=now;
    const check::Status s=shared::area ? shared::area->status : check::Status{};
    if(s.magic==check::Magic && (s.run!=seen.run || s.ms!=seen.ms || s.step!=seen.step)) {
      const bool first=!seen.magic;
      seen=s; changedAt=now; publish();
      if(s.step==check::StepDone) state(2); else if(running!=1 && !first) state(1);
    }
    if(running==1 && now-changedAt>15000) state(3);
  }
  // The Bluetooth test: 0 none, 1 it works, 2 it is over, 3 gone without a word
  int blue=0; DWORD blueAt=0; unsigned blueBeat=0;
  void readBlue() {
    if(!shared::area) return;
    auto &b=shared::area->blue;
    if(blue!=1) { if(blue || !b.beat || b.done) return; blue=1; blueAt=GetTickCount(); }      // one that an earlier window has started
    if(b.beat!=blueBeat) { blueBeat=b.beat; blueAt=GetTickCount(); }
    if(__atomic_load_n(&b.done,__ATOMIC_ACQUIRE)) blue=2; else if(GetTickCount()-blueAt>15000) { blue=3; shared::area->stop=1; }
    if(blue==1 && running>1) b.stop=1;
    set("hotspot",(int)b.hotspot); set("knocks",(int)b.knocks); set("way",(int)b.way);
    set("blueStep",(int)b.step); set("blueError",(int)b.error); set("blue",blue);
  }
  // The picture of the middle screen: on as long as there is somebody to see it.
  void watch() {
    const bool on=shared::area && running==1 && shown && shared::area->status.now && !hw::ended.get() && !hw::broken.get();
    if(on!=(watching.get()!=0)) { watching.put(on); hw::motion.takes.put(on); set("playing",on); if(!on) view->as<QQuickWindow>()->update(); ihu_log(on ? L"[host] CarPlay on the screen" : L"[host] CarPlay off the screen, %u pictures drawn",hw::motion.drawn.get()); }
    if(on && hw::motion.ready.get()) view->as<QQuickWindow>()->update();
    const int bad=(int)(hw::broken.get() ? hw::broken.get() : hw::ended.get()&0xffff);
    if(bad!=mainError) { mainError=bad; set("mainError",bad); }
  }
  int mainError=0;
  void onProbe(int what) {
    if(what>=0x1000000) { if(shared::area && watching.get()) shared::touch((unsigned)what&0xffffff); return; }
    if(what==2) { set("exported",(int)stick::run(g_base)); return; }
    if(what==3) { if(shared::area) shared::area->stop=1; return; }
    if(what==5) {
      if(!shared::area) return;
      if(blue==1) { shared::area->blue.stop=1; return; }
      if(running==1) return;
    }
    if(blue==1) return;
    if(what==4) {
      // Not while a receiver works, also one that this app has not noticed yet.
      if(running==1 || (!running && shared::area && shared::area->status.step && shared::area->status.step!=check::StepDone)) return;
      ihu_log_end();
      const unsigned left=wipe::run(g_base);
      if(shared::area) { shared::clear(); memset(shared::area->sound,0,sizeof shared::area->sound); memset(shared::area->mic,0,sizeof shared::area->mic); shared::area->status=check::Status{}; }
      seen=check::Status{};
      publish(); state(0);
      set("wiped",left ? 2 : 1);
      return;
    }
    if((what!=1 && what!=5) || running==1) return;
    const bool air=what==5;
    set("wiped",0); blue=0; set("blue",0);
    wchar_t path[320];
    if(!shared::area) { state(4); return; }
    if((hw::ended.get() && hw::ended.get()!=(0x10000|114)) || hw::broken.get()) { if(hw::ended.get()) startDecoder(); else hw::broken.put(0); }
    shared::area->status=check::Status{};
    memset(&shared::area->blue,0,sizeof shared::area->blue); memset(&shared::area->air,0,sizeof shared::area->air); blueBeat=0;
    shared::area->air.on=air;
    seen=check::Status{};
    publish();
    wsprintfW(path,L"%sSensusCarPlayReceiver.exe",g_dir);
    if(!ihu_spawn(path,0)) { ihu_log(L"[host] the receiver did not start, error %u",GetLastError()); state(4); return; }
    changedAt=GetTickCount();
    state(1);
    if(!air) return;
    set("blueStep",0); set("blueError",0); set("hotspot",0); set("knocks",0); set("way",0);
    wsprintfW(path,L"%sSensusCarPlayBluetooth.exe",g_dir);
    if(ihu_spawn(path,0)) { blue=1; blueAt=GetTickCount(); }
    else { ihu_log(L"[host] the wireless test did not start, error %u",GetLastError()); blue=3; shared::area->stop=1; }
    set("blue",blue);
  }
  void begin() {
    set("nativeHost",1);
    if(shared::open()) { startDecoder(); voice::begin(); }
    readStatus();
    if(!sysui) return;
    look();
    settle=SETTLE;
    startTimer(20,Qt::CoarseTimer);
  }

protected:
  void timerEvent(QTimerEvent *) override {
    readStatus(); readBlue();
    watch();
    // This app is for the whole screen: whenever it is opened, it asks for it, twice at most.
    // Not after Home, or nobody could leave it.
    if (wantFull && !changing && last.state == TILE && (int)(GetTickCount() - fullAt) >= 0) { --wantFull; fullAt = GetTickCount() + 2500; onFull(); }
    if (settle > 0) {                                    /* the unit may settle the place a little after its signal */
      settle--;
      if (settle % 12 == 0 && sysui) look();
      if (shown && !frames && ++blank % 100 == 0) {      /* shown for two seconds, nothing drawn: show it again */
        ihu_log(L"[host] nothing drawn yet, showing the window again");
        view->as<QWindow>()->hide();
        view->as<QWindow>()->show();
        if (blank < 500) settle = SETTLE;
      }
    }
  }


private:
  void set(const char *name, int v)
  {
    QObject *root = reinterpret_cast<QObject *>(view->rootObject());
    if (root) root->setProperty(name, QVariant(v));
  }

  enum { SETTLE = 300 };                                 /* beats: six seconds */

  void look()
  {
    SystemUi *ui = reinterpret_cast<SystemUi *>(sysui);
    Layout l = (ui->*ivi_layout)();
    int now = l.state == COLLAPSED ? 1 : 2;
    if (described != now) { described = now; describe(now == 1); }
    if (changing && l.state != TILE && l.state != FULL) return;
    put(l);
  }

  void put(const Layout &l)
  {
    bool visible = (l.state == TILE || l.state == FULL) && l.w > 0 && l.h > 0;
    if (memcmp(&l, &last, sizeof l)) {
      last = l;
      if (l.state == FULL) wantFull = 0;
      ihu_log(L"[host] place %d,%d %d x %d, free from %d,%d, state %u", l.x, l.y, l.w, l.h, l.free_x, l.free_y, l.state);
      if (visible) {
        place = l;
        int banner = 0;                                  /* there the unit takes the touches: room for a title */
        if (l.state == TILE && l.free_y > l.y && l.free_y < l.y + l.h) { banner = l.free_y - l.y; place.y += banner; place.h -= banner; }
        if (place.w > SCREEN_W) place.w = SCREEN_W;
        if (place.h > SCREEN_H) place.h = SCREEN_H;
        set("placeX", place.x);
        set("placeY", place.y);
        set("placeWidth", place.w);
        set("placeHeight", place.h);
        set("banner", banner);
        set("full", l.state == FULL);
        // In the tile the whole picture stands in the middle, smaller.
        const int wide = l.state == FULL || place.h*748/856 > place.w ? place.w : place.h*748/856;
        hw::where = hw::Rect{ place.x+(place.w-wide)/2, SCREEN_H-place.y-place.h, wide, place.h };
      }
    }
    if (visible == shown) return;
    shown = visible;
    wantFull = shown && l.state == TILE ? 2 : 0;
    fullAt = GetTickCount() + 500;
    set("activePane", shown);
    ihu_log(shown ? L"[host] shown" : L"[host] hidden");
    if (!shown) { view->as<QWindow>()->hide(); return; }
    view->as<QWindow>()->show();
    view->as<QWindow>()->requestActivate();
  }

  QQuickView *view;
  Layout last, place;
  bool shown, changing;
  int described;                                         /* the tile's text: 0 to be given, 1 given, 2 cleared */
  unsigned frames;
  int settle, blank;
  int wantFull = 0;
  DWORD fullAt = 0;
};

static void tile_metacall(QObject *o, QMetaObject::Call c, int id, void **a)
{
  TileShell *t = static_cast<TileShell *>(o);
  if (c != QMetaObject::InvokeMetaMethod) return;
  switch (id) {
    case 0: t->onWill(); break;
    case 1: t->onDid(); break;
    case 2: t->onFrame(); break;
    case 3: t->onFull(); break;
    case 4: t->onProbe(*(int*)a[1]); break;
    case 5: if(const unsigned e=hw::paint()) if(!hw::broken.get()) { hw::broken.put(e); ihu_log(L"[host] the picture cannot be drawn: %u",e); } break;
  }
}

extern "C" int ihu_main(void)
{
  wchar_t path[320];
  int n = (int)GetModuleFileNameW(0, g_dir, 260);
  while (n > 0 && g_dir[n - 1] != L'\\') n--;
  g_dir[n] = 0;
  for (n--; n > 0 && g_dir[n - 1] != L'\\'; n--) {}
  for (int i = 0; i < n; i++) g_base[i] = g_dir[i];
  wsprintfW(path, L"%sdata", g_base);
  CreateDirectoryW(path, 0);
  wsprintfW(path, L"%sdata\\view.log", g_base);
  // A few runs in one file: the radio ends the app and starts it again as it likes.
  HANDLE old = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (old != INVALID_HANDLE_VALUE) { const DWORD size = GetFileSize(old, 0); CloseHandle(old); if (size > 150000) DeleteFileW(path); }
  ihu_log_to_file(path);
  ihu_log(L"[host] SensusCarPlay in %s, arguments: %s", g_dir, ihu_cmdline ? ihu_cmdline : L"");
  read_arguments();

  qInstallMessageHandler(on_qt_message);
  new (ihu_alloc(1024)) QGuiApplication(g_argc, g_argv, 0x050100);
  QQuickView *view = new (ihu_alloc(1024)) QQuickView(0);
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  view->as<QWindow>()->resize(SCREEN_W, SCREEN_H);
  view->as<QQuickWindow>()->setColor(QColor(Qt::transparent));

  bool hmi = load_ivi();
  tile_meta.superdata = object_meta;
  TileShell *shell = new (ihu_alloc(sizeof(TileShell) + 64)) TileShell(view);
  reinterpret_cast<QObject*>(view)->installEventFilter(shell);
  link(view, "2frameSwapped()", shell, "1onFrame()");
  if (hmi) {
    link(sysui, "2notifyWillSetWidgetState()", shell, "1onWill()");
    link(sysui, "2notifyDidSetWidgetState()", shell, "1onDid()");
  } else sysui = 0;
  wsprintfW(path, L"%sqml\\main.qml", g_dir);
  view->setSource(QUrl::fromLocalFile(text(path)));
  if (view->rootObject()) link(view->rootObject(), "2wantsFullScreen()", shell, "1onFull()");
  else return 1;
  link(view->rootObject(),"2probe(int)",shell,"1onProbe(int)");
  // Before the pictures are swapped, on the thread that draws.
  QObject::connect(reinterpret_cast<QObject*>(view),"2afterRendering()",shell,"1onDraw()",Qt::DirectConnection);
  if (!hmi) return 2;
  shell->begin();
  ihu_log(L"[host] running");
  return QGuiApplication::exec();
}
