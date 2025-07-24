import WebSocket, { Server as WebSocketServer } from 'ws';
import { AuthManager } from './auth-manager';
import { TelemetryDataStore } from './telemetry-data-store';
import { SessionData, TelemetryData } from './types';
import { iRacingServer } from './iracing-server';

interface AuthenticatedClient {
  socket: WebSocket;
  authenticated: boolean;
}

export class WebSocketServerWithAuth {
  private wss: WebSocketServer;
  private authManager: AuthManager;
  private clients = new Set<AuthenticatedClient>();
  private iracing: iRacingServer;

  /**
   * Recebe um servidor HTTPS para usar com WSS
   */
  constructor(
    httpsServer: import('https').Server,
    authManager: AuthManager,
  ) {
    this.authManager = authManager;
    this.iracing = new iRacingServer();
    this.wss = new WebSocketServer({ server: httpsServer });

    this.wss.on('connection', (ws) => this.handleConnection(ws));

    this.iracing.telemetry.on('change', (data: TelemetryData) => {
      this.broadcastData(data);
    });

     this.iracing.session.on('session', (data: SessionData) => {
      this.broadcastData(data);
    });

    console.log('[WebSocketServer] Initialized with secure HTTPS server');
  }

  private handleConnection(ws: WebSocket): void {
    const client: AuthenticatedClient = {
      socket: ws,
      authenticated: false,
    };

    this.clients.add(client);

    ws.on('message', (message) => {
      this.handleMessage(client, message.toString());
    });

    ws.on('close', () => {
      this.clients.delete(client);
    });

    ws.on('error', (error) => {
      console.error('[WebSocket] Client error:', error);
    });

    ws.send(JSON.stringify({ type: 'request_pin', message: 'Please send your 4-digit PIN code to authenticate.' }));
  }

  private handleMessage(client: AuthenticatedClient, message: string): void {
    if (!client.authenticated) {
      if (this.authManager.validatePin(message)) {
        client.authenticated = true;
        client.socket.send(JSON.stringify({ type: 'auth_success', message: 'Authentication successful.' }));
      } else {
        client.socket.send(JSON.stringify({ type: 'auth_fail', message: 'Invalid PIN. Connection will be closed.' }));
        client.socket.close();
      }
      return;
    }

    client.socket.send(JSON.stringify({ type: 'info', message: 'No further commands supported yet.' }));
  }

  private broadcastData(data: TelemetryData): void {
    const payload = JSON.stringify({ type: 'update', data });

    this.clients.forEach(client => {
      if (client.authenticated && client.socket.readyState === WebSocket.OPEN) {
        client.socket.send(payload);
      }
    });
  }
}