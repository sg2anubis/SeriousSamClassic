// Host test for Engine/Base/Dreamcast/DCFilenamePool.cpp.
//
//   c++ -O1 -g -fsanitize=address,undefined -o /tmp/filename_pool_test
//      SamTFE/Sources/dreamcast/tests/filename_pool_test.cpp && /tmp/filename_pool_test
//
// Random acquires and releases of a few thousand names with heavy sharing,
// checked against a model: every live holder sees the right text, equal
// texts share one pointer, the counters match, removals (backward-shift
// deletes) never lose another entry, and everything returns at the end.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

extern "C" int dc_bOptSharedFilenames;
int dc_bOptSharedFilenames = 0;
#include "../../Engine/Base/Dreamcast/DCFilenamePool.cpp"

static std::string Name(int i)
{
  char ach[96];
  snprintf(ach, sizeof ach, "Models/Ages/Egypt/Thing%04d/Part%02d%s.mdl", i % 2300, i % 37,
           (i % 5 == 0) ? "_with_a_much_longer_suffix_to_cross_64_bytes" : "");
  return ach;
}

int main()
{
  // off: nothing pooled
  assert(DCFilenamePool_Acquire("Models/x.mdl") == NULL);
  dc_bOptSharedFilenames = 1;
  assert(DCFilenamePool_Acquire("") == NULL);

  // an ordinary heap string with the magic bytes by chance is not taken
  char *fake = (char *)malloc(16);
  fake[2] = (char)0xF7; fake[3] = 0x5E; strcpy(fake + 4, "abc");
  char *one = DCFilenamePool_Acquire("abc");                 // pool not empty now
  assert(one && one != fake + 4);
  assert(DCFilenamePool_Maybe(fake + 4));
  assert(DCFilenamePool_Release(fake + 4) == 0);             // confirmed not pooled
  assert(DCFilenamePool_Release(one) == 1);
  free(fake);
  assert(dc_ctFilenamePoolEntries == 0);

  std::vector<std::pair<char *, std::string>> holders;
  std::map<std::string, std::pair<char *, int>> shared;   // text -> pointer, holders
  srand(42);
  for (int step = 0; step < 2000000; step++) {
    if (holders.empty() || rand() % 100 < 55) {
      std::string s = Name(rand() % 6000);
      char *p;
      if (!holders.empty() && rand() % 4 == 0) {
        // copy from a pooled string (the dictionary path)
        size_t k = rand() % holders.size();
        p = DCFilenamePool_Acquire(holders[k].first);
        s = holders[k].second;
      } else {
        p = DCFilenamePool_Acquire(s.c_str());
      }
      assert(p && s == p);
      auto it = shared.find(s);
      if (it != shared.end()) { assert(it->second.first == p); it->second.second++; }
      else shared[s] = {p, 1};
      holders.push_back({p, s});
    } else {
      size_t k = rand() % holders.size();
      assert(holders[k].second == holders[k].first);
      assert(DCFilenamePool_Release(holders[k].first) == 1);
      if (--shared[holders[k].second].second == 0) shared.erase(holders[k].second);
      holders[k] = holders.back();
      holders.pop_back();
    }
    if (step % 100000 == 0) {
      for (auto &h : holders) assert(h.second == h.first);
      assert(shared.size() == dc_ctFilenamePoolEntries);
      assert(holders.size() == dc_ctFilenamePoolRefs);
      for (auto &e : shared) {
        assert(FindPointer(e.second.first) >= 0);
        assert((int)Refs(e.second.first) == e.second.second);
      }
    }
  }
  printf("peak table %u B, live %u names / %u uses, %u B\n", dc_ctFilenamePoolTableBytes,
         dc_ctFilenamePoolEntries, dc_ctFilenamePoolRefs, dc_ctFilenamePoolBytes);
  for (auto &h : holders) assert(DCFilenamePool_Release(h.first) == 1);
  assert(dc_ctFilenamePoolEntries == 0 && dc_ctFilenamePoolRefs == 0 && dc_ctFilenamePoolBytes == 0);
  for (unsigned i = 0; i < _ctSlots; i++) assert(_apTable[i] == NULL);
  printf("PASS\n");
  return 0;
}
