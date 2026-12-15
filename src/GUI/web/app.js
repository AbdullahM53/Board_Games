const GAMES = [
  { id: "memory", icon: "? X", title: "Memory XO" },
  { id: "word", icon: "C A T", title: "Word XO" },
  { id: "diamond", icon: "◆", title: "Diamond XO" },
  { id: "xo5x5", icon: "5×5", title: "5x5 Tic-Tac-Toe" },
  { id: "pyramid", icon: "▲", title: "Pyramid XO" },
  { id: "infinity", icon: "∞", title: "Infinity XO" },
  { id: "misere", icon: "✕✕✕", title: "Misere XO" },
  { id: "xo4x4", icon: "4×4", title: "4x4 Moving XO" }
];

let selectedGame1 = "memory";
let selectedGame2 = "word";
let currentMode = "ai";
let dualMode = false;
let casterEnabled = true;
let lastProbX = 50;

let ws = null;
let roomId = null;
let mySymbol = "X";
let peerConn = null;
let localStream = null;
let micEnabled = true;
let deafened = false;

const RTC_CONFIG = { iceServers: [{ urls: "stun:stun.l.google.com:19302" }] };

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
    title.textContent = `Board ${idx + 1}: ${b.game_id.toUpperCase()} (${b.status})`;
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

        if (cell.val === "X") div.classList.add("sym-X");
        else if (cell.val === "O") div.classList.add("sym-O");
        else if (cell.val === "?") div.classList.add("sym-Q");

        div.textContent = cell.val === " " ? "" : cell.val;
        div.onclick = () => onCellClick(idx, r, c, b.game_id);
        grid.appendChild(div);
      });
    });

    wrapper.appendChild(grid);
    stage.appendChild(wrapper);
  });

  const mainB = state.boards[state.active_slot || 0] || state.boards[0];
  const banner = document.getElementById("turnBanner");
  if (mainB.status === "IN_PROGRESS") {
    banner.textContent = `Turn: ${mainB.turn_name} (${mainB.turn_symbol})`;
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

async function onCellClick(slotIdx, r, c, gameId) {
  let symbol = "";
  if (gameId === "word") {
    const letter = prompt("Enter a letter (A-Z) for Word XO:", "A");
    if (!letter) return;
    symbol = letter.trim().toUpperCase()[0];
  }

  if (typeof window.cpp_submit_move !== "function") {
    addChat("System", "C++ Bridge not connected yet.");
    return;
  }

  const payload = JSON.stringify({ slot: slotIdx, x: r, y: c, symbol });
  const newState = await window.cpp_submit_move(payload);
  renderState(newState);

  if (currentMode === "online" && ws && ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify({ type: "MOVE", roomId, slot: slotIdx, x: r, y: c, symbol: symbol || mySymbol }));
  }
}

function connectServer() {
  const url = document.getElementById("serverUrl").value.trim();
  if (ws && ws.readyState === WebSocket.OPEN) return Promise.resolve();

  return new Promise((resolve, reject) => {
    ws = new WebSocket(url);
    ws.onopen = () => {
      document.getElementById("roomStatus").textContent = "Connected to Server";
      resolve();
    };
    ws.onerror = () => {
      document.getElementById("roomStatus").textContent = "Server Offline (Run node server.js)";
      reject();
    };
    ws.onmessage = async (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.type === "ROOM_CREATED") {
        roomId = msg.roomId;
        mySymbol = "X";
        document.getElementById("roomStatus").textContent = `Room ID: #${roomId} — Waiting for friend...`;
      } else if (msg.type === "MATCH_READY") {
        roomId = msg.roomId;
        mySymbol = msg.symbol;
        document.getElementById("roomStatus").textContent = `In Room #${roomId} as (${mySymbol})`;
        document.getElementById("remoteVoiceName").textContent = msg.peerName || "Online Opponent";
        document.getElementById("remoteVoiceState").textContent = "Connected";
        await launchCppSession("online");
        if (mySymbol === "X") await startWebRTCCall();
      } else if (msg.type === "MOVE") {
        const st = await window.cpp_remote_move(JSON.stringify(msg));
        renderState(st);
      } else if (msg.type === "CHAT") {
        addChat(msg.sender, msg.text);
      } else if (msg.type === "FREEZE") {
        document.querySelectorAll(".board-wrapper").forEach(w => w.classList.add("pressure"));
        speakCaster("Sudden death pressure activated!");
      } else if (msg.type === "RTC_OFFER") {
        await handleWebRTCOffer(msg.offer);
      } else if (msg.type === "RTC_ANSWER") {
        if (peerConn) await peerConn.setRemoteDescription(new RTCSessionDescription(msg.answer));
      } else if (msg.type === "RTC_ICE") {
        if (peerConn && msg.candidate) await peerConn.addIceCandidate(new RTCIceCandidate(msg.candidate));
      }
    };
  });
}

async function initLocalAudio() {
  if (!localStream) {
    localStream = await navigator.mediaDevices.getUserMedia({ audio: true, video: false });
  }
}

function setupPeerConnection() {
  peerConn = new RTCPeerConnection(RTC_CONFIG);
  if (localStream) {
    localStream.getTracks().forEach(t => peerConn.addTrack(t, localStream));
  }
  peerConn.onicecandidate = (e) => {
    if (e.candidate && ws) {
      ws.send(JSON.stringify({ type: "RTC_ICE", roomId, candidate: e.candidate }));
    }
  };
  peerConn.ontrack = (e) => {
    const stream = e.streams[0];
    if (stream.getVideoTracks().length > 0) {
      document.getElementById("screenShareBox").classList.remove("hidden");
      document.getElementById("remoteVideo").srcObject = stream;
    } else {
      const audio = new Audio();
      audio.srcObject = stream;
      audio.muted = deafened;
      audio.play();
      document.getElementById("remoteVoiceCard").classList.add("speaking");
    }
  };
}

async function startWebRTCCall() {
  try {
    await initLocalAudio();
    setupPeerConnection();
    const offer = await peerConn.createOffer();
    await peerConn.setLocalDescription(offer);
    ws.send(JSON.stringify({ type: "RTC_OFFER", roomId, offer }));
  } catch (e) {
    addChat("System", "Mic permission unavailable.");
  }
}

async function handleWebRTCOffer(offer) {
  try {
    await initLocalAudio();
    setupPeerConnection();
    await peerConn.setRemoteDescription(new RTCSessionDescription(offer));
    const answer = await peerConn.createAnswer();
    await peerConn.setLocalDescription(answer);
    ws.send(JSON.stringify({ type: "RTC_ANSWER", roomId, answer }));
  } catch (e) {
    addChat("System", "Could not answer voice call.");
  }
}

async function launchCppSession(modeOverride = null) {
  const mode = modeOverride || currentMode;
  const p1 = document.getElementById("playerName").value.trim() || "Player X";
  document.getElementById("localVoiceName").textContent = `${p1} (You)`;

  if (typeof window.cpp_start_session !== "function") {
    addChat("System", "Waiting for C++ Engine...");
    return;
  }

  const args = JSON.stringify({
    game1: selectedGame1,
    game2: selectedGame2,
    dual: dualMode,
    mode,
    local_symbol: mySymbol,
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
      document.getElementById("onlineControls").classList.toggle("hidden", currentMode !== "online");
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

  document.getElementById("btnCreateRoom").onclick = async () => {
    await connectServer();
    ws.send(JSON.stringify({ type: "CREATE_ROOM", name: document.getElementById("playerName").value }));
  };

  document.getElementById("btnJoinRoom").onclick = async () => {
    await connectServer();
    const code = document.getElementById("roomCodeInput").value.replace("#", "").trim();
    ws.send(JSON.stringify({ type: "JOIN_ROOM", roomId: code, name: document.getElementById("playerName").value }));
  };

  document.getElementById("btnRandomMatch").onclick = async () => {
    await connectServer();
    document.getElementById("roomStatus").textContent = "Searching for random opponent...";
    ws.send(JSON.stringify({ type: "RANDOM_MATCH", name: document.getElementById("playerName").value }));
  };

  document.getElementById("btnAiLifeline").onclick = async () => {
    if (typeof window.cpp_ai_lifeline !== "function") return;
    const st = await window.cpp_ai_lifeline(JSON.stringify({ slot: 0 }));
    renderState(st);
    speakCaster("AI Lifeline deployed!");
  };

  document.getElementById("btnFreeze").onclick = () => {
    document.querySelectorAll(".board-wrapper").forEach(w => w.classList.add("pressure"));
    if (ws && roomId) ws.send(JSON.stringify({ type: "FREEZE", roomId }));
  };

  document.getElementById("timelineSlider").oninput = async (e) => {
    if (typeof window.cpp_jump_history !== "function") return;
    const step = parseInt(e.target.value, 10);
    const st = await window.cpp_jump_history(JSON.stringify({ slot: 0, step }));
    renderState(st);
  };

  document.getElementById("btnMic").onclick = (e) => {
    micEnabled = !micEnabled;
    if (localStream) localStream.getAudioTracks().forEach(t => t.enabled = micEnabled);
    e.target.classList.toggle("active", micEnabled);
    e.target.classList.toggle("danger", !micEnabled);
    e.target.textContent = micEnabled ? "🎤 Mic ON" : "🎤 Muted";
  };

  document.getElementById("btnDeafen").onclick = (e) => {
    deafened = !deafened;
    e.target.classList.toggle("danger", deafened);
    e.target.textContent = deafened ? "🔇 Deafened" : "🔇 Deafen";
  };

  document.getElementById("btnShareScreen").onclick = async () => {
    try {
      const screenStream = await navigator.mediaDevices.getDisplayMedia({ video: true, audio: true });
      document.getElementById("screenShareBox").classList.remove("hidden");
      document.getElementById("remoteVideo").srcObject = screenStream;
      if (peerConn) {
        screenStream.getTracks().forEach(t => peerConn.addTrack(t, screenStream));
        const offer = await peerConn.createOffer();
        await peerConn.setLocalDescription(offer);
        if (ws && roomId) ws.send(JSON.stringify({ type: "RTC_OFFER", roomId, offer }));
      }
    } catch (e) {
      addChat("System", "Screen share cancelled.");
    }
  };

  document.getElementById("btnCloseScreen").onclick = () => {
    document.getElementById("screenShareBox").classList.add("hidden");
  };

  document.getElementById("btnSendChat").onclick = () => {
    const inp = document.getElementById("chatInput");
    const text = inp.value.trim();
    if (!text) return;
    const sender = document.getElementById("playerName").value || "You";
    addChat(sender, text);
    if (ws && roomId && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({ type: "CHAT", roomId, sender, text }));
    }
    inp.value = "";
  };

  setTimeout(() => launchCppSession("ai"), 150);
});