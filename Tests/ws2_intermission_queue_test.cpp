#include "WS2IntermissionQueue.h"
#include <cassert>
int main() {
  FWS2IntermissionQueue<int> q;
  q.AddLevel({1, 2}); q.AddLevel({1, 2});
  assert(q.PendingLevels() == 2 && q.Needs(1) && q.Needs(2) && !q.Needs(3));
  assert(q.Choose(1)); assert(!q.Choose(1)); assert(q.Needs(2));
  assert(!q.Advance()); assert(q.Choose(2)); assert(q.Advance());
  assert(q.Needs(1) && q.Needs(2)); q.Remove(2);
  assert(!q.Needs(2) && q.Needs(1)); assert(q.Choose(1)); assert(q.Advance());
  assert(q.PendingLevels() == 0 && !q.Advance());
  q.AddLevel({1, 2}); q.Remove(1); q.Remove(2); assert(q.Advance());
}
