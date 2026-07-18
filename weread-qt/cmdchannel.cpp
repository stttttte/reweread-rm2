#include "cmdchannel.h"
#include <QPointF>
#include <QEvent>
#include <qpa/qwindowsysteminterface.h>
#include <cstdio>
#include <unistd.h>

// 轮询普通文件 /tmp/wr-cmd(非阻塞,避免 FIFO 阻塞崩溃)。追加一行即执行:
//   tap X Y             点一下
//   swipe X1 Y1 X2 Y2   滑动
void CmdChannel::run() {
    ::unlink("/tmp/wr-cmd");
    long pos = 0;
    auto mouse = [this](int x, int y, QEvent::Type t) {
        if (!target_) return;
        QPointF p(x, y);
        const Qt::MouseButtons st = (t == QEvent::MouseButtonRelease) ? Qt::NoButton : Qt::LeftButton;
        QWindowSystemInterface::handleMouseEvent(target_.data(), p, p, st, Qt::LeftButton, t, Qt::NoModifier);
    };
    while (running_) {
        FILE *f = ::fopen("/tmp/wr-cmd", "r");
        if (f) {
            if (::fseek(f, pos, SEEK_SET) == 0) {
                char line[160];
                while (running_ && ::fgets(line, sizeof(line), f)) {
                    pos = ::ftell(f);
                    int x1, y1, x2, y2;
                    if (::sscanf(line, "swipe %d %d %d %d", &x1, &y1, &x2, &y2) == 4) {
                        mouse(x1, y1, QEvent::MouseButtonPress); msleep(30);
                        mouse((x1 + x2) / 2, (y1 + y2) / 2, QEvent::MouseMove); msleep(30);
                        mouse(x2, y2, QEvent::MouseMove); msleep(30);
                        mouse(x2, y2, QEvent::MouseButtonRelease);
                    } else if (::sscanf(line, "tap %d %d", &x1, &y1) == 2) {
                        mouse(x1, y1, QEvent::MouseButtonPress); msleep(70);
                        mouse(x1, y1, QEvent::MouseButtonRelease);
                    }
                    msleep(60);
                }
            }
            ::fclose(f);
        }
        msleep(150);
    }
}
