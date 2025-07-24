import https from "https";
import fs from "fs";
import path from "path";
import { AuthManager } from "./auth-manager";
import { WebSocketServerWithAuth } from "./websocket-server";

const certPath = path.resolve(__dirname, "../cert.pem");
const keyPath = path.resolve(__dirname, "../key.pem");

const server = https.createServer({
  cert: fs.readFileSync(certPath),
  key: fs.readFileSync(keyPath),
});

const PORT = 8080;

// Gera PIN dinâmico
const PIN_CODE = generateRandomPin();
console.log(`PIN code for WebSocket authentication: ${PIN_CODE}`);

function generateRandomPin(): string {
  return Math.floor(1000 + Math.random() * 9000).toString();
}

async function main() {
  const authManager = new AuthManager(PIN_CODE);
  const wsServer = new WebSocketServerWithAuth(server, authManager);

  server.listen(PORT, () => {
    console.log(`Secure WebSocket server running at wss://localhost:${PORT}`);
  });

  process.on("SIGINT", () => {
    console.log("Shutting down...");
    process.exit();
  });
}

main().catch((err) => {
  console.error("Fatal error:", err);
  process.exit(1);
});
