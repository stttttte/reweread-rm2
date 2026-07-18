// REweread → rM2 移植:保留原 store 注册,显示/触摸换成 harness(offscreen 渲染 → qtfb + event2 触摸)
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTimer>
#include <QImage>
#include <QDebug>
#include <csignal>

#include "account_store.h"
#include "app_control.h"
#include "book_catalog_store.h"
#include "discover_store.h"
#include "download_store.h"
#include "frontlight_store.h"
#include "network_store.h"
#include "notes_store.h"
#include "power_store.h"
#include "progress_sync_store.h"
#include "qr_image_provider.h"
#include "reader_store.h"
#include "shelf_store.h"
#include "stylus_store.h"

#include "qtfbclient.h"
#include "touchinput.h"
#include "cmdchannel.h"

int main(int argc, char *argv[]) {
    // 忽略 SIGPIPE:非前台时 qtfb 服务端会关连接,present() 写已关 socket 会触发 SIGPIPE
    // 默认动作是杀进程。忽略后写返回 EPIPE 无害;像素已写进 shm 内存不受影响。
    ::signal(SIGPIPE, SIG_IGN);
    qputenv("QT_QUICK_BACKEND", "software");   // 软件渲染(rM2 无可用 GPU)
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("WeRead RM2");
    QCoreApplication::setOrganizationName("rm-weread");

    // qtfb 先连上(失败直接退,避免白跑)
    QtfbClient fb;
    if (!fb.connect()) { qWarning() << "[weread] 连 qtfb 失败(经 AppLoad 启动?)"; return 2; }
    qInfo() << "[weread] qtfb 已连" << fb.width() << "x" << fb.height();

    ShelfStore shelfStore;
    ReaderStore readerStore;
    DownloadStore downloadStore;
    DiscoverStore discoverStore;
    FrontlightStore frontlightStore;
    NetworkStore networkStore;
    NotesStore notesStore;
    PowerStore powerStore;
    ProgressSyncStore progressSyncStore;
    AccountStore accountStore;
    BookCatalogStore bookCatalogStore;
    AppControl appControl;
    StylusStore stylusStore;

    QQmlApplicationEngine engine;
    engine.addImageProvider("wereadqr", new QrImageProvider);
    auto *ctx = engine.rootContext();
    ctx->setContextProperty("shelfStore", &shelfStore);
    ctx->setContextProperty("readerStore", &readerStore);
    ctx->setContextProperty("downloadStore", &downloadStore);
    ctx->setContextProperty("discoverStore", &discoverStore);
    ctx->setContextProperty("frontlightStore", &frontlightStore);
    ctx->setContextProperty("networkStore", &networkStore);
    ctx->setContextProperty("notesStore", &notesStore);
    ctx->setContextProperty("powerStore", &powerStore);
    ctx->setContextProperty("progressSyncStore", &progressSyncStore);
    ctx->setContextProperty("accountStore", &accountStore);
    ctx->setContextProperty("bookCatalogStore", &bookCatalogStore);
    ctx->setContextProperty("appControl", &appControl);
    ctx->setContextProperty("stylusStore", &stylusStore);
    ctx->setContextProperty("selfTestMode", qEnvironmentVariable("RM_WEREAD_QT_SELFTEST"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("WeReadMove", "Main");
    if (engine.rootObjects().isEmpty()) { qWarning() << "[weread] QML 加载失败"; return 3; }

    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!win) { qWarning() << "[weread] 根对象不是 Window"; return 4; }
    win->resize(fb.width(), fb.height());

    // compositor:afterRendering 只标"脏",定时器每 120ms 才在脏时抓帧 blit。
    // 关键:grabWindow() 本身会再触发 afterRendering → 若直接抓会死循环烧 CPU(卡顿根因)。
    // 用 grabbing guard 屏蔽 grab 期间的 afterRendering,只有真实场景变化才重新标脏。
    struct CompState { bool dirty = true; bool grabbing = false; };
    auto *cs = new CompState;
    auto blit = [win, &fb, cs]() {
        if (!cs->dirty || cs->grabbing) return;
        cs->grabbing = true;
        QImage img = win->grabWindow();
        cs->dirty = false;
        if (!img.isNull()) fb.present(img);
        cs->grabbing = false;
    };
    QObject::connect(win, &QQuickWindow::afterRendering, win,
                     [cs]() { if (!cs->grabbing) cs->dirty = true; }, Qt::DirectConnection);
    auto *timer = new QTimer(&app);
    QObject::connect(timer, &QTimer::timeout, &app, blit);
    timer->start(50);
    QTimer::singleShot(700, &app, [cs]() { cs->dirty = true; });

    // 触摸:event2 → 合成事件喂窗口(Y 翻转,真机已验证)
    auto *touch = new TouchInput(win, fb.width(), fb.height(), /*flipY=*/true, &app);
    touch->start();

    // 调试命令通道(自动化验证):环境变量 WR_CMD=1 时启用,从 /tmp/wr-cmd 读注入操作
    if (qEnvironmentVariableIsSet("WR_CMD")) {
        auto *cmd = new CmdChannel(win, &app);
        cmd->start();
        qInfo() << "[weread] 调试命令通道启用 /tmp/wr-cmd";
    }

    return app.exec();
}
