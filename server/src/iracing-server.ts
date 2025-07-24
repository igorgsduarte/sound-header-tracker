import irsdk from "node-irsdk-2023";
import { TelemetryDataStore } from "./telemetry-data-store";
import { SessionDataStore } from "./session-data-store";
import { SessionData, TelemetryData } from "./types";

console.log("waiting for iRacing...");

export class iRacingServer {
  private iracing: any;
  telemetry: TelemetryDataStore;
  session: SessionDataStore;

  constructor() {
    this.telemetry = new TelemetryDataStore();
    this.session = new SessionDataStore();
    this.iracing = irsdk.init({
      telemetryUpdateInterval: 1000,
      sessionInfoUpdateInterval: 1000,
    });
  }

  public start() {
    this.iracing.on("Connected", () => {
      this.iracing.once("Disconnected", function () {
        console.log("iRacing shut down.");
      });

      this.iracing.once("SessionInfo", (sessionInfo: SessionData) => {
        this.session.update(sessionInfo);
      });
    });

    this.iracing.on("Telemetry", (data: TelemetryData) => {
      this.telemetry.update(data);
    });
  }

  public stop() {}
}
