// telemetry-dashboard-data.ts

import _ from "lodash";
import { SessionInfo, SessionData } from "./session-info";

export interface TelemetryValues {
  SessionTime?: number;
  SessionTick?: number;
  SessionNum?: number;
  SessionState?: string;
  SessionUniqueID?: number;
  SessionFlags?: string[];
  SessionTimeRemain?: number;
  SessionLapsRemain?: number;
  SessionLapsRemainEx?: number;
  SessionTimeTotal?: number;
  SessionLapsTotal?: number;
  SessionJokerLapsRemain?: number;
  SessionOnJokerLap?: boolean;
  SessionTimeOfDay?: number;
  RadioTransmitCarIdx?: number;
  RadioTransmitRadioIdx?: number;
  RadioTransmitFrequencyIdx?: number;
  DisplayUnits?: number;
  DriverMarker?: boolean;
  PushToTalk?: boolean;
  PushToPass?: boolean;
  ManualBoost?: boolean;
  ManualNoBoost?: boolean;
  IsOnTrack?: boolean;
  IsReplayPlaying?: boolean;
  ReplayFrameNum?: number;
  ReplayFrameNumEnd?: number;
  IsDiskLoggingEnabled?: boolean;
  IsDiskLoggingActive?: boolean;
  FrameRate?: number;
  CpuUsageFG?: number;
  GpuUsage?: number;
  ChanAvgLatency?: number;
  ChanLatency?: number;
  ChanQuality?: number;
  ChanPartnerQuality?: number;
  CpuUsageBG?: number;
  ChanClockSkew?: number;
  MemPageFaultSec?: number;
  MemSoftPageFaultSec?: number;
  PlayerCarPosition?: number;
  PlayerCarClassPosition?: number;
  PlayerCarClass?: number;
  PlayerTrackSurface?: string;
  PlayerTrackSurfaceMaterial?: string;
  PlayerCarIdx?: number;
  PlayerCarTeamIncidentCount?: number;
  PlayerCarMyIncidentCount?: number;
  PlayerCarDriverIncidentCount?: number;
  PlayerCarWeightPenalty?: number;
  PlayerCarPowerAdjust?: number;
  PlayerCarDryTireSetLimit?: number;
  PlayerCarTowTime?: number;
  PlayerCarInPitStall?: boolean;
  PlayerCarPitSvStatus?: string;
  PlayerTireCompound?: number;
  PlayerFastRepairsUsed?: number;
  CarIdxLap?: number[];
  CarIdxLapCompleted?: number[];
  CarIdxLapDistPct?: number[];
  CarIdxTrackSurface?: string[];
  CarIdxTrackSurfaceMaterial?: string[];
  CarIdxOnPitRoad?: boolean[];
  CarIdxPosition?: number[];
  CarIdxClassPosition?: number[];
  CarIdxClass?: number[];
  CarIdxF2Time?: number[];
  CarIdxEstTime?: number[];
  CarIdxLastLapTime?: number[];
  CarIdxBestLapTime?: number[];
  CarIdxBestLapNum?: number[];
  CarIdxTireCompound?: number[];
  CarIdxQualTireCompound?: number[];
  CarIdxQualTireCompoundLocked?: boolean[];
  CarIdxFastRepairsUsed?: number[];
  CarIdxSessionFlags?: string[][];
  PaceMode?: number;
  CarIdxPaceLine?: number[];
  CarIdxPaceRow?: number[];
  CarIdxPaceFlags?: number[];
  OnPitRoad?: boolean;
  CarIdxSteer?: number[];
  CarIdxRPM?: number[];
  CarIdxGear?: number[];
  SteeringWheelAngle?: number;
  Throttle?: number;
  Brake?: number;
  Clutch?: number;
  Gear?: number;
  RPM?: number;
  PlayerCarSLFirstRPM?: number;
  PlayerCarSLShiftRPM?: number;
  PlayerCarSLLastRPM?: number;
  PlayerCarSLBlinkRPM?: number;
  Lap?: number;
  LapCompleted?: number;
  LapDist?: number;
  LapDistPct?: number;
  RaceLaps?: number;
  CarDistAhead?: number;
  CarDistBehind?: number;
  LapBestLap?: number;
  LapBestLapTime?: number;
  LapLastLapTime?: number;
  LapCurrentLapTime?: number;
  LapLasNLapSeq?: number;
  LapLastNLapTime?: number;
  LapBestNLapLap?: number;
  LapBestNLapTime?: number;
  LapDeltaToBestLap?: number;
  LapDeltaToBestLap_DD?: number;
  LapDeltaToBestLap_OK?: boolean;
  LapDeltaToOptimalLap?: number;
  LapDeltaToOptimalLap_DD?: number;
  LapDeltaToOptimalLap_OK?: boolean;
  LapDeltaToSessionBestLap?: number;
  LapDeltaToSessionBestLap_DD?: number;
  LapDeltaToSessionBestLap_OK?: boolean;
  LapDeltaToSessionOptimalLap?: number;
  LapDeltaToSessionOptimalLap_DD?: number;
  LapDeltaToSessionOptimalLap_OK?: boolean;
  LapDeltaToSessionLastlLap?: number;
  LapDeltaToSessionLastlLap_DD?: number;
  LapDeltaToSessionLastlLap_OK?: boolean;
  Speed?: number;
  Yaw?: number;
  YawNorth?: number;
  Pitch?: number;
  Roll?: number;
  EnterExitReset?: number;
  TrackTemp?: number;
  TrackTempCrew?: number;
  AirTemp?: number;
  TrackWetness?: number;
  Skies?: number;
  AirDensity?: number;
  AirPressure?: number;
  WindVel?: number;
  WindDir?: number;
  RelativeHumidity?: number;
  FogLevel?: number;
  Precipitation?: number;
  SolarAltitude?: number;
  SolarAzimuth?: number;
  WeatherDeclaredWet?: boolean;
  SteeringFFBEnabled?: boolean;
  DCLapStatus?: number;
  DCDriversSoFar?: number;
  OkToReloadTextures?: boolean;
  LoadNumTextures?: boolean;
  CarLeftRight?: number;
  PitsOpen?: boolean;
  VidCapEnabled?: boolean;
  VidCapActive?: boolean;
  PitRepairLeft?: number;
  PitOptRepairLeft?: number;
  PitstopActive?: boolean;
  FastRepairUsed?: number;
  FastRepairAvailable?: number;
  LFTiresUsed?: number;
  RFTiresUsed?: number;
  LRTiresUsed?: number;
  RRTiresUsed?: number;
  LeftTireSetsUsed?: number;
  RightTireSetsUsed?: number;
  FrontTireSetsUsed?: number;
  RearTireSetsUsed?: number;
  TireSetsUsed?: number;
  LFTiresAvailable?: number;
  RFTiresAvailable?: number;
  LRTiresAvailable?: number;
  RRTiresAvailable?: number;
  LeftTireSetsAvailable?: number;
  RightTireSetsAvailable?: number;
  FrontTireSetsAvailable?: number;
  RearTireSetsAvailable?: number;
  TireSetsAvailable?: number;
  CamCarIdx?: number;
  CamCameraNumber?: number;
  CamGroupNumber?: number;
  CamCameraState?: string[];
  IsOnTrackCar?: boolean;
  IsInGarage?: boolean;
  SteeringWheelAngleMax?: number;
  ShiftPowerPct?: number;
  ShiftGrindRPM?: number;
  ThrottleRaw?: number;
  BrakeRaw?: number;
  ClutchRaw?: number;
  HandbrakeRaw?: number;
  BrakeABSactive?: boolean;
  EngineWarnings?: any[]; // array de objetos ou strings (não detalhado no JSON)
  FuelLevelPct?: number;
  PitSvFlags?: any[]; // array não detalhado
  PitSvLFP?: number;
  PitSvRFP?: number;
  PitSvLRP?: number;
  PitSvRRP?: number;
  PitSvFuel?: number;
  PitSvTireCompound?: number;
  CarIdxP2P_Status?: boolean[];
  CarIdxP2P_Count?: number[];
  P2P_Status?: boolean;
  P2P_Count?: number;
  SteeringWheelPctTorque?: number;
  SteeringWheelPctTorqueSign?: number;
  SteeringWheelPctTorqueSignStops?: number;
  SteeringWheelPctIntensity?: number;
  SteeringWheelPctSmoothing?: number;
  SteeringWheelPctDamper?: number;
  SteeringWheelLimiter?: number;
  SteeringWheelMaxForceNm?: number;
  SteeringWheelPeakForceNm?: number;
  SteeringWheelUseLinear?: boolean;
  ShiftIndicatorPct?: number;
  ReplayPlaySpeed?: number;
  ReplayPlaySlowMotion?: boolean;
  ReplaySessionTime?: number;
  ReplaySessionNum?: number;
  TireLF_RumblePitch?: number;
  TireRF_RumblePitch?: number;
  TireLR_RumblePitch?: number;
  TireRR_RumblePitch?: number;
  IsGarageVisible?: boolean;
  SteeringWheelTorque_ST?: number[];
  SteeringWheelTorque?: number;
  VelocityZ_ST?: number[];
  VelocityY_ST?: number[];
  VelocityX_ST?: number[];
  VelocityZ?: number;
  VelocityY?: number;
  VelocityX?: number;
  YawRate_ST?: number[];
  PitchRate_ST?: number[];
  RollRate_ST?: number[];
  YawRate?: number;
  PitchRate?: number;
  RollRate?: number;
  VertAccel_ST?: number[];
  LatAccel_ST?: number[];
  LongAccel_ST?: number[];
  VertAccel?: number;
  LatAccel?: number;
  LongAccel?: number;
  dcStarter?: boolean;
  dcPitSpeedLimiterToggle?: boolean;
  dcHeadlightFlash?: boolean;
  dpRFTireChange?: number;
  dpLFTireChange?: number;
  dpRRTireChange?: number;
  dpLRTireChange?: number;
  dpFuelFill?: number;
  dpWindshieldTearoff?: number;
  dpFuelAddKg?: number;
  dpFastRepair?: number;
  dcAntiRollFront?: number;
  dcAntiRollRear?: number;
  dcBrakeBias?: number;
  dpLFTireColdPress?: number;
  dpRFTireColdPress?: number;
  dpLRTireColdPress?: number;
  dpRRTireColdPress?: number;
  dcDashPage?: number;
  dpFuelAutoFillEnabled?: number;
  dpFuelAutoFillActive?: number;
  FuelUsePerHour?: number;
  Voltage?: number;
  WaterTemp?: number;
  WaterLevel?: number;
  FuelPress?: number;
  OilTemp?: number;
  OilPress?: number;
  OilLevel?: number;
  ManifoldPress?: number;
  FuelLevel?: number;
  Engine0_RPM?: number;
  RFbrakeLinePress?: number;
  RFcoldPressure?: number;
  RFtempCL?: number;
  RFtempCM?: number;
  RFtempCR?: number;
  RFwearL?: number;
  RFwearM?: number;
  RFwearR?: number;
  LFbrakeLinePress?: number;
  LFcoldPressure?: number;
  LFtempCL?: number;
  LFtempCM?: number;
  LFtempCR?: number;
  LFwearL?: number;
  LFwearM?: number;
  LFwearR?: number;
  RRbrakeLinePress?: number;
  RRcoldPressure?: number;
  RRtempCL?: number;
  RRtempCM?: number;
  RRtempCR?: number;
  RRwearL?: number;
  RRwearM?: number;
  RRwearR?: number;
  LRbrakeLinePress?: number;
  LRcoldPressure?: number;
  LRtempCL?: number;
  LRtempCM?: number;
  LRtempCR?: number;
  LRwearL?: number;
  LRwearM?: number;
  LRwearR?: number;
  LRshockDefl?: number;
  LRshockDefl_ST?: number[];
  LRshockVel?: number;
  LRshockVel_ST?: number[];
  RRshockDefl?: number;
  RRshockDefl_ST?: number[];
  RRshockVel?: number;
  RRshockVel_ST?: number[];
  LFshockDefl?: number;
  LFshockDefl_ST?: number[];
  LFshockVel?: number;
  LFshockVel_ST?: number[];
  RFshockDefl?: number;
  RFshockDefl_ST?: number[];
  RFshockVel?: number;
  RFshockVel_ST?: number[];
}

export type TelemetryRawData = {
  timestamp?: string;
  values?: TelemetryValues;
};

/**
 * Classe principal que armazena telemetria rápida e dados de sessão completos.
 * Métodos para expor dados úteis para dashboard.
 */
export class TelemetryDashboardData {
  private _telemetryData: TelemetryRawData = {};
  private _sessionInfo: SessionInfo | null = null;

  /** Atualiza os dados de telemetria (frequente, a cada 100ms) */
  updateTelemetry(data: TelemetryRawData) {
    this._telemetryData = data;
  }

  /** Atualiza os dados da sessão (menos frequente, mais estável) */
  updateSessionInfo(sessionData: SessionData) {
    this._sessionInfo = new SessionInfo(sessionData);
  }

  /** Informações da pista */
  getTrackInfo() {
    return this._sessionInfo?.getTrackInfo() ?? null;
  }

  /** Resumo da sessão */
  getSessionSummary() {
    return this._sessionInfo?.getSessionSummary() ?? null;
  }

  /** Dados do piloto */
  getDriverDetails() {
    return this._sessionInfo?.getDriverDetails() ?? null;
  }

  /** Grupos de câmeras disponíveis */
  getCameraGroups() {
    return this._sessionInfo?.getCameraGroups() ?? [];
  }

  /** Setup do carro */
  getCarSetup() {
    return this._sessionInfo?.getCarSetup() ?? null;
  }

  /** Dados gerais da telemetria rapidamente atualizados */

  getCarStatus() {
    const v = this._telemetryData.values ?? {};
    return {
      speed: v.Speed ?? 0,
      rpm: v.RPM ?? 0,
      gear: v.Gear ?? 0,
      throttle: v.Throttle ?? 0,
      brake: v.Brake ?? 0,
      steering: v.SteeringWheelAngle ?? 0,
    };
  }

  getLapInfo() {
    const v = this._telemetryData.values ?? {};
    return {
      lap: v.Lap ?? 0,
      lapTime: v.LapCurrentLapTime ?? 0,
      bestLapTime: v.LapBestLapTime ?? 0,
      deltaToBest: v.LapDeltaToBestLap ?? 0,
      lapPercent: v.LapDistPct ?? 0,
    };
  }

  getTireAndBrakeData() {
    const v = this._telemetryData.values ?? {};

    const getAvg = (prefix: string, keys: string[]) => {
      const vals = keys
        .map((k) => (v as any)[`${prefix}${k}`])
        .filter((n): n is number => typeof n === "number");

      if (vals.length === 0) return null;
      return vals.reduce((a, b) => a + b, 0) / vals.length;
    };

    const tires = ["LF", "RF", "LR", "RR"] as const;

    const tireData = tires.map((tire) => ({
      tireTempC: getAvg(tire, ["tempCL", "tempCM", "tempCR"]),
      tirePressurePsi: (v as any)[`dp${tire}TireColdPress`] ?? null,
      tireWearPct: getAvg(tire, ["wearL", "wearM", "wearR"]),
      brakeTempC: null, // você pode implementar se tiver dados
    }));

    return {
      frontLeft: tireData[0],
      frontRight: tireData[1],
      rearLeft: tireData[2],
      rearRight: tireData[3],
    };
  }

  getRaceInfo() {
    const v = this._telemetryData.values ?? {};

    return {
      currentLap: v.Lap ?? 0,
      totalLaps: v.SessionLapsTotal ?? 0,
      currentLapTime: v.LapCurrentLapTime ?? 0,
      deltaLastLap: v.LapDeltaToSessionLastlLap ?? null,
      bestLapTime: v.LapBestLapTime ?? 0,
    };
  }

  getWeatherInfo(extra?: {
    hourlyForecast?: { hour: number; tempC: number; rainProb: number }[];
    weatherIcon?: string;
  }) {
    const v = this._telemetryData.values ?? {};
    const tempC = v.AirTemp ?? 0;
    const tempF = (tempC * 9) / 5 + 32;

    return {
      currentTempF: tempF,
      weatherIcon: extra?.weatherIcon,
      hourlyForecast: extra?.hourlyForecast?.map((f) => ({
        hour: f.hour,
        tempF: (f.tempC * 9) / 5 + 32,
        rainProb: f.rainProb,
      })),
    };
  }
}
