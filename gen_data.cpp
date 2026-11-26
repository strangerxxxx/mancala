// g++ -O2 -std=c++17 -DMANCALA_NO_MAIN -o gen_data.exe gen_data.cpp
// gen_data.exe 14 pack.bin && python make_data.py pack.bin data.js 14
#include "mancala.cpp"

#include <fstream>

static ull mirror_hash(ull h) {
  ull a = h & pit3_msk;
  ull b = (h >> 24) & pit3_msk;
  ull nh = (a << 24) | b;
  if ((h & turn_msk) == 0) nh |= turn_msk;
  return nh;
}

static int hand_code(int hand) { return hand < 0 ? 3 : hand; }

static void write_u32(ostream &out, uint32_t x) {
  out.put(x & 255);
  out.put((x >> 8) & 255);
  out.put((x >> 16) & 255);
  out.put((x >> 24) & 255);
}

int main(int argc, char **argv) {
  int max_n = argc >= 2 ? atoi(argv[1]) : 14;
  const char *out_path = argc >= 3 ? argv[2] : "pack.bin";
  unordered_map<ull, int> canon;
  int conflict = 0;

  for (int n = 1; n <= max_n; n++) {
    ull init = turn_msk;
    for (int i = 0; i < 6; i++) init += ull(n) << (bit_len * i);
    auto root = dfs(init);
    int moves = max_score - abs(root.first);
    cout << "n=" << n << " moves=" << moves << " first=" << (root.first > 0)
         << " hand=" << root.second << " memo=" << memo.sz << "\n";
  }

  auto add = [&](ull pits, int code) {
    if (code < 0 || code > 3) {
      conflict++;
      return;
    }
    auto it = canon.find(pits);
    if (it == canon.end()) canon.emplace(pits, code);
    else if (it->second != code) conflict++;
  };

  for (const auto &e : memo.tab) {
    if (e.key == empty_key) continue;
    if (e.key & turn_msk) {
      add(e.key & ((1ull << 48) - 1), hand_code(e.hand));
    } else {
      int mirrored = e.hand < 0 ? 3 : (e.hand ^ 4);
      add(mirror_hash(e.key) & ((1ull << 48) - 1), mirrored);
    }
  }

  auto lookup = [&](const int pb[6]) {
    ull pits = 0;
    for (int i = 0; i < 6; i++) pits |= ull(pb[i]) << (8 * i);
    auto it = canon.find(pits);
    return it == canon.end() ? -1 : it->second;
  };

  long long bad_hand = 0, bad_sim = 0;
  for (const auto &e : memo.tab) {
    if (e.key == empty_key) continue;
    bool is_first = e.key & turn_msk;
    int b[8];
    hash_to_board(e.key, is_first, b);
    int pb[6] = {b[0], b[1], b[2], b[4], b[5], b[6]};
    if (!is_first) {
      int t0 = pb[0], t1 = pb[1], t2 = pb[2];
      pb[0] = pb[3];
      pb[1] = pb[4];
      pb[2] = pb[5];
      pb[3] = t0;
      pb[4] = t1;
      pb[5] = t2;
    }
    int got = lookup(pb);
    int expect = is_first ? hand_code(e.hand) : (e.hand < 0 ? 3 : (e.hand ^ 4));
    if (got != expect) bad_hand++;

    int steps = 0;
    bool ok = false;
    bool first_win = false;
    for (int guard = 0; guard < 100000; guard++) {
      bool fe = b[0] == 0 && b[1] == 0 && b[2] == 0;
      bool se = b[4] == 0 && b[5] == 0 && b[6] == 0;
      if (fe || se) {
        ok = fe != se;
        first_win = fe;
        break;
      }
      int cur[6] = {b[0], b[1], b[2], b[4], b[5], b[6]};
      if (!is_first) {
        int t0 = cur[0], t1 = cur[1], t2 = cur[2];
        cur[0] = cur[3];
        cur[1] = cur[4];
        cur[2] = cur[5];
        cur[3] = t0;
        cur[4] = t1;
        cur[5] = t2;
      }
      int hand = lookup(cur);
      if (hand < 0 || hand == 3) break;
      int index = is_first ? hand : hand + 4;
      bool pass = moves(b, index);
      fe = b[0] == 0 && b[1] == 0 && b[2] == 0;
      se = b[4] == 0 && b[5] == 0 && b[6] == 0;
      if (pass || fe || se) steps++;
      if (fe || se) {
        ok = fe != se;
        first_win = fe;
        break;
      }
      if (pass) is_first = !is_first;
    }
    int moves = max_score - abs(e.score);
    if (!ok || steps != moves || first_win != (e.score > 0)) bad_sim++;
  }

  cout << "canonical=" << canon.size() << " conflict=" << conflict
       << " bad_hand=" << bad_hand << " bad_sim=" << bad_sim << "\n";
  if (conflict || bad_hand || bad_sim) return 1;

  vector<pair<ull, int>> rows(canon.begin(), canon.end());
  sort(rows.begin(), rows.end());
  ofstream out(out_path, ios::binary);
  vector<unsigned char> deltas;
  ull prev = 0;
  for (auto &r : rows) {
    if (r.first <= prev && prev != 0) return 1;
    ull d = r.first - prev;
    prev = r.first;
    while (d >= 128) {
      deltas.push_back(static_cast<unsigned char>((d & 127) | 128));
      d >>= 7;
    }
    deltas.push_back(static_cast<unsigned char>(d));
  }
  write_u32(out, 0x4D414E43u);
  write_u32(out, static_cast<uint32_t>(rows.size()));
  write_u32(out, static_cast<uint32_t>(deltas.size()));
  out.write(reinterpret_cast<const char *>(deltas.data()), deltas.size());
  unsigned char acc = 0;
  int cnt = 0;
  for (auto &r : rows) {
    acc |= static_cast<unsigned char>(r.second << (2 * cnt));
    cnt++;
    if (cnt == 4) {
      out.put(acc);
      acc = 0;
      cnt = 0;
    }
  }
  if (cnt) out.put(acc);
  cout << "wrote " << out_path << " records=" << rows.size()
       << " deltas=" << deltas.size() << "\n";
}
