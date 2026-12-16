#include "net.h"
#include <string>
#include <cstring>
#include <cstdio>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET sock_t;
  #define INVALID_SOCK INVALID_SOCKET
  #define SEND_FLAGS 0
  static void closeSock(sock_t s) { closesocket(s); }
  static void setNonBlock(sock_t s) { u_long m = 1; ioctlsocket(s, FIONBIO, &m); }
  static bool wouldBlock() {
      int e = WSAGetLastError();
      return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS;
  }
#else
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netdb.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <errno.h>
  #include <sys/select.h>
  typedef int sock_t;
  #define INVALID_SOCK (-1)
  #ifdef MSG_NOSIGNAL
    #define SEND_FLAGS MSG_NOSIGNAL
  #else
    #define SEND_FLAGS 0
  #endif
  static void closeSock(sock_t s) { close(s); }
  static void setNonBlock(sock_t s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
  static bool wouldBlock() { return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS; }
#endif

static sock_t g_sock = INVALID_SOCK;
static std::string g_buf;
static bool g_conn = false;
#ifdef _WIN32
static bool g_wsa = false;
#endif

bool NetIsConnected() { return g_conn; }

void NetClose() {
    if (g_sock != INVALID_SOCK) closeSock(g_sock);
    g_sock = INVALID_SOCK;
    g_conn = false;
}

bool NetConnect(const char* host, int port) {
    NetClose();
    g_buf.clear();
#ifdef _WIN32
    if (!g_wsa) {
        WSADATA w;
        if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return false;
        g_wsa = true;
    }
#endif
    addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    char ps[16];
    std::snprintf(ps, sizeof(ps), "%d", port);
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) return false;

    sock_t s = INVALID_SOCK;
    for (addrinfo* p = res; p; p = p->ai_next) {
        s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s == INVALID_SOCK) continue;
        setNonBlock(s);
        int r = connect(s, p->ai_addr, (int)p->ai_addrlen);
        bool ok = (r == 0);
        if (!ok && wouldBlock()) {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(s, &wf);
            timeval tv;
            tv.tv_sec = 2;
            tv.tv_usec = 0;
            if (select((int)s + 1, nullptr, &wf, nullptr, &tv) > 0) {
                int err = 0;
                socklen_t len = sizeof(err);
                getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
                ok = (err == 0);
            }
        }
        if (ok) break;
        closeSock(s);
        s = INVALID_SOCK;
    }
    freeaddrinfo(res);
    if (s == INVALID_SOCK) return false;
    g_sock = s;
    g_conn = true;
    return true;
}

void NetSend(const char* line) {
    if (g_sock == INVALID_SOCK) return;
    std::string msg = std::string(line) + "\n";
    size_t sent = 0;
    int guard = 0;
    while (sent < msg.size() && guard++ < 200) {
        int n = (int)send(g_sock, msg.data() + sent, (int)(msg.size() - sent), SEND_FLAGS);
        if (n > 0) {
            sent += (size_t)n;
        } else if (n < 0 && wouldBlock()) {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(g_sock, &wf);
            timeval tv;
            tv.tv_sec = 0;
            tv.tv_usec = 100000;
            select((int)g_sock + 1, nullptr, &wf, nullptr, &tv);
        } else {
            NetClose();
            return;
        }
    }
}

bool NetPoll(char* out, int maxLen) {
    if (g_sock != INVALID_SOCK) {
        char tmp[1024];
        for (;;) {
            int n = (int)recv(g_sock, tmp, (int)sizeof(tmp), 0);
            if (n > 0) {
                g_buf.append(tmp, (size_t)n);
            } else if (n == 0) {
                NetClose();
                break;
            } else {
                if (!wouldBlock()) NetClose();
                break;
            }
        }
    }
    size_t p = g_buf.find('\n');
    if (p == std::string::npos) return false;
    std::string line = g_buf.substr(0, p);
    g_buf.erase(0, p + 1);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::strncpy(out, line.c_str(), (size_t)maxLen - 1);
    out[maxLen - 1] = 0;
    return true;
}
