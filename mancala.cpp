#pragma region header
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
typedef unsigned long long ull;
#define REP(i, n) for (ll i = 0; i < (ll)(n); i++)
#define REP3(i, m, n) for (ll i = (m); i < (ll)(n); i++)
#define REPA(i, I) for (const auto &i : I)
#pragma endregion

const int bit_len = 8;
const int max_score = 30000;
const int max_pits = 6;
const int max_cells = max_pits * 2 + 2;

struct Key {
  ull lo, hi;
  bool operator==(const Key &o) const { return lo == o.lo && hi == o.hi; }
  bool operator<(const Key &o) const { return hi < o.hi || (hi == o.hi && lo < o.lo); }
};

const Key empty_key = {~0ull, ~0ull};

int pit_n = 3;

struct Entry {
  Key key;
  int score;
  int hand;
};

struct Memo {
  vector<Entry> tab;
  size_t mask = 0;
  size_t sz = 0;

  Memo() { init(1 << 20); }

  static size_t mix(Key k) {
    ull x = k.lo ^ (k.hi + 0x9e3779b97f4a7c15ull);
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return (size_t)(x ^ (x >> 31));
  }

  void init(size_t cap) {
    size_t c = 2;
    while (c < cap) c <<= 1;
    tab.assign(c, Entry{empty_key, 0, 0});
    mask = c - 1;
    sz = 0;
  }

  void reset() { init(1 << 20); }

  void insert_new(Key key, int score, int hand) {
    size_t i = mix(key) & mask;
    while (!(tab[i].key == empty_key)) i = (i + 1) & mask;
    tab[i] = Entry{key, score, hand};
    sz++;
  }

  void grow() {
    vector<Entry> old = std::move(tab);
    init((mask + 1) * 2);
    for (const auto &e : old) {
      if (!(e.key == empty_key)) insert_new(e.key, e.score, e.hand);
    }
  }

  Entry *find(Key key) {
    size_t i = mix(key) & mask;
    while (!(tab[i].key == empty_key)) {
      if (tab[i].key == key) return &tab[i];
      i = (i + 1) & mask;
    }
    return nullptr;
  }

  void put(Key key, int score, int hand) {
    if ((sz + 1) * 2 > mask + 1) grow();
    size_t i = mix(key) & mask;
    while (!(tab[i].key == empty_key) && !(tab[i].key == key)) i = (i + 1) & mask;
    if (tab[i].key == empty_key) sz++;
    tab[i] = Entry{key, score, hand};
  }
};

Memo memo;

int cell_count() { return pit_n * 2 + 2; }

int stone_index(int pit) { return pit < pit_n ? pit : pit + 1; }

void hash_to_board(Key hash, bool &is_first, int *board) {
  memset(board, 0, sizeof(int) * max_cells);
  int turn_at = pit_n * 2 * bit_len;
  if (turn_at < 64) is_first = (hash.lo >> turn_at) & 1ull;
  else is_first = (hash.hi >> (turn_at - 64)) & 1ull;
  REP(i, pit_n * 2) {
    int shift = i * bit_len;
    ull byte = shift < 64 ? hash.lo >> shift : hash.hi >> (shift - 64);
    board[stone_index(i)] = byte & 255;
  }
}

Key board_to_hash(bool is_first, const int *board) {
  Key res = {0, 0};
  REP(i, pit_n * 2) {
    int shift = i * bit_len;
    ull piece = board[stone_index(i)];
    if (shift < 64) res.lo |= piece << shift;
    else res.hi |= piece << (shift - 64);
  }
  if (is_first) {
    int turn_at = pit_n * 2 * bit_len;
    if (turn_at < 64) res.lo |= 1ull << turn_at;
    else res.hi |= 1ull << (turn_at - 64);
  }
  return res;
}

bool side_empty(const int *board, int side) {
  int base = side == 0 ? 0 : pit_n + 1;
  REP(i, pit_n) {
    if (board[base + i]) return false;
  }
  return true;
}

bool moves(int *board, int index) {
  int remain = board[index];
  board[index] = 0;
  int cells = cell_count();
  while (remain) {
    index++;
    if (index == cells) index = 0;
    board[index]++;
    remain--;
  }
  return index % (pit_n + 1) != pit_n;
}

pair<int, int> dfs(Key hash) {
  if (Entry *hit = memo.find(hash)) {
    return {hit->score, hit->hand};
  }
  bool is_first;
  int board[max_cells];
  hash_to_board(hash, is_first, board);
  if (side_empty(board, 0)) {
    memo.put(hash, max_score, -1);
    return {max_score, -1};
  }
  if (side_empty(board, 1)) {
    memo.put(hash, -max_score, -1);
    return {-max_score, -1};
  }
  int best_score = -max_score, best_hand = -1;
  REP(i, pit_n) {
    int index = is_first ? i : i + pit_n + 1;
    if (!board[index]) continue;
    int b[max_cells];
    memcpy(b, board, sizeof(b));
    bool change = moves(b, index);
    int score = dfs(board_to_hash(is_first ^ change, b)).first;
    if (!is_first) score = -score;
    if (change || score == max_score || score == -max_score) {
      if (score > 0) score--;
      else if (score < 0) score++;
    }
    if (score > best_score) {
      best_score = score;
      best_hand = index;
    }
  }
  if (!is_first) best_score = -best_score;
  memo.put(hash, best_score, best_hand);
  return {best_score, best_hand};
}

Key initial_hash(int n) {
  int board[max_cells] = {};
  REP(i, pit_n) {
    board[i] = n;
    board[pit_n + 1 + i] = n;
  }
  return board_to_hash(true, board);
}

void printvint(vector<int> v) {
  REP(i, v.size() - 1) cout << v[i] << ' ';
  cout << v.back() << endl;
}

#ifndef MANCALA_NO_MAIN
int main() {
  int pits, n;
  cout << "Input pits : ";
  cin >> pits;
  cout << "Input stones : ";
  cin >> n;
  assert(pits >= 1 && pits <= max_pits);
  assert(n >= 1 && n * pits * 2 < (1 << bit_len));
  pit_n = pits;
  dfs(initial_hash(n));
  vector<int> board(cell_count(), 0);
  REP(i, pit_n) {
    board[i] = n;
    board[pit_n + 1 + i] = n;
  }
  bool is_first = true;
  while (true) {
    Entry *e = memo.find(board_to_hash(is_first, board.data()));
    assert(e != nullptr);
    int score = e->score;
    int best_hand = e->hand;
    cout << "board : ";
    printvint(board);
    if (best_hand == -1) {
      cout << (score == max_score ? "first win" : "second win") << endl;
      break;
    }
    cout << (is_first ? "first move" : "second move");
    cout << ", score : " << score;
    cout << ", recommend : " << best_hand << endl;
    int hand;
    while (true) {
      cout << "next : ";
      cin >> hand;
      int lo = is_first ? 0 : pit_n + 1;
      int hi = is_first ? pit_n - 1 : pit_n * 2;
      if (hand < lo || hi < hand) {
        cout << "Error: please input valid number " << lo << "-" << hi << endl;
        continue;
      }
      if (!board[hand]) {
        cout << "Error: Block " << hand << " is empty" << endl;
        continue;
      }
      break;
    }
    if (moves(board.data(), hand)) is_first ^= true;
  }
}
#endif
