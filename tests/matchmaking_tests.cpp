#include "wf/matchmaking.hpp"
#include <cassert>
int main() {
  wf::net::Matchmaking match;
  for(std::uint32_t i=1;i<=30;++i) {
    auto reservation=match.reserve(i); assert(reservation); assert(reservation->serverId==0);
  }
  auto second=match.reserve(31); assert(second && second->serverId==1);
  auto third=match.reserve(61); assert(third && third->serverId==2);
  for(std::uint32_t i=62;i<=90;++i) assert(match.reserve(i));
  assert(match.snapshot().size()==3);
  assert(match.queued()==0);
  assert(!match.reserve(91)); assert(match.queued()==1);
  assert(match.release(5)); assert(match.queued()==0);
  assert(!match.release(5000));
}