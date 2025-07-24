import { EventEmitter } from "events";
import _ from "lodash";
import type { SessionInfo, Session, SessionData } from "./types";

export class SessionDataStore extends EventEmitter {
  private data: SessionData = {};

  constructor() {
    super();
  }

  /**
   * Atualiza o objeto SessionInfo completamente.
   * Emite evento 'change' se houver alteração real.
   * @param newData objeto SessionInfo novo
   */
  public update(newData: SessionData): void {
    if (!_.isEqual(this.data, newData)) {
      this.data = _.cloneDeep(newData);
      this.emit("change", this.data);
    }
  }

  /**
   * Retorna o estado atual (clonado para evitar mutação externa)
   */
  public getData(): SessionData {
    return _.cloneDeep(this.data);
  }
}
