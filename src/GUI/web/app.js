const GAMES = [
  { id: "sus", icon: "S U S", title: "SUS Game" },
  { id: "fourinarow", icon: "● ●", title: "Four in a Row" },
  { id: "numerical", icon: "1 5 9", title: "Numerical XO" },
  { id: "memory", icon: "? X", title: "Memory XO" },
  { id: "word", icon: "C A T", title: "Word XO" },
  { id: "diamond", icon: "◆", title: "Diamond XO" },
  { id: "xo5x5", icon: "5×5", title: "5x5 Tic-Tac-Toe" },
  { id: "pyramid", icon: "▲", title: "Pyramid XO" },
  { id: "infinity", icon: "∞", title: "Infinity XO" },
  { id: "misere", icon: "✕✕✕", title: "Misere XO" },
  { id: "xo4x4", icon: "4×4", title: "4x4 Moving XO" }
];

let selectedGame1 = "numerical";
let selectedGame2 = "word";
let currentMode = "ai";
let dualMode = false;
let casterEnabled = true;
let lastProbX = 50;
let selectedOrigin = null; // For 4x4 Moving XO: { slot, r, c }

function renderGameSelectors() {
  const g1 = document.getElementById("gameGrid1");
  const g2 = document.getElementById("gameGrid2");
  if (!g1 || !g2) return;
  g1.innerHTML = "";
  g2.innerHTML = "";

  GAMES.forEach(g => {
    const c1 = document.createElement("div");
    c1.className = "game-card" + (selectedGame1 === g.id ? " selected" : "");
    c1.innerHTML = `<div class="g-icon">${g.icon}</div><div class="g-title">${g.title}</div>`;
    c1.onclick = () => { selectedGame1 = g.id; renderGameSelectors(); };
    g1.appendChild(c1);

    const c2 = document.createElement("div");
    c2.className = "game-card" + (selectedGame2 === g.id ? " selected" : "");
    c2.innerHTML = `<div class="g-icon">${g.icon}</div><div class="g-title">${g.title}</div>`;
    c2.onclick = () => { selectedGame2 = g.id; renderGameSelectors(); };
    g2.appendChild(c2);
  });
}

function addChat(sender, text, isCaster = false) {
  const feed = document.getElementById("chatMessages");
  if (!feed) return;
  const div = document.createElement("div");
  div.className = "msg-item" + (isCaster ? " caster" : "");
  div.innerHTML = `<strong>${sender}:</strong> ${text}`;
  feed.appendChild(div);
  feed.scrollTop = feed.scrollHeight;
}

function speakCaster(line) {
  addChat("🎙️ AI Caster", line, true);
  if (casterEnabled && "speechSynthesis" in window) {
    window.speechSynthesis.cancel();
    const utter = new SpeechSynthesisUtterance(line);
    utter.rate = 1.12;
    utter.pitch = 1.05;
    window.speechSynthesis.speak(utter);
  }
}

function renderState(stateJsonStr) {
  const state = typeof stateJsonStr === "string" ? JSON.parse(stateJsonStr) : stateJsonStr;
  const stage = document.getElementById("boardsStage");
  if (!stage) return;
  stage.innerHTML = "";

  if (!state.boards || state.boards.length === 0) return;

  state.boards.forEach((b, idx) => {
    const wrapper = document.createElement("div");
    wrapper.className = "board-wrapper";
    wrapper.id = `boardWrap_${idx}`;

    const title = document.createElement("div");
    title.className = "board-title";
    title.textContent = `Board ${idx + 1}: ${b.game_id.toUpperCase()} (${b.status})` +
      (b.extra_info ? ` • ${b.extra_info}` : "");
    wrapper.appendChild(title);

    const grid = document.createElement("div");
    grid.className = "board-grid";
    const cellSize = b.cols >= 7 ? 42 : (b.cols >= 5 ? 48 : 66);
    grid.style.gridTemplateColumns = `repeat(${b.cols}, ${cellSize}px)`;

    b.grid.forEach((row, r) => {
      row.forEach((cell, c) => {
        const div = document.createElement("div");
        div.className = "cell" + (!cell.valid ? " invalid" : "");
        div.style.width = `${cellSize}px`;
        div.style.height = `${cellSize}px`;

        if (selectedOrigin && selectedOrigin.slot === idx && selectedOrigin.r === r && selectedOrigin.c === c) {
          div.style.outline = "3px solid #f59e0b";
          div.style.background = "rgba(245, 158, 11, 0.25)";
        }

        if (cell.val === "X" || cell.val === "S" || ["1","3","5","7","9"].includes(cell.val)) div.classList.add("sym-X");
        else if (cell.val === "O" || cell.val === "U" || ["2","4","6","8"].includes(cell.val)) div.classList.add("sym-O");
        else if (cell.val === "?") div.classList.add("sym-Q");

        div.textContent = cell.val === " " ? "" : cell.val;
        if (cell.valid) {
          div.onclick = () => onCellClick(idx, r, c, b, state);
        }
        grid.appendChild(div);
      });
    });

    wrapper.appendChild(grid);
    stage.appendChild(wrapper);
  });

  const mainB = state.boards[state.active_slot || 0] || state.boards[0];
  const banner = document.getElementById("turnBanner");
  if (state.boards.length > 1) {
    banner.textContent = state.boards.map((b, i) =>
      `B${i+1}: ${b.status === "IN_PROGRESS" ? b.turn_name + " (" + b.turn_symbol + ")" : b.status_message}`
    ).join("  |  ");
  } else if (mainB.status === "IN_PROGRESS") {
    let hint = "";
    if (mainB.game_id === "xo4x4") hint = " — Click your piece, then an adjacent empty cell";
    else if (mainB.game_id === "numerical") hint = mainB.turn_symbol === "X" ? " — Odd (1,3,5,7,9)" : " — Even (2,4,6,8)";
    else if (mainB.game_id === "misere") hint = " — Avoid 3-in-a-row!"; else if (mainB.game_id === "fourinarow") hint = " — Click any column to drop your piece!"; else if (mainB.game_id === "sus") hint = " — Form S-U-S sequences!";
    banner.textContent = `Turn: ${mainB.turn_name} (${mainB.turn_symbol})${hint}`;
  } else {
    banner.textContent = `🏆 ${mainB.status_message}`;
    speakCaster(mainB.status_message);
  }

  const probX = mainB.win_prob_x ?? 50;
  document.getElementById("probX").textContent = `${probX}%`;
  document.getElementById("probO").textContent = `${100 - probX}%`;
  document.getElementById("winbarFill").style.width = `${probX}%`;

  if (Math.abs(probX - lastProbX) >= 15 && mainB.status === "IN_PROGRESS") {
    speakCaster(probX > lastProbX ? "Massive swing in favor of X!" : "O turns the tables with a sharp move!");
  }
  lastProbX = probX;

  const slider = document.getElementById("timelineSlider");
  slider.max = mainB.history_count || 0;
  slider.value = mainB.history_count || 0;
  document.getElementById("timelineLabel").textContent = `Move ${slider.value} / ${slider.max}`;
}

async function onCellClick(slotIdx, r, c, boardObj, fullState) {
  if (boardObj.status !== "IN_PROGRESS") return;
  let symbol = "";
  let payloadObj = { slot: slotIdx, x: r, y: c };

  if (boardObj.game_id === "xo4x4") {
    const clickedVal = boardObj.grid[r][c].val;
    if (clickedVal === boardObj.turn_symbol) {
      selectedOrigin = { slot: slotIdx, r, c };
      renderState(fullState);
      return;
    }
    if (!selectedOrigin || selectedOrigin.slot !== slotIdx) {
      addChat("Hint", `Select one of your '${boardObj.turn_symbol}' pieces first, then click an adjacent empty square.`);
      return;
    }
    payloadObj.from_x = selectedOrigin.r;
    payloadObj.from_y = selectedOrigin.c;
    selectedOrigin = null;
  } else if (boardObj.game_id === "word") {
    if (boardObj.grid[r][c].val !== " ") return;
    const letter = prompt("Enter a letter (A-Z) for Word XO:", "A");
    if (!letter) return;
    symbol = letter.trim().toUpperCase()[0];
    payloadObj.symbol = symbol;
  } else if (boardObj.game_id === "numerical") {
    if (boardObj.grid[r][c].val !== " ") return;
    const used = new Set();
    boardObj.grid.forEach(row => row.forEach(cell => { if (cell.val !== " ") used.add(cell.val); }));
    const isOdd = boardObj.turn_symbol === "X";
    const pool = (isOdd ? ["1","3","5","7","9"] : ["2","4","6","8"]).filter(n => !used.has(n));
    if (pool.length === 0) return;
    const chosen = prompt(`Choose ${isOdd ? "Odd" : "Even"} number (${pool.join(", ")}):`, pool[0]);
    if (!chosen || !pool.includes(chosen.trim())) return;
    payloadObj.symbol = chosen.trim();
  }

  if (typeof window.cpp_submit_move !== "function") return;
  const newState = await window.cpp_submit_move(JSON.stringify(payloadObj));
  renderState(newState);
}

async function launchCppSession(modeOverride = null) {
  selectedOrigin = null;
  const mode = modeOverride || currentMode;
  const p1 = document.getElementById("playerName").value.trim() || "Player X";

  document.getElementById("localPlayerLabel").textContent = `${p1} (Player X)`;
  if (mode === "ai") {
    document.getElementById("secondPlayerLabel").textContent = "Smart Minimax AI (O)";
    document.getElementById("secondPlayerSub").textContent = "AI Engine Ready";
  } else {
    document.getElementById("secondPlayerLabel").textContent = "Player O (Local)";
    document.getElementById("secondPlayerSub").textContent = "Same Device 2P";
  }

  if (typeof window.cpp_start_session !== "function") return;

  const args = JSON.stringify({
    game1: selectedGame1,
    game2: selectedGame2,
    dual: dualMode,
    mode,
    local_symbol: "X",
    p1_name: p1
  });

  const state = await window.cpp_start_session(args);
  renderState(state);
}

window.addEventListener("DOMContentLoaded", () => {
  renderGameSelectors();

  document.querySelectorAll(".mode-btn").forEach(btn => {
    btn.onclick = () => {
      document.querySelectorAll(".mode-btn").forEach(b => b.classList.remove("active"));
      btn.classList.add("active");
      currentMode = btn.dataset.mode;
    };
  });

  document.getElementById("btnDualMode").onclick = (e) => {
    dualMode = !dualMode;
    e.target.classList.toggle("active", dualMode);
    e.target.textContent = dualMode ? "⚡ Dual-Board: ON" : "⚡ Dual-Board: OFF";
    document.getElementById("game2Section").classList.toggle("hidden", !dualMode);
  };

  document.getElementById("btnShoutcaster").onclick = (e) => {
    casterEnabled = !casterEnabled;
    e.target.classList.toggle("active", casterEnabled);
    e.target.textContent = casterEnabled ? "🎙️ AI Caster: ON" : "🎙️ AI Caster: OFF";
  };

  document.getElementById("btnStartMatch").onclick = () => launchCppSession();

  document.getElementById("btnAiLifeline").onclick = async () => {
    if (typeof window.cpp_ai_lifeline !== "function") return;
    const st = await window.cpp_ai_lifeline(JSON.stringify({ slot: 0 }));
    renderState(st);
    speakCaster("AI Lifeline deployed!");
  };

  document.getElementById("btnFreeze").onclick = () => {
    document.querySelectorAll(".board-wrapper").forEach(w => w.classList.add("pressure"));
    speakCaster("Sudden death pressure activated!");
  };

  document.getElementById("timelineSlider").oninput = async (e) => {
    if (typeof window.cpp_jump_history !== "function") return;
    const step = parseInt(e.target.value, 10);
    const st = await window.cpp_jump_history(JSON.stringify({ slot: 0, step }));
    renderState(st);
  };

  document.getElementById("btnSendChat").onclick = () => {
    const inp = document.getElementById("chatInput");
    const text = inp.value.trim();
    if (!text) return;
    const sender = document.getElementById("playerName").value || "You";
    addChat(sender, text);
    inp.value = "";
  };
});



