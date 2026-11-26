import base64
import gzip
import pathlib
import struct
import sys

src = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "pack.bin")
dst = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else "data.js")
max_pieces = int(sys.argv[3]) if len(sys.argv) > 3 else 14
data = src.read_bytes()
magic, count, delta_len = struct.unpack_from("<III", data, 0)
if magic != 0x4D414E43:
    raise SystemExit("bad magic")
deltas = data[12 : 12 + delta_len]
hands = data[12 + delta_len :]
BLOCK = 64
blocks = (count + BLOCK - 1) // BLOCK
ck_key = [0] * blocks
ck_off = [0] * blocks
key = 0
pos = 0
index = 0
while index < count:
    if index % BLOCK == 0:
        ck_key[index // BLOCK] = key
        ck_off[index // BLOCK] = pos
    delta = 0
    shift = 0
    while True:
        byte = deltas[pos]
        pos += 1
        delta += (byte & 127) << shift
        shift += 7
        if byte < 128:
            break
    key += delta
    index += 1


def get_key(i):
    block = i // BLOCK
    got = ck_key[block]
    cursor = ck_off[block]
    for _ in range(i - block * BLOCK + 1):
        delta = 0
        shift = 0
        while True:
            byte = deltas[cursor]
            cursor += 1
            delta += (byte & 127) << shift
            shift += 7
            if byte < 128:
                break
        got += delta
    return got


def hand_at(i):
    return (hands[i >> 2] >> ((i & 3) * 2)) & 3


def find_hand(pits):
    target = 0
    mul = 1
    for value in pits:
        target += value * mul
        mul *= 256
    lo, hi = 0, count - 1
    while lo <= hi:
        mid = (lo + hi) // 2
        got = get_key(mid)
        if got == target:
            return hand_at(mid)
        if got < target:
            lo = mid + 1
        else:
            hi = mid - 1
    return -1


def sow(board, index):
    remain = board[index]
    board[index] = 0
    while remain:
        index = (index + 1) % 8
        board[index] += 1
        remain -= 1
    return (index % 4) != 3


def evaluate(board, is_first):
    board = board[:]
    steps = 0
    recommend = -1
    for _ in range(100000):
        first_empty = board[0] == 0 and board[1] == 0 and board[2] == 0
        second_empty = board[4] == 0 and board[5] == 0 and board[6] == 0
        if first_empty or second_empty:
            return steps, first_empty, recommend
        pits = [board[0], board[1], board[2], board[4], board[5], board[6]]
        if not is_first:
            pits = [pits[3], pits[4], pits[5], pits[0], pits[1], pits[2]]
        code = find_hand(pits)
        if code < 0 or code == 3:
            return None
        move = code if is_first else code + 4
        if recommend < 0:
            recommend = move
        passed = sow(board, move)
        first_empty = board[0] == 0 and board[1] == 0 and board[2] == 0
        second_empty = board[4] == 0 and board[5] == 0 and board[6] == 0
        if passed or first_empty or second_empty:
            steps += 1
        if first_empty or second_empty:
            return steps, first_empty, recommend
        if passed:
            is_first = not is_first
    return None


expected = {
    1: (3, True, 0),
    2: (21, True, 0),
    3: (19, True, 0),
    4: (31, True, 1),
    5: (27, True, 0),
    6: (33, True, 0),
    7: (40, False, 2),
    8: (38, False, 0),
    9: (39, True, 2),
    10: (48, False, 1),
    11: (1, True, 0),
    12: (50, False, 2),
    13: (47, True, 2),
    14: (55, True, 2),
}
for stones, want in expected.items():
    got = evaluate([stones, stones, stones, 0, stones, stones, stones, 0], True)
    if got != want:
        raise SystemExit(f"n={stones} got {got} want {want}")
    board = [stones, stones, stones, 0, stones, stones, stones, 0]
    is_first = True
    moves = [0, 1, 2] if is_first else [4, 5, 6]
    alt = [m for m in moves if m != want[2] and board[m]]
    if alt:
        passed = sow(board, alt[-1])
        ended = (board[0] == board[1] == board[2] == 0) or (
            board[4] == board[5] == board[6] == 0
        )
        if not ended:
            if passed:
                is_first = not is_first
            if evaluate(board, is_first) is None:
                raise SystemExit(f"missing line n={stones}")

gz = gzip.compress(data, mtime=0, compresslevel=9)
b64 = base64.b64encode(gz).decode("ascii")
lines = [b64[i : i + 120] for i in range(0, len(b64), 120)]
text = (
    "var mancalaPack = {\n"
    f"  maxPieces: {max_pieces},\n"
    "  b64: `\n" + "\n".join(lines) + "\n`\n};\n"
)
dst.write_text(text, encoding="ascii", newline="\n")
print(f"records={count} gzip={len(gz)} js={dst.stat().st_size}")
