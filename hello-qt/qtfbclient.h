// qtfb 客户端(C++)—— 直连 /tmp/qtfb.sock,把 QImage blit 成 RGB565 写共享内存并刷新。
// 协议照墨阅 Go 客户端 weread.go:SOCK_SEQPACKET + 24字节 INIT/UPDATE + /dev/shm/qtfb_<key>。
#pragma once
#include <QImage>
#include <cstdint>

class QtfbClient {
public:
    bool connect();              // 连 socket、INIT、mmap shm;成功返回 true
    void present(const QImage &img); // 把整帧画进 shm 并发 UPDATE
    int width() const { return w_; }
    int height() const { return h_; }
    bool ok() const { return fd_ >= 0 && shm_ != nullptr; }

private:
    int fd_ = -1;
    uint8_t *shm_ = nullptr;
    size_t shmSize_ = 0;
    int w_ = 1404, h_ = 1872;
    int bwThreshold_ = 176;      // 灰度二值化阈值(与墨阅一致:墨水屏纯黑白更锐利)
};
