import WebSocket from 'ws';

const WS_URL = 'wss://localhost:8080';

// PIN para autenticação - deve ser digitado ou passado via ENV
const PIN_CODE = process.env.PIN_CODE || '1234';

/**
 * Cliente WebSocket que conecta via WSS e ignora certificado inválido (autoassinado)
 */
function startClient() {
  const ws = new WebSocket(WS_URL, {
    rejectUnauthorized: false, // aceita certificado autoassinado (não recomendado para produção)
  });

  ws.on('open', () => {
    console.log('[Client] Connected to secure WebSocket server.');
  });

  ws.on('message', (data) => {
    const message = data.toString();

    try {
      const parsed = JSON.parse(message);
      handleMessage(ws, parsed);
    } catch (err) {
      console.warn('[Client] Received non-JSON message:', message);
    }
  });

  ws.on('close', () => {
    console.log('[Client] Connection closed by server.');
  });

  ws.on('error', (error) => {
    console.error('[Client] Error:', error);
  });
}

function handleMessage(ws: WebSocket, message: any) {
  switch (message.type) {
    case 'request_pin':
      console.log('[Client] Server requested PIN. Sending...');
      ws.send(PIN_CODE);
      break;

    case 'auth_success':
      console.log('[Client] Authentication successful.');
      break;

    case 'auth_fail':
      console.error('[Client] Authentication failed:', message.message);
      ws.close();
      break;

    case 'update':
      console.log('[Client] Update received:', message.data);
      break;

    case 'info':
      console.log('[Client] Info:', message.message);
      break;

    default:
      console.log('[Client] Unknown message:', message);
  }
}

startClient();