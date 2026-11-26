let pitCount = 3;
let boardhistory = [];
let tables = {};
let table = null;
const HAND_BLOCK = 64;

function getFirst() {
  return document.getElementById("hand").textContent == "先手番";
}
function setTurn(str) {
  document.getElementById("hand").textContent = str;
}
function setFirst(isFirst = true) {
  setTurn(isFirst ? "先手番" : "後手番");
}
function setScore(remain, firstWin = true) {
  document.getElementById("score").textContent =
    remain + "手で" + (firstWin ? "先手" : "後手") + "勝利";
}
function setRecommend(txt) {
  document.getElementById("recommend").textContent = "推奨手 " + txt;
}
function cellCount() {
  return pitCount * 2 + 2;
}
function stoneMax(pits) {
  return mancalaPack.maxPieces[pits];
}
function labelFor(index) {
  if (index < pitCount) return String.fromCharCode(65 + index);
  if (index > pitCount && index <= pitCount * 2) return String.fromCharCode(64 + index);
  return "-";
}
function setDisabled(index, isDisable = true) {
  const button = document.getElementById("button-" + index);
  if (button) button.disabled = isDisable;
}
function getNumber(index) {
  return Number(document.getElementById("box-" + index).textContent);
}
function setNumber(index, num) {
  document.getElementById("box-" + index).textContent = num;
}
function sideEmptyDom(side) {
  const base = side == 0 ? 0 : pitCount + 1;
  for (let i = 0; i < pitCount; i++) {
    if (getNumber(base + i) != 0) return false;
  }
  return true;
}
function sideEmptyBoard(board, side) {
  const base = side == 0 ? 0 : pitCount + 1;
  for (let i = 0; i < pitCount; i++) {
    if (board[base + i] != 0) return false;
  }
  return true;
}
function fillStoneOptions(prefer) {
  const max = stoneMax(pitCount);
  const select = document.getElementById("init-pieces");
  const current = prefer == null ? Number(select.value) : prefer;
  select.replaceChildren();
  for (let n = 1; n <= max; n++) {
    const option = document.createElement("option");
    option.value = String(n);
    option.textContent = String(n);
    select.appendChild(option);
  }
  const next = Math.min(Math.max(current || 3, 1), max);
  select.value = String(next);
}
function pitNode(index, buttonFirst) {
  const wrap = document.createElement("div");
  wrap.className = "pit";
  const count = document.createElement("p");
  count.className = "count text-center mb-1";
  count.id = "box-" + index;
  count.textContent = "0";
  const button = document.createElement("button");
  button.type = "button";
  button.id = "button-" + index;
  button.className =
    "btn btn-primary w-100" + (pitCount <= 3 ? " btn-lg" : pitCount >= 6 ? " btn-sm" : "");
  button.textContent = labelFor(index);
  button.addEventListener("click", () => buttonClicked(index));
  if (buttonFirst) wrap.append(button, count);
  else wrap.append(count, button);
  return wrap;
}
function goalNode(index) {
  const count = document.createElement("p");
  count.className = "count text-center goal mb-0";
  count.id = "box-" + index;
  count.textContent = "0";
  return count;
}
function place(node, column, row) {
  node.style.gridColumn = String(column);
  node.style.gridRow = String(row);
  return node;
}
function buildBoard() {
  const board = document.getElementById("board");
  board.style.setProperty("--pits", String(pitCount));
  const nodes = [];
  for (let k = 0; k < pitCount; k++) {
    nodes.push(place(pitNode(pitCount + 1 + k, true), pitCount + 1 - k, 1));
    nodes.push(place(pitNode(k, false), k + 2, 3));
  }
  nodes.push(place(goalNode(pitCount * 2 + 1), 1, 2));
  nodes.push(place(goalNode(pitCount), pitCount + 2, 2));
  board.replaceChildren(...nodes);
}
function recordHistory() {
  const row = [];
  for (let i = 0; i < cellCount(); i++) row.push(getNumber(i));
  row.push(getFirst());
  boardhistory.push(row);
  document.getElementById("button-reverse").disabled = false;
}
function buttonClicked(index) {
  let number = getNumber(index);
  setNumber(index, 0);
  const cells = cellCount();
  while (number > 0) {
    index = (index + 1) % cells;
    setNumber(index, getNumber(index) + 1);
    number--;
  }
  if (winCheck()) {
    recordHistory();
    return;
  }
  if (index % (pitCount + 1) != pitCount) changeTurn();
  else zeroCheck();
  scoreCheck();
  recordHistory();
}
function changeTurn() {
  const isFirst = getFirst();
  for (let i = 0; i < pitCount; i++) {
    setDisabled(i, isFirst || getNumber(i) == 0);
  }
  for (let i = 0; i < pitCount; i++) {
    const index = pitCount + 1 + i;
    setDisabled(index, !isFirst || getNumber(index) == 0);
  }
  setFirst(!isFirst);
}
function zeroCheck() {
  const isFirst = getFirst();
  for (let i = 0; i < pitCount; i++) {
    setDisabled(i, !isFirst || getNumber(i) == 0);
  }
  for (let i = 0; i < pitCount; i++) {
    const index = pitCount + 1 + i;
    setDisabled(index, isFirst || getNumber(index) == 0);
  }
}
function winCheck() {
  if (sideEmptyDom(0)) {
    setTurn("先手勝利");
    setScore(0, true);
    setRecommend("-");
    allDisabled();
    return true;
  }
  if (sideEmptyDom(1)) {
    setTurn("後手勝利");
    setScore(0, false);
    setRecommend("-");
    allDisabled();
    return true;
  }
  return false;
}
function sowStones(board, index) {
  let remain = board[index];
  board[index] = 0;
  const cells = board.length;
  while (remain) {
    index = (index + 1) % cells;
    board[index]++;
    remain--;
  }
  return index % (pitCount + 1) != pitCount;
}
function readVarint(deltas, cursor) {
  let delta = 0n;
  let mul = 1n;
  while (true) {
    const byte = BigInt(deltas[cursor.p++]);
    delta += (byte & 127n) * mul;
    if ((byte & 128n) == 0n) return delta;
    mul <<= 7n;
  }
}
function keyAt(index) {
  const block = Math.floor(index / HAND_BLOCK);
  let key = table.ckKey[block];
  const cursor = { p: table.ckOff[block] };
  const steps = index - block * HAND_BLOCK;
  for (let i = 0; i <= steps; i++) key += readVarint(table.deltas, cursor);
  return key;
}
function handAt(index) {
  const bits = table.handBits;
  const bit = index * bits;
  const byte = bit >> 3;
  const shift = bit & 7;
  let value = table.hands[byte] >> shift;
  if (shift + bits > 8) value |= table.hands[byte + 1] << (8 - shift);
  return value & ((1 << bits) - 1);
}
function findHand(pits) {
  let target = 0n;
  let mul = 1n;
  for (let i = 0; i < pits.length; i++) {
    target += BigInt(pits[i]) * mul;
    mul <<= 8n;
  }
  let lo = 0;
  let hi = table.count - 1;
  while (lo <= hi) {
    const mid = (lo + hi) >> 1;
    const got = keyAt(mid);
    if (got == target) return handAt(mid);
    if (got < target) lo = mid + 1;
    else hi = mid - 1;
  }
  return -1;
}
function evaluate() {
  const board = [];
  for (let i = 0; i < cellCount(); i++) board.push(getNumber(i));
  let isFirst = getFirst();
  let steps = 0;
  let recommend = -1;
  for (let guard = 0; guard < 100000; guard++) {
    const firstEmpty = sideEmptyBoard(board, 0);
    const secondEmpty = sideEmptyBoard(board, 1);
    if (firstEmpty || secondEmpty) {
      return { moves: steps, firstWin: firstEmpty, hand: recommend };
    }
    let pits = board.slice(0, pitCount).concat(board.slice(pitCount + 1, pitCount * 2 + 1));
    if (!isFirst) {
      pits = board.slice(pitCount + 1, pitCount * 2 + 1).concat(board.slice(0, pitCount));
    }
    const code = findHand(pits);
    if (code < 0 || code == pitCount) return null;
    const move = isFirst ? code : code + pitCount + 1;
    if (recommend < 0) recommend = move;
    const passed = sowStones(board, move);
    const firstDone = sideEmptyBoard(board, 0);
    const secondDone = sideEmptyBoard(board, 1);
    if (passed || firstDone || secondDone) steps++;
    if (firstDone || secondDone) {
      return { moves: steps, firstWin: firstDone, hand: recommend };
    }
    if (passed) isFirst = !isFirst;
  }
  return null;
}
function scoreCheck() {
  if (!table) return;
  const result = evaluate();
  if (!result) {
    document.getElementById("score").textContent = "解析外";
    setRecommend("-");
    return;
  }
  setScore(result.moves, result.firstWin);
  setRecommend(result.hand >= 0 ? labelFor(result.hand) : "-");
}
function parseTables(buf) {
  const bytes = new Uint8Array(buf);
  const view = new DataView(buf);
  if (view.getUint32(0, true) != 0x324e414d) throw new Error("bad mancala data");
  const tableCount = view.getUint32(4, true);
  let offset = 8;
  const parsed = {};
  for (let t = 0; t < tableCount; t++) {
    const pits = view.getUint32(offset, true);
    const maxPieces = view.getUint32(offset + 4, true);
    const count = view.getUint32(offset + 8, true);
    const handBits = view.getUint32(offset + 12, true);
    const deltaLen = view.getUint32(offset + 16, true);
    offset += 20;
    const deltas = bytes.subarray(offset, offset + deltaLen);
    offset += deltaLen;
    const handBytes = Math.ceil((count * handBits) / 8);
    const hands = bytes.subarray(offset, offset + handBytes);
    offset += handBytes;
    const blocks = Math.ceil(count / HAND_BLOCK);
    const ckKey = new Array(blocks);
    const ckOff = new Uint32Array(blocks);
    let key = 0n;
    const cursor = { p: 0 };
    for (let index = 0; index < count; index++) {
      if (index % HAND_BLOCK == 0) {
        ckKey[index / HAND_BLOCK] = key;
        ckOff[index / HAND_BLOCK] = cursor.p;
      }
      key += readVarint(deltas, cursor);
    }
    parsed[pits] = { pits, maxPieces, count, handBits, deltas, hands, ckKey, ckOff };
  }
  return parsed;
}
function loadTable() {
  const raw = Uint8Array.from(atob(mancalaPack.b64.replace(/\s/g, "")), (c) => c.charCodeAt(0));
  const stream = new Blob([raw]).stream().pipeThrough(new DecompressionStream("gzip"));
  return new Response(stream).arrayBuffer().then((buf) => {
    tables = parseTables(buf);
    table = tables[pitCount];
  });
}
function allDisabled() {
  for (let i = 0; i < pitCount; i++) {
    setDisabled(i, true);
    setDisabled(pitCount + 1 + i, true);
  }
}
function reset() {
  const pieces = Number(document.getElementById("init-pieces").value);
  for (let i = 0; i < pitCount; i++) {
    setDisabled(i, false);
    setNumber(i, pieces);
    setDisabled(pitCount + 1 + i, true);
    setNumber(pitCount + 1 + i, pieces);
  }
  setNumber(pitCount, 0);
  setNumber(pitCount * 2 + 1, 0);
  setFirst(true);
  table = tables[pitCount] || null;
  scoreCheck();
  const row = [];
  for (let i = 0; i < cellCount(); i++) row.push(getNumber(i));
  row.push(true);
  boardhistory = [row];
  document.getElementById("button-reverse").disabled = true;
}
function reverse() {
  boardhistory.pop();
  const arr = boardhistory[boardhistory.length - 1];
  for (let i = 0; i < cellCount(); i++) setNumber(i, arr[i]);
  setFirst(arr[cellCount()]);
  zeroCheck();
  scoreCheck();
  if (boardhistory.length == 1) document.getElementById("button-reverse").disabled = true;
}
function changeScoreDisplay() {
  const hidden = document.getElementById("hidden-score-check").checked;
  document.getElementById("score").style.display = hidden ? "none" : "block";
  document.getElementById("recommend").style.display = hidden ? "none" : "block";
}
function usePitCount(next) {
  pitCount = next;
  const keep = Number(document.getElementById("init-pieces").value);
  fillStoneOptions(keep);
  buildBoard();
  reset();
}
window.addEventListener("load", function () {
  const hidden = document.getElementById("hidden-score-check");
  changeScoreDisplay();
  hidden.addEventListener("change", changeScoreDisplay);
  document.getElementById("pit-count").addEventListener("change", (event) => {
    usePitCount(Number(event.target.value));
  });
  pitCount = Number(document.getElementById("pit-count").value);
  fillStoneOptions(3);
  buildBoard();
  reset();
  loadTable()
    .then(() => {
      table = tables[pitCount];
      scoreCheck();
    })
    .catch(() => {
      document.getElementById("score").textContent = "読み込みに失敗しました";
      setRecommend("-");
    });
});
