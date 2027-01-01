#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <vector>
namespace wf::net {
inline constexpr std::size_t MaxServers=3;
inline constexpr std::size_t PlayersPerServer=30;
struct ServerSnapshot { std::uint8_t id; std::uint16_t port; std::size_t players; bool accepting; };
struct Reservation { std::uint8_t serverId; std::uint16_t port; std::uint32_t playerToken; };
class Matchmaking {
public:
  std::optional<Reservation> reserve(std::uint32_t playerToken);\n  std::optional<Reservation> takeAssigned();
  bool release(std::uint32_t playerToken);
  std::vector<ServerSnapshot> snapshot() const;
  std::size_t queued() const { return waiting_.size(); }
private:
  struct Slot { std::uint16_t port=0; std::vector<std::uint32_t> players; bool active=false; };
  std::array<Slot,MaxServers> slots_{};
  std::vector<std::uint32_t> waiting_;\n  std::vector<Reservation> assigned_;
  std::uint16_t basePort_=28000;
  void provision(std::size_t index);
};
}