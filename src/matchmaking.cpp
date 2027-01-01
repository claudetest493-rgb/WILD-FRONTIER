#include "wf/matchmaking.hpp"
#include <algorithm>
namespace wf::net {
void Matchmaking::provision(std::size_t index) {
  if(index>=MaxServers || slots_[index].active) return;
  slots_[index].port=static_cast<std::uint16_t>(basePort_+index);
  slots_[index].active=true;
}
std::optional<Reservation> Matchmaking::reserve(std::uint32_t token) {
  if(token==0 || std::find(waiting_.begin(),waiting_.end(),token)!=waiting_.end()) return std::nullopt;
  for(const auto& slot:slots_) for(auto existing:slot.players) if(existing==token) return std::nullopt;
  auto findRoom=[&]() -> std::optional<std::size_t> {
    for(std::size_t i=0;i<MaxServers;++i)
      if(slots_[i].active && slots_[i].players.size()<PlayersPerServer) return i;
    for(std::size_t i=0;i<MaxServers;++i)
      if(!slots_[i].active) { provision(i); return i; }
    return std::nullopt;
  };
  auto index=findRoom();
  if(!index) { waiting_.push_back(token); return std::nullopt; }
  auto& slot=slots_[*index]; slot.players.push_back(token);
  return Reservation{static_cast<std::uint8_t>(*index),slot.port,token};
}
std::optional<Reservation> Matchmaking::takeAssigned() {
  if(assigned_.empty()) return std::nullopt;
  const auto reservation=assigned_.front();
  assigned_.erase(assigned_.begin());
  return reservation;
}
bool Matchmaking::release(std::uint32_t token) {
  for(auto& slot:slots_) {
    auto it=std::find(slot.players.begin(),slot.players.end(),token);
    if(it!=slot.players.end()) {
      slot.players.erase(it);
      if(!waiting_.empty()) {
        const auto next=waiting_.front();
        waiting_.erase(waiting_.begin());
        slot.players.push_back(next);
        const auto index=static_cast<std::size_t>(&slot-slots_.data());
        assigned_.push_back({static_cast<std::uint8_t>(index),slot.port,next});
      }
      return true;
    }
  }
  auto queued=std::find(waiting_.begin(),waiting_.end(),token);
  if(queued==waiting_.end()) return false;
  waiting_.erase(queued); return true;
}
std::vector<ServerSnapshot> Matchmaking::snapshot() const {
  std::vector<ServerSnapshot> result;
  for(std::size_t i=0;i<MaxServers;++i) if(slots_[i].active)
    result.push_back({static_cast<std::uint8_t>(i),slots_[i].port,slots_[i].players.size(),slots_[i].players.size()<PlayersPerServer});
  return result;
}
}