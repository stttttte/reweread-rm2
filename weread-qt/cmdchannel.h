// 调试命令通道:从 FIFO /tmp/wr-cmd 读指令注入操作,供后台自动化验证。
//   tap X Y        —— 在屏幕(X,Y)点一下(press+release)
//   swipe X1 Y1 X2 Y2 —— 从(X1,Y1)滑到(X2,Y2)
// 仅调试用;正式版可不编入。
#pragma once
#include <QThread>
#include <QPointer>
#include <QWindow>

class CmdChannel : public QThread {
    Q_OBJECT
public:
    CmdChannel(QWindow *target, QObject *parent = nullptr)
        : QThread(parent), target_(target) {}
    void stop() { running_ = false; }

protected:
    void run() override;

private:
    QPointer<QWindow> target_;
    volatile bool running_ = true;
};
