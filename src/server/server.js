const WebSocket = require("ws");

const PORT = process.env.PORT || 8080;
const wss = new WebSocket.Server({ port: PORT });

const rooms = new Map();
let randomQueue = [];

function generateRoomId() {
  return Math.floor(10000 + Math.random() * 90000).toString();
}

wss.on("connection", (ws) => {
  ws.on("message", (raw) => {
    let msg;
    try { msg = JSON.parse(raw); } catch { return; }

    if (msg.type === "CREATE_ROOM") {
      const roomId = generateRoomId();
      rooms.set(roomId, { host: ws, hostName: msg.name || "Host", guest: null });
      ws.roomId = roomId;
      ws.send(JSON.stringify({ type: "ROOM_CREATED", roomId }));
    }

    else if (msg.type === "JOIN_ROOM") {
      const room = rooms.get(msg.roomId);
      if (room && !room.guest) {
        room.guest = ws;
        ws.roomId = msg.roomId;
        room.host.send(JSON.stringify({ type: "MATCH_READY", roomId: msg.roomId, symbol: "X", peerName: msg.name }));
        room.guest.send(JSON.stringify({ type: "MATCH_READY", roomId: msg.roomId, symbol: "O", peerName: room.hostName }));
      }
    }

    else if (msg.type === "RANDOM_MATCH") {
      randomQueue = randomQueue.filter(item => item.ws.readyState === WebSocket.OPEN && item.ws !== ws);
      if (randomQueue.length > 0) {
        const opponent = randomQueue.shift();
        const roomId = generateRoomId();
        rooms.set(roomId, { host: opponent.ws, hostName: opponent.name, guest: ws });
        opponent.ws.roomId = roomId;
        ws.roomId = roomId;

        opponent.ws.send(JSON.stringify({ type: "MATCH_READY", roomId, symbol: "X", peerName: msg.name }));
        ws.send(JSON.stringify({ type: "MATCH_READY", roomId, symbol: "O", peerName: opponent.name }));
      } else {
        randomQueue.push({ ws, name: msg.name || "Player" });
      }
    }

    else if (msg.roomId && rooms.has(msg.roomId)) {
      const room = rooms.get(msg.roomId);
      const target = (room.host === ws) ? room.guest : room.host;
      if (target && target.readyState === WebSocket.OPEN) {
        target.send(JSON.stringify(msg));
      }
    }
  });

  ws.on("close", () => {
    randomQueue = randomQueue.filter(item => item.ws !== ws);
    if (ws.roomId && rooms.has(ws.roomId)) {
      rooms.delete(ws.roomId);
    }
  });
});

console.log(`BoardGame Suite Signaling Server running on ws://localhost:${PORT}`);