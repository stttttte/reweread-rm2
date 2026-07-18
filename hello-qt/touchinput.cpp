#include "touchinput.h"
#include <QPointF>
#include <qpa/qwindowsysteminterface.h>
#include <cerrno>
#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

namespace {
constexpr int kEvAbs = 0x03;
constexpr int kAbsMTPositionX = 0x35;
constexpr int kAbsMTPositionY = 0x36;
constexpr int kAbsMTTrackingId = 0x39;
}

void TouchInput::run() {
    int fd = ::open("/dev/input/event2", O_RDONLY);
    if (fd < 0) { qWarning("[touch] 打开 event2 失败 errno=%d", errno); return; }
    qInfo("[touch] event2 已打开,开始读事件 flipY=%d target=%p", flipY_, (void*)target_.data());

    input_event ev{};
    int lastX = -1, lastY = -1;
    bool touching = false, haveX = false, haveY = false;

    auto post = [&](QEvent::Type type) {
        if (!target_) return;
        int x = lastX, y = lastY;
        if (flipY_) y = h_ - 1 - y;
        if (x < 0) x = 0; if (x >= w_) x = w_ - 1;
        if (y < 0) y = 0; if (y >= h_) y = h_ - 1;
        QPointF p(x, y);
        qInfo("[touch] post type=%d (%d,%d)", (int)type, x, y);
        const bool release = (type == QEvent::MouseButtonRelease);
        const Qt::MouseButtons state = release ? Qt::NoButton : Qt::LeftButton;
        const Qt::MouseButton button = Qt::LeftButton; // move 也报 LeftButton 作为触发键
        // 线程安全:QWindowSystemInterface 会投递到 GUI 线程
        QWindowSystemInterface::handleMouseEvent(
            target_.data(), p, p, state, button, type, Qt::NoModifier);
    };

    while (running_) {
        ssize_t n = ::read(fd, &ev, sizeof(ev));
        if (n != (ssize_t)sizeof(ev)) { if (!running_) break; continue; }
        if (ev.type == kEvAbs) {
            if (ev.code == kAbsMTPositionX) { lastX = ev.value; haveX = true; }
            else if (ev.code == kAbsMTPositionY) { lastY = ev.value; haveY = true; }
            else if (ev.code == kAbsMTTrackingId) {
                if (ev.value == -1) {            // 抬起
                    if (touching) post(QEvent::MouseButtonRelease);
                    touching = false; haveX = haveY = false;
                } // 落下由下面的 SYN 触发首个 press
            }
        } else if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
            if (!touching && (haveX || haveY)) { touching = true; post(QEvent::MouseButtonPress); }
            else if (touching) { post(QEvent::MouseMove); }
        }
    }
    ::close(fd);
}
