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
const ull turn_msk = 1ull << (bit_len * 6);
const ull pit3_msk = (1ull << (bit_len * 3)) - 1;
const ull empty_key = ~0ull;

struct Entry {
  ull key;
  int score;
  int hand;
};

struct Memo {
  vector<Entry> tab;
  size_t mask = 0;
  size_t sz = 0;

  Memo() { init(1 << 20); }

  static size_t mix(ull x) {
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

  void insert_new(ull key, int score, int hand) {
    size_t i = mix(key) & mask;
    while (tab[i].key != empty_key) i = (i + 1) & mask;
    tab[i] = Entry{key, score, hand};
    sz++;
  }

  void grow() {
    vector<Entry> old = std::move(tab);
    init((mask + 1) * 2);
    for (const auto &e : old) {
      if (e.key != empty_key) insert_new(e.key, e.score, e.hand);
    }
  }

  Entry *find(ull key) {
    size_t i = mix(key) & mask;
    while (tab[i].key != empty_key) {
      if (tab[i].key == key) return &tab[i];
      i = (i + 1) & mask;
    }
    return nullptr;
  }

  void put(ull key, int score, int hand) {
    if ((sz + 1) * 2 > mask + 1) grow();
    size_t i = mix(key) & mask;
    while (tab[i].key != empty_key && tab[i].key != key) i = (i + 1) & mask;
    if (tab[i].key == empty_key) sz++;
    tab[i] = Entry{key, score, hand};
  }
};

Memo memo;

void printvint(vector<int> v)
{
  REP(i, v.size() - 1)
  {
    cout << v[i] << ' ';
  }
  cout << v.back() << endl;
}
void hash_to_board(ull hash, bool &is_first, int board[8])
{
  is_first = hash & turn_msk;
  memset(board, 0, sizeof(int) * 8);
  REP(i, 6)
  {
    board[i + (i >= 3)] = (hash >> (i * bit_len)) & 255;
  }
}
ull board_to_hash(bool is_first, const int *board)
{
  ull res = is_first ? turn_msk : 0;
  REP(i, 6)
  {
    res |= ull(board[i + (i >= 3)]) << (i * bit_len);
  }
  return res;
}
bool moves(int *board, int index)
{
  int remain = board[index];
  board[index] = 0;
  while (remain)
  {
    index = (index + 1) & 7;
    board[index]++;
    remain--;
  }
  return (index & 3) != 3;
}
pair<int, int> dfs(ull hash)
{
  if (Entry *hit = memo.find(hash))
  {
    return {hit->score, hit->hand};
  }
  if (!(hash & pit3_msk))
  {
    memo.put(hash, max_score, -1);
    return {max_score, -1};
  }
  if (!((hash >> (bit_len * 3)) & pit3_msk))
  {
    memo.put(hash, -max_score, -1);
    return {-max_score, -1};
  }
  bool is_first;
  int board[8];
  hash_to_board(hash, is_first, board);
  int best_score = -max_score, best_hand = -1;
  REP(i, 3)
  {
    int index = is_first ? i : i + 4;
    if (!board[index])
    {
      continue;
    }
    int b[8];
    memcpy(b, board, sizeof(b));
    bool change = moves(b, index);
    int score = dfs(board_to_hash(is_first ^ change, b)).first;
    if (!is_first)
    {
      score = -score;
    }
    if (change || score == max_score || score == -max_score)
    {
      if (score > 0)
      {
        score--;
      }
      else if (score < 0)
      {
        score++;
      }
    }
    if (score > best_score)
    {
      best_score = score;
      best_hand = index;
    }
  }
  if (!is_first)
  {
    best_score = -best_score;
  }
  memo.put(hash, best_score, best_hand);
  return {best_score, best_hand};
}
#ifndef MANCALA_NO_MAIN
int main()
{
  ull n;
  cout << "Input stones : ";
  cin >> n;
  assert(n * 6 < 1 << bit_len);
  ull init_board = turn_msk;
  REP(i, 6)
  {
    init_board += n << (bit_len * i);
  }
  dfs(init_board);
  // cout << "{" << endl;
  // for (const auto &e : memo.tab)
  // {
  //   if (e.key == empty_key)
  //   {
  //     continue;
  //   }
  //   cout << e.key << ": [" << e.score << ", " << e.hand << "]," << endl;
  // }
  // cout << "}" << endl;
  // return 0;
  vector<int> board(8, 0);
  REP(i, 6)
  {
    board[i >= 3 ? i + 1 : i] += n;
  }
  bool is_first = true;
  ull hash;
  int score, best_hand, hand;
  while (true)
  {
    hash = board_to_hash(is_first, board.data());
    Entry *e = memo.find(hash);
    assert(e != nullptr);
    score = e->score;
    best_hand = e->hand;
    cout << "board : ";
    printvint(board);
    // cout << "hash : " << hash << endl;
    if (best_hand == -1)
    {
      cout << (score == max_score ? "first win" : "second win") << endl;
      break;
    }
    cout << (is_first ? "first move" : "second move");
    cout << ", score : " << score;
    cout << ", recommend : " << best_hand << endl;
    while (true)
    {
      cout << "next : ";
      cin >> hand;
      if ((is_first && (hand < 0 || 2 < hand)) || (!is_first && (hand < 4 || 6 < hand)))
      {
        cout << "Error: please input valid number " << (is_first ? "0-2" : "4-6") << endl;
        continue;
      }
      if (!board[hand])
      {
        cout << "Error: Block " << hand << " is empty" << endl;
        continue;
      }
      break;
    }
    bool change = moves(board.data(), hand);
    if (change)
    {
      is_first ^= true;
    }
  }
}
#endif
