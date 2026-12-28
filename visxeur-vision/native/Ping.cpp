#include "Ping.h"
#include <chrono>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <icmpapi.h>
using Socket = SOCKET;
#else
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
#endif

namespace vv
{
using Clock = std::chrono::steady_clock;
static float since(Clock::time_point t) { return std::chrono::duration<float, std::milli>(Clock::now() - t).count(); }

// A server says "yes, here" before anything is asked of it: one trip there and back, and not a word is sent
static float knock(const addrinfo& to)
{
    const Socket s = ::socket(to.ai_family, SOCK_STREAM, IPPROTO_TCP);
#ifdef _WIN32
    if (s == INVALID_SOCKET) return -1;
    u_long on = 1;
    ::ioctlsocket(s, FIONBIO, &on);
#else
    if (s < 0 || s >= FD_SETSIZE) return -1;
    ::fcntl(s, F_SETFL, O_NONBLOCK);
#endif
    fd_set yes, no;
    FD_ZERO(&yes);
    FD_ZERO(&no);
    FD_SET(s, &yes);
    FD_SET(s, &no);  // Windows says there that it was refused
    timeval wait { 1, 0 };
    const auto t = Clock::now();
    ::connect(s, to.ai_addr, (int) to.ai_addrlen);
    const bool heard = ::select((int) s + 1, nullptr, &yes, &no, &wait) > 0;
    const float ms = since(t);
    int error = 0;
    socklen_t size = sizeof(error);
    ::getsockopt(s, SOL_SOCKET, SO_ERROR, (char*) &error, &size);
#ifdef _WIN32
    ::closesocket(s);
#else
    ::close(s);
#endif
    return heard && error == 0 ? ms : -1;
}

#ifdef _WIN32
static bool route(MIB_IPFORWARDROW& row) { in_addr out {}; ::inet_pton(AF_INET, "1.1.1.1", &out); return ::GetBestRoute(out.s_addr, 0, &row) == NO_ERROR; }
#endif

Way wayOut()
{
#ifdef _WIN32
    MIB_IPFORWARDROW row {};
    MIB_IFROW card {};
    if (!route(row)) return Way::unknown;
    card.dwIndex = row.dwForwardIfIndex;
    if (::GetIfEntry(&card) != NO_ERROR) return Way::unknown;
    switch (card.dwType)
    {
        case IF_TYPE_IEEE80211: return Way::wifi;
        case IF_TYPE_TUNNEL: case IF_TYPE_PPP: case IF_TYPE_PROP_VIRTUAL: return Way::vpn;
        case IF_TYPE_ETHERNET_CSMACD: return Way::cable;
        default: return Way::unknown;
    }
#else
    return Way::unknown;
#endif
}

void ping(const std::vector<std::string>& hosts, int port, const std::function<void(size_t, float)>& said, const std::atomic<bool>& quit)
{
#ifdef _WIN32
    WSADATA data;
    ::WSAStartup(MAKEWORD(2, 2), &data);
#endif
    auto one = [&](size_t which)
    {
        std::function<float()> ask;
        addrinfo hint {}, *found = nullptr;
#ifdef _WIN32
        MIB_IPFORWARDROW row {};
        HANDLE echo = INVALID_HANDLE_VALUE;
        if (hosts[which].empty())
        {
            if (route(row) && row.dwForwardNextHop != 0) echo = ::IcmpCreateFile();
            if (echo != INVALID_HANDLE_VALUE) ask = [&]
            {
                char word[32] {}, answer[sizeof(ICMP_ECHO_REPLY) + sizeof(word) + 8];
                const auto t = Clock::now();
                const auto n = ::IcmpSendEcho(echo, row.dwForwardNextHop, word, sizeof(word), nullptr, answer, sizeof(answer), 1000);
                return n > 0 && ((ICMP_ECHO_REPLY*) answer)->Status == IP_SUCCESS ? since(t) : -1.0f;
            };
        }
        else
#endif
        {
            hint.ai_family = AF_INET;
            hint.ai_socktype = SOCK_STREAM;
            if (!hosts[which].empty() && ::getaddrinfo(hosts[which].c_str(), std::to_string(port).c_str(), &hint, &found) == 0 && found != nullptr)
            {
                ask = [&] { return knock(*found); };
                ask();  // the first one wakes everything up on the way: not counted
            }
            else if (!hosts[which].empty()) said(which, -1.0f);  // no internet at all: not even its address
        }
        auto next = Clock::now();
        for (int i = 0; ask != nullptr && i < kPings && !quit; ++i)
        {
            said(which, ask());
            next += std::chrono::milliseconds(250);
            std::this_thread::sleep_until(next);
        }
        if (found != nullptr) ::freeaddrinfo(found);
#ifdef _WIN32
        if (echo != INVALID_HANDLE_VALUE) ::IcmpCloseHandle(echo);
#endif
    };
    std::vector<std::thread> all;
    for (size_t i = 0; i < hosts.size(); ++i) all.emplace_back(one, i);
    for (auto& t : all) t.join();
#ifdef _WIN32
    ::WSACleanup();
#endif
}
}
