// rM2 命脉验证(harness 版):offscreen 渲染 QML → 抓帧 → blit 到 qtfb。
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickWindow>
#include <QTimer>
#include <QImage>
#include <QDebug>
#include "qtfbclient.h"
#include "touchinput.h"

int main(int argc, char *argv[])
{
    // 软件渲染(rM2 无可用 GPU),离屏平台由启动脚本 -platform offscreen 指定
    qputenv("QT_QUICK_BACKEND", "software");
    QGuiApplication app(argc, argv);

    QtfbClient fb;
    if (!fb.connect()) {
        qWarning() << "[harness] 连 qtfb 失败(是否经 AppLoad 启动?)";
        return 2;
    }
    qInfo() << "[harness] qtfb 已连," << fb.width() << "x" << fb.height();

    QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.resize(fb.width(), fb.height());
    view.setColor(Qt::white);
    view.loadFromModule("hellorm2", "Main");
    if (view.status() == QQuickView::Error) {
        qWarning() << "[harness] QML 加载失败";
        return 3;
    }
    view.show();   // 离屏:创建窗口并触发渲染,不碰真实显示

    // 触摸输入:读 event2 → 合成鼠标事件喂 view。真机实测 Y 轴需翻转(与墨阅一致)。
    auto *touch = new TouchInput(&view, fb.width(), fb.height(), /*flipY=*/true, &app);
    touch->start();

    // 抓帧 + blit:渲染完成后抓一帧;并定时兜底刷新(墨水屏低频足够)
    auto grabAndPresent = [&view, &fb]() {
        QImage img = view.grabWindow();
        if (img.isNull()) { qWarning() << "[harness] grabWindow 返回空"; return; }
        fb.present(img);
    };
    QObject::connect(&view, &QQuickWindow::afterRendering, &app, grabAndPresent, Qt::QueuedConnection);

    // 启动后延迟抓首帧(确保场景已就绪),再周期兜底
    QTimer::singleShot(600, &app, grabAndPresent);
    auto *timer = new QTimer(&app);
    QObject::connect(timer, &QTimer::timeout, &app, grabAndPresent);
    timer->start(1500);

    return app.exec();
}
