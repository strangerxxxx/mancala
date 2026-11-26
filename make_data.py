import base64
import gzip
import pathlib
import struct
import sys

src = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "pack.bin")
dst = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else "data.js")
data = src.read_bytes()
magic, table_count = struct.unpack_from("<II", data, 0)
if magic != 0x324E414D:
    raise SystemExit("bad magic")

BLOCK = 64
offset = 8
tables = []
for _ in range(table_count):
    pits, max_n, count, hand_bits, delta_len = struct.unpack_from("<IIIII", data, offset)
    offset += 20
    deltas = data[offset : offset + delta_len]
    offset += delta_len
    hand_bytes = (count * hand_bits + 7) // 8
    hands = data[offset : offset + hand_bytes]
    offset += hand_bytes
    blocks = (count + BLOCK - 1) // BLOCK
    ck_key = [0] * blocks
    ck_off = [0] * blocks
    key = 0
    pos = 0
    index = 0
    prev = -1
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
        if key <= prev:
            raise SystemExit(f"pits={pits} key did not increase")
        prev = key
        index += 1
    if pos != len(deltas):
        raise SystemExit(f"pits={pits} unused delta bytes")
    tables.append(
        {
            "pits": pits,
            "max_n": max_n,
            "count": count,
            "hand_bits": hand_bits,
            "deltas": deltas,
            "hands": hands,
            "ck_key": ck_key,
            "ck_off": ck_off,
        }
    )
if offset != len(data):
    raise SystemExit("trailing bytes")


def get_key(table, i):
    block = i // BLOCK
    got = table["ck_key"][block]
    cursor = table["ck_off"][block]
    deltas = table["deltas"]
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


def hand_at(table, i):
    bits = table["hand_bits"]
    bit = i * bits
    byte = bit >> 3
    shift = bit & 7
    raw = table["hands"][byte] >> shift
    if shift + bits > 8:
        raw |= table["hands"][byte + 1] << (8 - shift)
    return raw & ((1 << bits) - 1)


def find_hand(table, pits):
    target = 0
    mul = 1
    for value in pits:
        target += value * mul
        mul *= 256
    lo, hi = 0, table["count"] - 1
    while lo <= hi:
        mid = (lo + hi) // 2
        got = get_key(table, mid)
        if got == target:
            return hand_at(table, mid)
        if got < target:
            lo = mid + 1
        else:
            hi = mid - 1
    return -1


def cell_count(pits):
    return pits * 2 + 2


def sow(board, index, pits):
    remain = board[index]
    board[index] = 0
    cells = cell_count(pits)
    while remain:
        index = (index + 1) % cells
        board[index] += 1
        remain -= 1
    return (index % (pits + 1)) != pits


def side_empty(board, pits, side):
    base = 0 if side == 0 else pits + 1
    return all(board[base + i] == 0 for i in range(pits))


def evaluate(table, board, is_first):
    pits = table["pits"]
    board = board[:]
    steps = 0
    recommend = -1
    for _ in range(100000):
        first_empty = side_empty(board, pits, 0)
        second_empty = side_empty(board, pits, 1)
        if first_empty or second_empty:
            return steps, first_empty, recommend
        if is_first:
            values = board[0:pits] + board[pits + 1 : pits * 2 + 1]
        else:
            values = board[pits + 1 : pits * 2 + 1] + board[0:pits]
        code = find_hand(table, values)
        if code < 0 or code == pits:
            return None
        move = code if is_first else code + pits + 1
        if recommend < 0:
            recommend = move
        passed = sow(board, move, pits)
        first_empty = side_empty(board, pits, 0)
        second_empty = side_empty(board, pits, 1)
        if passed or first_empty or second_empty:
            steps += 1
        if first_empty or second_empty:
            return steps, first_empty, recommend
        if passed:
            is_first = not is_first
    return None


def opening(pits, stones):
    board = [0] * cell_count(pits)
    for i in range(pits):
        board[i] = stones
        board[pits + 1 + i] = stones
    return board


expected_p3 = {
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

by_pits = {table["pits"]: table for table in tables}
for pits, table in by_pits.items():
    for stones in range(1, table["max_n"] + 1):
        got = evaluate(table, opening(pits, stones), True)
        if got is None:
            raise SystemExit(f"missing p={pits} n={stones}")
        if pits == 3 and stones in expected_p3 and got != expected_p3[stones]:
            raise SystemExit(f"p=3 n={stones} got {got} want {expected_p3[stones]}")
        print(f"p={pits} n={stones} moves={got[0]} first={int(got[1])} hand={got[2]}")

if offset != len(data):
    raise SystemExit("length mismatch")

max_pieces = {table["pits"]: table["max_n"] for table in tables}
pieces_literal = ", ".join(f"{pits}: {max_n}" for pits, max_n in sorted(max_pieces.items()))
gz = gzip.compress(data, mtime=0, compresslevel=9)
b64 = base64.b64encode(gz).decode("ascii")
lines = [b64[i : i + 120] for i in range(0, len(b64), 120)]
text = (
    "var mancalaPack = {\n"
    f"  maxPieces: {{{pieces_literal}}},\n"
    "  b64: `\n" + "\n".join(lines) + "\n`\n};\n"
)
dst.write_text(text, encoding="ascii", newline="\n")
print(f"tables={table_count} gzip={len(gz)} js={dst.stat().st_size}")
