// session-info.ts

export interface WeekendInfo {
  TrackName: string;
  TrackLength: string;
  TrackDisplayName: string;
  TrackNumTurns: number;
  TrackCity: string;
  TrackCountry: string;
  TrackSurfaceTemp: string;
  TrackAirTemp: string;
  // Pode adicionar outros campos se desejar
}

export interface SessionDetail {
  SessionNum: number;
  SessionLaps: string | number;
  SessionTime: string;
  SessionType: string;
  SessionName: string;
}

export interface SessionInfoData {
  CurrentSessionNum: number;
  Sessions: SessionDetail[];
}

export interface DriverInfoData {
  Drivers: {
    CarIdx: number;
    UserName: string;
    TeamName: string;
    CarNumber: string;
  }[];
  DriverCarIdx: number;
}

export interface Camera {
  CameraNum: number;
  CameraName: string;
}

export interface CameraGroup {
  GroupNum: number;
  GroupName: string;
  Cameras: Camera[];
  IsScenic?: boolean;
}

export interface SessionData {
  WeekendInfo: WeekendInfo;
  SessionInfo: SessionInfoData;
  DriverInfo: DriverInfoData;
  CameraInfo: {
    Groups: CameraGroup[];
  };
  CarSetup?: any; // pode adicionar tipagem detalhada se quiser
}

/**
 * Classe que encapsula os dados da sessão, pista, piloto e câmeras
 */
export class SessionInfo {
  private _data: SessionData;

  constructor(data: SessionData) {
    this._data = data;
  }

  getTrackInfo() {
    const w = this._data.WeekendInfo;
    return {
      name: w.TrackDisplayName,
      length: w.TrackLength,
      turns: w.TrackNumTurns,
      city: w.TrackCity,
      country: w.TrackCountry,
      surfaceTemp: w.TrackSurfaceTemp,
      airTemp: w.TrackAirTemp,
    };
  }

  getSessionSummary() {
    const s = this._data.SessionInfo;
    const currentSession = s.Sessions.find(session => session.SessionNum === s.CurrentSessionNum);
    return {
      currentSessionNum: s.CurrentSessionNum,
      totalSessions: s.Sessions.length,
      currentSessionType: currentSession?.SessionType ?? null,
      currentSessionTime: currentSession?.SessionTime ?? null,
      currentSessionName: currentSession?.SessionName ?? null,
    };
  }

  getDriverDetails() {
    const d = this._data.DriverInfo;
    const driver = d.Drivers.find(drv => drv.CarIdx === d.DriverCarIdx);
    return driver
      ? {
          name: driver.UserName,
          team: driver.TeamName,
          carNumber: driver.CarNumber,
        }
      : null;
  }

  getCameraGroups() {
    return this._data.CameraInfo.Groups.map(g => ({
      groupNum: g.GroupNum,
      groupName: g.GroupName,
      cameras: g.Cameras.map(c => ({ cameraNum: c.CameraNum, cameraName: c.CameraName })),
      isScenic: g.IsScenic ?? false,
    }));
  }

  getCarSetup() {
    return this._data.CarSetup ?? null;
  }
}