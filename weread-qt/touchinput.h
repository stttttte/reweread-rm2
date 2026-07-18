// 触摸输入:读 /dev/input/event2(rM2 cyttsp5 多点触摸),合成 Qt 鼠标事件喂窗口。
// 坐标已知范围 X:0..1403 Y:0..1871;是否需要 Y 翻转真机实测(墨阅 Go 客户端曾需翻)。
#pragma once
#include <QThread>
#include <QPointer>
#include <QWindow>

class TouchInput : public QThread {
    Q_OBJECT
public:
    TouchInput(QWindow *target, int w, int h, bool flipY, QObject *parent = nullptr)
        : QThread(parent), target_(target), w_(w), h_(h), flipY_(flipY) {}
    void stop() { running_ = false; }

protected:
    void run() override;

private:
    QPointer<QWindow> target_;
    int w_, h_;
    bool flipY_;
    volatile bool running_ = true;
};
