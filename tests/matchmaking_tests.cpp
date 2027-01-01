#include "wf/matchmaking.hpp"
#include <cassert>
int main() {
  wf::net::Matchmaking match;
  for(std::uint32_t i=1;i<=30;++i) { auto r=match.reserve(i); assert(r && r->serverId==0); }
  for(std::uint32_t i=31;i<=60;++i) { auto r=match.reserve(i); assert(r && r->serverId==1); }
  auto third=match.reserve(61); assert(third && third->serverId==2);
  for(std::uint32_t i=62;i<=90;++i) assert(match.reserve(i));
  assert(match.snapshot().size()==3 && match.queued()==0);
  assert(!match.reserve(91) && match.queued()==1);
  assert(!match.reserve(91) && match.queued()==1);
  assert(match.release(5) && match.queued()==0);
  const auto assigned=match.takeAssigned();
  assert(assigned && assigned->playerToken==91);
  assert(assigned->serverId==0 && assigned->port==28000);
  assert(!match.takeAssigned());
  assert(!match.release(5000));
}