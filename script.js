var boardhistory = [[3, 3, 3, 0, 3, 3, 3, 0, true]];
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
function setDisabled(index, isDisable = true) {
  document.getElementById("button-" + index).disabled = isDisable;
}
function getNumber(index) {
  return Number(document.getElementById("box-" + index).textContent);
}
function setNumber(index, num) {
  document.getElementById("box-" + index).textContent = num;
}
function recordHistory() {
  boardhistory.push([]);
  for (let i = 0; i < 8; i++) {
    boardhistory[boardhistory.length - 1].push(getNumber(i, boardhistory[i]));
  }
  boardhistory[boardhistory.length - 1].push(getFirst());
  document.getElementById("button-reverse").disabled = false;
}
function buttonClicked(index) {
  var number = getNumber(index);
  setNumber(index, 0);
  while (number > 0) {
    index = (index + 1) % 8;
    setNumber(index, getNumber(index) + 1);
    number--;
  }
  if (winCheck()) {
    recordHistory();
    return;
  }
  if (index % 4 != 3) {
    changeTurn();
  } else {
    zeroCheck();
  }
  scoreCheck();
  recordHistory();
}
function changeTurn() {
  const isFirst = getFirst();
  for (let i = 0; i < 3; i++) {
    if (getNumber(i) == 0) {
      setDisabled(i, true);
    } else {
      setDisabled(i, isFirst);
    }
  }
  for (let i = 4; i < 7; i++) {
    if (getNumber(i) == 0) {
      setDisabled(i, true);
    } else {
      setDisabled(i, !isFirst);
    }
  }
  setFirst(!isFirst);
}
function zeroCheck() {
  const isFirst = getFirst();
  for (let i = 0; i < 3; i++) {
    if (!isFirst || getNumber(i) == 0) {
      setDisabled(i, true);
    } else {
      setDisabled(i, false);
    }
  }
  for (let i = 4; i < 7; i++) {
    if (isFirst || getNumber(i) == 0) {
      setDisabled(i, true);
    } else {
      setDisabled(i, false);
    }
  }
}
function winCheck() {
  var won = true;
  for (let i = 0; i < 3; i++) {
    boxNumber = getNumber(i);
    if (boxNumber != 0) {
      won = false;
      break;
    }
  }
  if (won) {
    setTurn("先手勝利");
    setScore(0, true);
    setRecommend("-");
    allDisabled();
    return true;
  }
  won = true;
  for (let i = 4; i < 7; i++) {
    boxNumber = getNumber(i);
    if (boxNumber != 0) {
      won = false;
      break;
    }
  }
  if (won) {
    setTurn("後手勝利");
    setScore(0, false);
    setRecommend("-");
    allDisabled();
    return true;
  }
  return false;
}
let table = null;
const HAND_BLOCK = 64;
function sowStones(board, index) {
  let remain = board[index];
  board[index] = 0;
  while (remain) {
    index = (index + 1) % 8;
    board[index]++;
    remain--;
  }
  return index % 4 != 3;
}
function readVarint(deltas, cursor) {
  let delta = 0;
  let mul = 1;
  while (true) {
    const byte = deltas[cursor.p++];
    delta += (byte & 127) * mul;
    if ((byte & 128) == 0) return delta;
    mul *= 128;
  }
}
function keyAt(index) {
  const block = Math.floor(index / HAND_BLOCK);
  let key = table.ckKey[block];
  const cursor = { p: table.ckOff[block] };
  const steps = index - block * HAND_BLOCK;
  for (let i = 0; i <= steps; i++) {
    key += readVarint(table.deltas, cursor);
  }
  return key;
}
function handAt(index) {
  return (table.hands[index >> 2] >> ((index & 3) * 2)) & 3;
}
function findHand(pits) {
  let target = 0;
  let mul = 1;
  for (let i = 0; i < 6; i++) {
    target += pits[i] * mul;
    mul *= 256;
  }
  let lo = 0;
  let hi = table.count - 1;
  while (lo <= hi) {
    const mid = Math.floor((lo + hi) / 2);
    const got = keyAt(mid);
    if (got == target) return handAt(mid);
    if (got < target) lo = mid + 1;
    else hi = mid - 1;
  }
  return -1;
}
function evaluate() {
  const board = [];
  for (let i = 0; i < 8; i++) board.push(getNumber(i));
  let isFirst = getFirst();
  let steps = 0;
  let recommend = -1;
  for (let guard = 0; guard < 100000; guard++) {
    let firstEmpty = board[0] == 0 && board[1] == 0 && board[2] == 0;
    let secondEmpty = board[4] == 0 && board[5] == 0 && board[6] == 0;
    if (firstEmpty || secondEmpty) {
      return { moves: steps, firstWin: firstEmpty, hand: recommend };
    }
    let pits = [board[0], board[1], board[2], board[4], board[5], board[6]];
    if (!isFirst) {
      pits = [pits[3], pits[4], pits[5], pits[0], pits[1], pits[2]];
    }
    const code = findHand(pits);
    if (code < 0 || code == 3) return null;
    const move = isFirst ? code : code + 4;
    if (recommend < 0) recommend = move;
    const passed = sowStones(board, move);
    firstEmpty = board[0] == 0 && board[1] == 0 && board[2] == 0;
    secondEmpty = board[4] == 0 && board[5] == 0 && board[6] == 0;
    if (passed || firstEmpty || secondEmpty) steps++;
    if (firstEmpty || secondEmpty) {
      return { moves: steps, firstWin: firstEmpty, hand: recommend };
    }
    if (passed) isFirst = !isFirst;
  }
  return null;
}
function scoreCheck() {
  if (!table) return;
  const names = ["A", "B", "C", "", "D", "E", "F"];
  const result = evaluate();
  if (!result) {
    document.getElementById("score").textContent = "解析外";
    setRecommend("-");
    return;
  }
  setScore(result.moves, result.firstWin);
  setRecommend(result.hand >= 0 ? names[result.hand] : "-");
}
function loadTable() {
  const raw = Uint8Array.from(atob(mancalaPack.b64.replace(/\s/g, "")), (c) =>
    c.charCodeAt(0)
  );
  const stream = new Blob([raw]).stream().pipeThrough(new DecompressionStream("gzip"));
  return new Response(stream).arrayBuffer().then((buf) => {
    const bytes = new Uint8Array(buf);
    const view = new DataView(buf);
    if (view.getUint32(0, true) != 0x4d414e43) {
      throw new Error("bad mancala data");
    }
    const count = view.getUint32(4, true);
    const deltaLen = view.getUint32(8, true);
    const deltas = bytes.subarray(12, 12 + deltaLen);
    const hands = bytes.subarray(12 + deltaLen);
    const blocks = Math.ceil(count / HAND_BLOCK);
    const ckKey = new Float64Array(blocks);
    const ckOff = new Uint32Array(blocks);
    let key = 0;
    const cursor = { p: 0 };
    for (let index = 0; index < count; index++) {
      if (index % HAND_BLOCK == 0) {
        ckKey[index / HAND_BLOCK] = key;
        ckOff[index / HAND_BLOCK] = cursor.p;
      }
      key += readVarint(deltas, cursor);
    }
    table = { count, deltas, hands, ckKey, ckOff };
  });
}
function allDisabled() {
  for (let i = 0; i < 3; i++) {
    setDisabled(i, true);
  }
  for (let i = 4; i < 7; i++) {
    setDisabled(i, true);
  }
}
function reset() {
  const pieces = Number(document.getElementById("init-pieces").value);
  for (let i = 0; i < 3; i++) {
    setDisabled(i, false);
    setNumber(i, pieces);
  }
  for (let i = 4; i < 7; i++) {
    setDisabled(i, true);
    setNumber(i, pieces);
  }
  setNumber(3, 0);
  setNumber(7, 0);
  setFirst(true);
  scoreCheck();
  boardhistory = [[pieces, pieces, pieces, 0, pieces, pieces, pieces, 0, true]];
  document.getElementById("button-reverse").disabled = true;
}
function reverse() {
  boardhistory.pop();
  const arr = boardhistory[boardhistory.length - 1];
  for (let i = 0; i < 8; i++) {
    setNumber(i, arr[i]);
  }
  setFirst(arr[8]);
  zeroCheck();
  scoreCheck();
  if (boardhistory.length == 1) {
    document.getElementById("button-reverse").disabled = true;
  }
}
function changeScoreDisplay() {
  if (document.getElementById("hidden-score-check").checked) {
    document.getElementById("score").style.display = "none";
    document.getElementById("recommend").style.display = "none";
  } else {
    document.getElementById("score").style.display = "block";
    document.getElementById("recommend").style.display = "block";
  }
}
window.addEventListener("load", function () {
  let hiddencheckbox = document.getElementById("hidden-score-check");
  changeScoreDisplay();
  hiddencheckbox.addEventListener("change", () => {
    changeScoreDisplay();
  });
  loadTable()
    .then(() => {
      scoreCheck();
    })
    .catch(() => {
      document.getElementById("score").textContent = "読み込みに失敗しました";
      setRecommend("-");
    });
});
