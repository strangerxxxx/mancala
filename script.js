const FIRST_PITS = [0, 1, 2];
const SECOND_PITS = [4, 5, 6];
const PIT_COUNT = 8;
const LABEL = ["A", "B", "C", "", "D", "E", "F"];
const HASH_RATE = 256;
const MAX_SCORE = 30000;

let boardHistory = [[3, 3, 3, 0, 3, 3, 3, 0, true]];
let isFirstTurn = true;

function setTurn(str) {
  document.getElementById("hand").textContent = str;
}

function getFirst() {
  return isFirstTurn;
}

function setFirst(isFirst = true) {
  isFirstTurn = isFirst;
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

function updateButtons(isFirst) {
  for (const i of FIRST_PITS) {
    setDisabled(i, !isFirst || getNumber(i) === 0);
  }
  for (const i of SECOND_PITS) {
    setDisabled(i, isFirst || getNumber(i) === 0);
  }
}

function allDisabled() {
  for (const i of FIRST_PITS) {
    setDisabled(i, true);
  }
  for (const i of SECOND_PITS) {
    setDisabled(i, true);
  }
}

function setReverseDisabled(disabled) {
  document.getElementById("button-reverse").disabled = disabled;
}

function recordHistory() {
  const snapshot = [];
  for (let i = 0; i < PIT_COUNT; i++) {
    snapshot.push(getNumber(i));
  }
  snapshot.push(getFirst());
  boardHistory.push(snapshot);
  setReverseDisabled(false);
}

function buttonClicked(index) {
  let number = getNumber(index);
  setNumber(index, 0);
  while (number > 0) {
    index = (index + 1) % PIT_COUNT;
    setNumber(index, getNumber(index) + 1);
    number--;
  }
  if (winCheck()) {
    recordHistory();
    return;
  }
  if (index % 4 !== 3) {
    changeTurn();
  } else {
    zeroCheck();
  }
  scoreCheck();
  recordHistory();
}

function changeTurn() {
  const nextIsFirst = !getFirst();
  updateButtons(nextIsFirst);
  setFirst(nextIsFirst);
}

function zeroCheck() {
  updateButtons(getFirst());
}

function isSideEmpty(pits) {
  return pits.every((i) => getNumber(i) === 0);
}

function declareWin(firstWin) {
  setTurn(firstWin ? "先手勝利" : "後手勝利");
  setScore(0, firstWin);
  setRecommend("-");
  allDisabled();
}

function winCheck() {
  if (isSideEmpty(FIRST_PITS)) {
    declareWin(true);
    return true;
  }
  if (isSideEmpty(SECOND_PITS)) {
    declareWin(false);
    return true;
  }
  return false;
}

function getHash() {
  let hash = 0;
  let mul = 1;
  for (const i of FIRST_PITS) {
    hash += getNumber(i) * mul;
    mul *= HASH_RATE;
  }
  for (const i of SECOND_PITS) {
    hash += getNumber(i) * mul;
    mul *= HASH_RATE;
  }
  if (getFirst()) {
    hash += mul;
  }
  return hash;
}

function scoreCheck() {
  const entry = typeof boardhash !== "undefined" ? boardhash[getHash()] : undefined;
  if (!entry) {
    document.getElementById("score").textContent = "評価データなし";
    setRecommend("-");
    return;
  }
  const score = Number(entry[0]);
  setScore(MAX_SCORE - Math.abs(score), score > 0);
  const recommend = Number(entry[1]) >= 0 ? LABEL[entry[1]] : "-";
  setRecommend(recommend);
}

function reset() {
  const pieces = Number(document.getElementById("init-pieces").value);
  for (const i of FIRST_PITS) {
    setNumber(i, pieces);
  }
  for (const i of SECOND_PITS) {
    setNumber(i, pieces);
  }
  setNumber(3, 0);
  setNumber(7, 0);
  setFirst(true);
  updateButtons(true);
  scoreCheck();
  boardHistory = [
    [pieces, pieces, pieces, 0, pieces, pieces, pieces, 0, true],
  ];
  setReverseDisabled(true);
}

function reverse() {
  boardHistory.pop();
  const arr = boardHistory[boardHistory.length - 1];
  for (let i = 0; i < PIT_COUNT; i++) {
    setNumber(i, arr[i]);
  }
  setFirst(arr[8]);
  zeroCheck();
  scoreCheck();
  if (boardHistory.length === 1) {
    setReverseDisabled(true);
  }
}

function changeScoreDisplay() {
  const hidden = document.getElementById("hidden-score-check").checked;
  const display = hidden ? "none" : "block";
  document.getElementById("score").style.display = display;
  document.getElementById("recommend").style.display = display;
}

window.addEventListener("load", function () {
  changeScoreDisplay();
  scoreCheck();
  document
    .getElementById("hidden-score-check")
    .addEventListener("change", changeScoreDisplay);
});
