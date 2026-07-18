#include "qtfbclient.h"
#include <QByteArray>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace {
constexpr int kMsgInitialize = 0;
constexpr int kMsgUpdate = 1;
constexpr int kFbfmtRM2FB = 0;   // RGB565
constexpr int kUpdateAll = 0;
constexpr uint32_t kDefaultKey = 245209899u;

void put32(uint8_t *p, uint32_t v) { std::memcpy(p, &v, 4); }
uint32_t get32(const uint8_t *p) { uint32_t v; std::memcpy(&v, p, 4); return v; }
}

bool QtfbClient::connect() {
    uint32_t key = kDefaultKey;
    if (const char *e = std::getenv("QTFB_KEY")) {
        char *end = nullptr;
        long k = std::strtol(e, &end, 10);
        if (end && *end == '\0') key = static_cast<uint32_t>(k);
    }

    fd_ = ::socket(AF_UNIX, SOCK_SEQPACKET, 0);   // qtfb 是 SOCK_SEQPACKET
    if (fd_ < 0) return false;
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, "/tmp/qtfb.sock", sizeof(addr.sun_path) - 1);
    if (::connect(fd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        ::close(fd_); fd_ = -1; return false;
    }

    // INIT: [type u8][pad*3][key u32][fbfmt u8] 共 24 字节
    uint8_t msg[24] = {0};
    msg[0] = kMsgInitialize;
    put32(msg + 4, key);
    msg[8] = kFbfmtRM2FB;
    if (::write(fd_, msg, sizeof(msg)) != (ssize_t)sizeof(msg)) { ::close(fd_); fd_ = -1; return false; }

    // 响应: [type u8][pad*3][shmKeyDefined i32][shmSize u32] 共 12 字节
    uint8_t resp[12] = {0};
    if (::read(fd_, resp, sizeof(resp)) != (ssize_t)sizeof(resp)) { ::close(fd_); fd_ = -1; return false; }
    int32_t shmDefined = static_cast<int32_t>(get32(resp + 4));
    uint32_t shmSize = get32(resp + 8);
    if (shmSize == 0) shmSize = w_ * h_ * 2;
    shmSize_ = shmSize;

    char shmPath[64];
    std::snprintf(shmPath, sizeof(shmPath), "/dev/shm/qtfb_%d", shmDefined);
    int sfd = ::open(shmPath, O_RDWR);
    if (sfd < 0) { ::close(fd_); fd_ = -1; return false; }
    void *m = ::mmap(nullptr, shmSize_, PROT_READ | PROT_WRITE, MAP_SHARED, sfd, 0);
    ::close(sfd);
    if (m == MAP_FAILED) { ::close(fd_); fd_ = -1; return false; }
    shm_ = static_cast<uint8_t *>(m);
    return true;
}

void QtfbClient::present(const QImage &src) {
    if (!ok()) return;
    // 统一转成 RGB888 逐像素读,再二值化写 RGB565(白 0xFFFF / 黑 0x0000)
    QImage img = src.convertToFormat(QImage::Format_RGB888);
    const int iw = img.width(), ih = img.height();
    const int stride = w_ * 2;
    for (int y = 0; y < ih && y < h_; ++y) {
        const uint8_t *row = img.constScanLine(y);
        uint8_t *dst = shm_ + y * stride;
        for (int x = 0; x < iw && x < w_; ++x) {
            const uint8_t *p = row + x * 3;
            uint32_t grey = (uint32_t(p[0]) * 77 + uint32_t(p[1]) * 150 + uint32_t(p[2]) * 29) >> 8;
            uint16_t v = (grey >= (uint32_t)bwThreshold_) ? 0xFFFF : 0x0000;
            dst[x * 2] = uint8_t(v);
            dst[x * 2 + 1] = uint8_t(v >> 8);
        }
    }
    // UPDATE 全屏
    uint8_t msg[24] = {0};
    msg[0] = kMsgUpdate;
    put32(msg + 4, kUpdateAll);
    put32(msg + 8, 0);            // x
    put32(msg + 12, 0);           // y
    put32(msg + 16, uint32_t(w_));// w
    put32(msg + 20, uint32_t(h_));// h
    (void)!::write(fd_, msg, sizeof(msg));
}
