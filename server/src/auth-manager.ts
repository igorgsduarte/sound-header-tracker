import { PinCode, PinCodeSchema } from './types';

/**
 * AuthManager guarda o PIN único e valida tentativas de autenticação.
 */
export class AuthManager {
  private pinCode: PinCode;

  constructor(pinCode: string) {
    const parsed = PinCodeSchema.safeParse(pinCode);
    if (!parsed.success) {
      throw new Error(`Invalid PIN code format: ${pinCode}`);
    }
    this.pinCode = parsed.data;
  }

  /**
   * Verifica se o PIN fornecido é válido
   * @param pin Tentativa de PIN recebida
   * @returns true se PIN correto
   */
  public validatePin(pin: string): boolean {
    return pin === this.pinCode;
  }

  /**
   * Retorna o PIN (útil para debug ou exibir)
   */
  public getPin(): PinCode {
    return this.pinCode;
  }
}