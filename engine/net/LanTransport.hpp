#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace chronicles::net {

struct LanEvent {
    enum Kind { Connected, Data, Disconnected, Error };
    Kind kind;
    int peer;
    std::string data; // Binary payload for Data; optional diagnostic otherwise.
};

// Single-threaded, nonblocking, length-framed TCP for trusted LAN/VPN games.
// The host's guests are numbered 1..3; a guest addresses its host as 0.
// poll() drives connection, writes and reads. A successful join() starts an
// attempt; wait for Connected before sending or entering the session.
class LanTransport {
public:
    static constexpr std::size_t MaxFrame = 65536;
    LanTransport();
    ~LanTransport();
    LanTransport(const LanTransport&) = delete;
    LanTransport& operator=(const LanTransport&) = delete;

    bool host(std::uint16_t port, std::string& error); // 0 selects a free port
    bool join(std::string ipv4, std::uint16_t port, std::string& error);
    void close(); // Local shutdown; discards queued messages and pending events.
    void kick(int peer);
    bool send(int peer, std::string_view frame); // false if absent/full/invalid
    std::vector<LanEvent> poll();
    std::uint16_t port() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace chronicles::net
