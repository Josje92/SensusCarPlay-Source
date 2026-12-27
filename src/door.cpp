/* SPDX-License-Identifier: GPL-3.0-or-later
 * A second tile for SensusCarPlay. The car gives each app one place on the home screen, by its category. SensusCarPlay
 * is a media app, for the car's sound and its buttons. This small app stands in the place for other apps and only opens
 * SensusCarPlay. The way to ask for that is from SPAppstore by aaayd (core/platform/unit_ihu.c). */
#include "qt51.h"
enum { SCREEN_W = 768, SCREEN_H = 1024 };
void operator delete(void *) noexcept {}
void operator delete(void *, unsigned int) noexcept {}
static wchar_t g_dir[260], g_base[260];
#include "shell.h"
#include "door.h"
static const wchar_t *const App = L"0x000000E9";         /* SensusCarPlay's PackageID */

/* IPI_QtArbiter::RequestActivateQtApplication(NString id, int). An NString is 8 bytes; it goes by reference, and the
 * function destroys it. The call can hang when the other side does, so it has a thread of its own. */
static volatile int calling, answer;                     /* calling: 0 not, 1 on its way, 2 answered */
static unsigned long ask(void *)
{
  static int (*activate)(void *id, int value);
  static void *(*make_text)(void *self, const wchar_t *s);
  static unsigned iface[512], id[4];
  if (!activate) {
    HANDLE std = LoadLibraryW(L"NStandardLib.dll"), ipi = LoadLibraryW(L"IPILib.dll");
    void *(*instance)() = 0; void (*make)(void *) = 0; int (*f)(void *, int) = 0;
    if (std && ipi) {
      *(void **)&make_text = (void *)GetProcAddressW(std, L"??0NString@@QAA@PB_W@Z");
      *(void **)&instance = (void *)GetProcAddressW(ipi, L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ");
      *(void **)&make = (void *)GetProcAddressW(ipi, L"??_FIPI_ExternalInterface@@QAAXXZ");
      *(void **)&f = (void *)GetProcAddressW(ipi, L"?RequestActivateQtApplication@IPI_QtArbiter@@SA?AW4IPI_RESULT@@VNString@@H@Z");
    }
    if (!make_text || !instance || !make || !f) { ihu_log(L"[door] this unit has no way to open an app"); answer = -1; calling = 2; return 0; }
    if (!instance()) make(iface);
    if (!instance()) { ihu_log(L"[door] no IPI_ExternalInterface"); answer = -1; calling = 2; return 0; }
    activate = f;
  }
  make_text(id, App);
  answer = activate(id, 0);
  calling = 2;
  return 0;
}

class StartUp { public: struct Info { unsigned resume, category, audio, more; }; Info get() const; };
static bool started_by_car()
{
  StartUp::Info (StartUp::*get)() const;
  void *f = (void *)GetProcAddressW(LoadLibraryW(L"IVIExtension.dll"), L"?requestGetStartUpInformation@QIVIBuiltInSystemUI@@QBA?AUSystemUI_StartUpInfo@@XZ");
  if (!f) return false;
  memcpy(&get, &f, sizeof f);
  const StartUp::Info i = (reinterpret_cast<StartUp *>(sysui)->*get)();
  ihu_log(L"[door] start-up: resume %x, category %u, audio %u", i.resume, i.category, i.audio);
  return (i.resume & 0xff) != 0;                         /* one byte; the unit does not set the others */
}

class TileShell : public QObject {
public:
  explicit TileShell(QQuickView *v) : QObject(0), view(v) {}
  const QMetaObject *metaObject() const override { return &tile_meta; }
  int qt_metacall(QMetaObject::Call c, int id, void **a) override
  {
    id = QObject::qt_metacall(c, id, a);
    if (id >= 0 && c == QMetaObject::InvokeMetaMethod) { if (id < 6) tile_metacall(this, c, id, a); id -= 6; }
    return id;
  }
  void onWill() { changing = true; described = 0; settle = 300; ivi.will_done(sysui, 1); }
  void onDid() { changing = false; look(); ivi.did_done(sysui, 0); settle = 300; }
  void onTouch() { door.touch(GetTickCount()); }
  void begin() { by_car = started_by_car(); look(); settle = 300; startTimer(20, Qt::CoarseTimer); }

protected:
  void timerEvent(QTimerEvent *) override
  {
    if (settle > 0 && --settle % 12 == 0) look();
    if (door.step(GetTickCount())) open();
    if (calling == 2) {
      ihu_log(L"[door] asked the car to open the app: %d (0 is taken)", answer);
      if (answer) door.failed(door::Refused);
      calling = 0;
    }
    if (door.say != said) { said = door.say; set("say", said); }
  }

private:
  void set(const char *name, int v) { QObject *root = reinterpret_cast<QObject *>(view->rootObject()); if (root) root->setProperty(name, QVariant(v)); }
  void open()
  {
    wchar_t path[320];
    int n = (int)ihu_wcslen(g_base) - 1;                 /* the folder that holds all apps */
    while (n > 0 && g_base[n - 1] != L'\\') n--;
    memcpy(path, g_base, n * sizeof *path);
    wsprintfW(path + n, L"%s\\app\\ManifestFile.ini", App);
    if (GetFileAttributesW(path) == 0xFFFFFFFFu) { ihu_log(L"[door] not there: %s", path); door.failed(door::Missing); return; }
    if (calling) { ihu_log(L"[door] an earlier request has no answer yet"); door.failed(door::Refused); return; }
    calling = 1;
    HANDLE h = CreateThread(0, 0, ask, 0, 0, 0);
    if (h) CloseHandle(h); else { calling = 0; door.failed(door::Refused); }
  }
  void look()
  {
    const Layout l = (reinterpret_cast<SystemUi *>(sysui)->*ivi_layout)();
    const int now = l.state == COLLAPSED ? 1 : 2;
    if (described != now) { described = now; describe(now == 1); }
    if (changing && l.state != TILE && l.state != FULL) return;
    const bool visible = (l.state == TILE || l.state == FULL) && l.w > 0 && l.h > 0;
    if (memcmp(&l, &last, sizeof l)) {
      last = l;
      ihu_log(L"[door] place %d,%d %d x %d, free from %d,%d, state %u", l.x, l.y, l.w, l.h, l.free_x, l.free_y, l.state);
      if (visible) {
        const int banner = l.state == TILE && l.free_y > l.y && l.free_y < l.y + l.h ? l.free_y - l.y : 0;
        set("placeX", l.x); set("placeY", l.y + banner); set("placeWidth", l.w); set("placeHeight", l.h - banner);
      }
    }
    if (visible != door.shown) {
      door.show(visible, by_car, GetTickCount());
      if (visible) { view->as<QWindow>()->show(); view->as<QWindow>()->requestActivate(); } else view->as<QWindow>()->hide();
    }
  }
  QQuickView *view;
  Layout last = {};
  door::Door door;
  bool changing = false, by_car = false;
  int described = 0, settle = 0, said = -1;
};

static void tile_metacall(QObject *o, QMetaObject::Call c, int id, void **)
{
  TileShell *t = static_cast<TileShell *>(o);
  if (c != QMetaObject::InvokeMetaMethod) return;
  if (id == 0) t->onWill(); else if (id == 1) t->onDid(); else if (id == 3) t->onTouch();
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
  HANDLE old = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (old != INVALID_HANDLE_VALUE) { const DWORD size = GetFileSize(old, 0); CloseHandle(old); if (size > 50000) DeleteFileW(path); }
  ihu_log_to_file(path);
  ihu_log(L"[door] SensusCarPlay Tile in %s, arguments: %s", g_dir, ihu_cmdline ? ihu_cmdline : L"");
  read_arguments();
  qInstallMessageHandler(on_qt_message);
  new (ihu_alloc(1024)) QGuiApplication(g_argc, g_argv, 0x050100);
  QQuickView *view = new (ihu_alloc(1024)) QQuickView(0);
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  view->as<QWindow>()->resize(SCREEN_W, SCREEN_H);
  view->as<QQuickWindow>()->setColor(QColor(Qt::transparent));
  if (!load_ivi()) return 2;
  tile_meta.superdata = object_meta;
  TileShell *shell = new (ihu_alloc(sizeof(TileShell) + 64)) TileShell(view);
  link(sysui, "2notifyWillSetWidgetState()", shell, "1onWill()");
  link(sysui, "2notifyDidSetWidgetState()", shell, "1onDid()");
  wsprintfW(path, L"%sqml\\door.qml", g_dir);
  view->setSource(QUrl::fromLocalFile(text(path)));
  if (!view->rootObject()) return 1;
  link(view->rootObject(), "2touched()", shell, "1onFull()");
  shell->begin();
  return QGuiApplication::exec();
}
