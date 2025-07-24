import { EventEmitter } from "events";
import _ from "lodash";
import type { TelemetryData } from "./types";

export class TelemetryDataStore extends EventEmitter {
  private data: TelemetryData = {};

  constructor() {
    super();
  }

  /**
   * Atualiza os valores do TelemetryData mesclando parcial recebido.
   * Atualiza timestamp automaticamente.
   * Emite evento 'change' se algum dos campos monitorados mudou.
   * @param newValues Parciais do objeto values para atualizar
   */
  public update(newValues: TelemetryData): void {
    this.data = newValues;

    this.emit("change", this.data);
  }

  /**
   * Retorna o estado atual completo.
   */
  public getData(): TelemetryData {
    return this.data;
  }
}
