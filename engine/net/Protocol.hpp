#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <span>
namespace chronicles::net {
// Transport-independent command frame. This is not a network connection.
struct Command{std::uint32_t sequence,tick;std::int8_t x,y;std::uint8_t buttons;bool operator==(const Command&)const=default;};
using Packet=std::array<std::uint8_t,16>;
Packet encode(Command);
std::optional<Command> decode(std::span<const std::uint8_t>);
class CommandGate {
 bool started_=false;std::uint32_t sequence_{};
public:
 bool accept(Command,std::uint32_t serverTick);
};
}
