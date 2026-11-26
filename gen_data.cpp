// g++ -O2 -std=c++17 -DMANCALA_NO_MAIN -o gen_data.exe gen_data.cpp
// gen_data.exe pack.bin 1 48 2 48 3 14 4 4 5 2 6 1
//
// 初期配置数の上限は、そのマス数の到達局面が静的ファイルに収まる最大。
// 1・2マスは局面が増えにくいので48。3マスは従来の14。
// 4マスは4、5マスは2、6マスは1。その次は表が数倍に膨らむ。
#include "mancala.cpp"

#include <fstream>

struct KeyHash {
  size_t operator()(const Key &k) const { return Memo::mix(k); }
};

static int hand_bits_for(int pits) {
  int bits = 1;
  int values = pits + 1;
  while ((1 << bits) < values) bits++;
  return bits;
}

static int relative_hand(int hand) {
  if (hand < 0) return pit_n;
  if (hand > pit_n) return hand - (pit_n + 1);
  return hand;
}

static Key mirror_key(Key hash) {
  bool is_first;
  int board[max_cells];
  hash_to_board(hash, is_first, board);
  int mirrored[max_cells] = {};
  REP(i, pit_n) {
    mirrored[i] = board[pit_n + 1 + i];
    mirrored[pit_n + 1 + i] = board[i];
  }
  return board_to_hash(!is_first, mirrored);
}

static Key pit_key_from(Key hash) {
  bool is_first;
  int board[max_cells];
  hash_to_board(hash, is_first, board);
  return board_to_hash(false, board);
}

static void write_u32(ostream &out, uint32_t x) {
  out.put(x & 255);
  out.put((x >> 8) & 255);
  out.put((x >> 16) & 255);
  out.put((x >> 24) & 255);
}

static Key sub_key(Key a, Key b) {
  Key d;
  d.lo = a.lo - b.lo;
  d.hi = a.hi - b.hi;
  if (a.lo < b.lo) d.hi--;
  return d;
}

static void push_varint(vector<unsigned char> &out, Key v) {
  while (v.hi != 0 || v.lo >= 128) {
    out.push_back(static_cast<unsigned char>((v.lo & 127) | 128));
    ull lo = (v.lo >> 7) | (v.hi << 57);
    v.hi >>= 7;
    v.lo = lo;
  }
  out.push_back(static_cast<unsigned char>(v.lo));
}

static bool side_clear(const int *board, int side) {
  int base = side == 0 ? 0 : pit_n + 1;
  REP(i, pit_n) if (board[base + i]) return false;
  return true;
}

int main(int argc, char **argv) {
  if (argc < 4 || ((argc - 2) % 2) != 0) {
    cerr << "usage: gen_data.exe pack.bin pits maxN ...\n";
    return 1;
  }
  const char *out_path = argv[1];
  vector<pair<int, int>> specs;
  for (int i = 2; i < argc; i += 2) {
    specs.push_back({atoi(argv[i]), atoi(argv[i + 1])});
  }
  const int known_p3_moves[] = {0, 3, 21, 19, 31, 27, 33, 40, 38, 39, 48, 1, 50, 47, 55};
  const int known_p3_first[] = {0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 1, 0, 1, 1};
  const int known_p3_hand[] = {0, 0, 0, 0, 1, 0, 0, 2, 0, 2, 1, 0, 2, 2, 2};

  ofstream out(out_path, ios::binary);
  write_u32(out, 0x324E414Du);
  write_u32(out, static_cast<uint32_t>(specs.size()));

  for (auto spec : specs) {
    int pits = spec.first;
    int max_n = spec.second;
    if (pits < 1 || pits > max_pits || max_n < 1 || max_n * pits * 2 >= (1 << bit_len)) {
      cerr << "bad spec " << pits << " " << max_n << "\n";
      return 1;
    }
    pit_n = pits;
    memo.reset();
    for (int n = 1; n <= max_n; n++) {
      auto root = dfs(initial_hash(n));
      int moves = max_score - abs(root.first);
      cout << "p=" << pits << " n=" << n << " moves=" << moves
           << " first=" << (root.first > 0) << " hand=" << root.second
           << " memo=" << memo.sz << "\n"
           << flush;
      if (pits == 3 && n <= 14) {
        if (moves != known_p3_moves[n] || (root.first > 0) != known_p3_first[n] ||
            root.second != known_p3_hand[n]) {
          cerr << "p=3 regression n=" << n << "\n";
          return 1;
        }
      }
    }

    int bits = hand_bits_for(pits);
    unordered_map<Key, int, KeyHash> canon;
    int conflict = 0;
    auto add = [&](Key pits_only, int code) {
      if (code < 0 || code > pit_n) {
        conflict++;
        return;
      }
      auto it = canon.find(pits_only);
      if (it == canon.end()) canon.emplace(pits_only, code);
      else if (it->second != code) conflict++;
    };
    for (const auto &e : memo.tab) {
      if (e.key == empty_key) continue;
      bool is_first;
      int board[max_cells];
      hash_to_board(e.key, is_first, board);
      Key key = is_first ? pit_key_from(e.key) : pit_key_from(mirror_key(e.key));
      add(key, relative_hand(e.hand));
    }

    auto lookup = [&](const int *board, bool mirrored) {
      int view[max_cells] = {};
      if (!mirrored) {
        REP(i, max_cells) view[i] = board[i];
      } else {
        REP(i, pit_n) {
          view[i] = board[pit_n + 1 + i];
          view[pit_n + 1 + i] = board[i];
        }
      }
      auto it = canon.find(board_to_hash(false, view));
      return it == canon.end() ? -1 : it->second;
    };

    long long bad_hand = 0, bad_sim = 0;
    for (const auto &e : memo.tab) {
      if (e.key == empty_key) continue;
      bool is_first;
      int b[max_cells];
      hash_to_board(e.key, is_first, b);
      int got = lookup(b, !is_first);
      if (got != relative_hand(e.hand)) bad_hand++;

      int steps = 0;
      bool ok = false;
      bool first_win = false;
      for (int guard = 0; guard < 100000; guard++) {
        bool fe = side_clear(b, 0);
        bool se = side_clear(b, 1);
        if (fe || se) {
          ok = fe != se;
          first_win = fe;
          break;
        }
        int hand = lookup(b, !is_first);
        if (hand < 0 || hand == pit_n) break;
        int index = is_first ? hand : hand + pit_n + 1;
        bool pass = moves(b, index);
        fe = side_clear(b, 0);
        se = side_clear(b, 1);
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
    cout << "p=" << pits << " canonical=" << canon.size() << " conflict=" << conflict
         << " bad_hand=" << bad_hand << " bad_sim=" << bad_sim << "\n"
         << flush;
    if (conflict || bad_hand || bad_sim) return 1;

    vector<pair<Key, int>> rows;
    rows.reserve(canon.size());
    for (const auto &it : canon) rows.push_back(it);
    sort(rows.begin(), rows.end());
    vector<unsigned char> deltas;
    Key prev = {0, 0};
    bool started = false;
    for (const auto &row : rows) {
      if (started && !(prev < row.first)) return 1;
      started = true;
      push_varint(deltas, sub_key(row.first, prev));
      prev = row.first;
    }
    vector<unsigned char> hands;
    int bitpos = 0;
    for (const auto &row : rows) {
      int byte = bitpos >> 3;
      int shift = bitpos & 7;
      if ((int)hands.size() <= byte) hands.push_back(0);
      hands[byte] |= static_cast<unsigned char>((row.second << shift) & 255);
      if (shift + bits > 8) {
        if ((int)hands.size() <= byte + 1) hands.push_back(0);
        hands[byte + 1] |= static_cast<unsigned char>(row.second >> (8 - shift));
      }
      bitpos += bits;
    }
    write_u32(out, static_cast<uint32_t>(pits));
    write_u32(out, static_cast<uint32_t>(max_n));
    write_u32(out, static_cast<uint32_t>(rows.size()));
    write_u32(out, static_cast<uint32_t>(bits));
    write_u32(out, static_cast<uint32_t>(deltas.size()));
    out.write(reinterpret_cast<const char *>(deltas.data()), deltas.size());
    out.write(reinterpret_cast<const char *>(hands.data()), hands.size());
    cout << "wrote p=" << pits << " records=" << rows.size() << " deltas=" << deltas.size()
         << "\n"
         << flush;
    memo.reset();
  }
}
