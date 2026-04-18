## Objetivo da Interface
Proporcionar ao usuário controle total sobre o pipeline de áudio espacial, permitindo a calibração do head tracking (via UDP), a personalização da acústica individual (via SOFA e medidas antropométricas) e a otimização da latência para simulação competitiva (ex: iRacing).

## Pilares de Configuração

### Conectividade e Tracking (OpenTrack)
Esta seção gerencia a entrada de dados de movimento de 6 graus de liberdade (6DoF).
- **Porta UDP:** Entrada de texto para definir a porta de escuta (padrão: `4242`).
- **Monitor de Dados em Tempo Real:** Visualizadores numéricos (ou barras de progresso) para:
    - **Rotação (Graus):** Yaw, Pitch, Roll.
    - **Posição (cm):** X, Y, Z.
- **Botão "Centralizar Áudio":** Comando para definir a orientação atual do OpenTrack como o "zero" relativo, garantindo que o som esteja alinhado com os monitores fixos.
- **Indicador de Status:** LED virtual indicando se pacotes UDP estão sendo recebidos na taxa esperada (50-60 Hz).
### Áudio e Performance (PortAudio SDK)
Configurações críticas para manter a latência abaixo do limiar perceptível em games.
- **Seleção de Dispositivos:** Menus suspensos (ComboBox) para selecionar o driver de captura (Loopback 7.1) e o driver de saída (Fones de Ouvido).
- **Modo WASAPI Exclusive:** Alternador (Toggle) para ativar o acesso direto ao hardware, ignorando o mixer do Windows para menor latência.
- **Tamanho do Quadro (Frame Size):** Seletor de amostras (64, 128, 256, 512).
    - _Nota Técnica:_ 128 amostras a 44.1kHz resultam em uma latência de **2.9 ms**.
- **Prioridade "Pro Audio":** Opção para habilitar o MMCSS (Multimedia Class Scheduler Service) do Windows, garantindo prioridade de thread para o processo de áudio.
### Personalização Binaural (Motor BRT)
Ajustes para adequar a renderização à anatomia do usuário e aos recursos de hardware.
- **Gerenciador SOFA:** Botão para carregar arquivos no formato **AES69-2022 (SOFA)** contendo HRTFs personalizadas.
- **Configuração de ITD (Atraso Interaural):**
    - **Circunferência da Cabeça (cm):** Campo de entrada para cálculo matemático preciso do atraso de tempo entre as orelhas.
    - **Método de ITD:** Escolha entre "Sintetizado" (baseado no tamanho da cabeça) ou "Medido" (extraído do arquivo SOFA).
- **Modo de Qualidade:**
    - **Alta Qualidade:** Convolução HRTF completa usando o algoritmo UPOLS.
    - **Alta Performance:** Modo de baixo consumo de CPU que utiliza filtros IIR simples para simular ILDs (Diferenças de Nível Interaurais).
### Espacialização do Setup 7.1
Ajustes para alinhar os alto-falantes virtuais com a posição física dos monitores fixos.
- **Mapa da Cena Sonora:** Visualização 2D (vista de cima) onde o usuário pode visualizar (e possivelmente arrastar) as 8 fontes do som 7.1.
- **Atenuação de Campo Próximo (Near-field):** Opção para ativar correções para sons a menos de 2 metros, melhorando a percepção de profundidade dentro do cockpit.
- **Absorção de Ar:** Ativação de filtros passa-baixa para simular a perda de altas frequências em sons distantes (mais de 15m).

## Requisitos de Implementação (Qt/C++)
- **Arquitetura:** O uso de **Sinais e Slots** do Qt para comunicar as mudanças na UI com o motor de áudio em C++ de forma thread-safe.
- **Variáveis Atômicas:** As configurações de orientação (Yaw/Pitch/Roll) vindas do socket UDP devem ser armazenadas em variáveis atômicas para que o callback de áudio da BRT as acesse sem travar a interface.
- **Feedback Visual de Erro:** Implementar notificações de status para arquivos SOFA inválidos ou incompatibilidade de taxa de amostragem (Sample Rate Mismatch).

## Referências de Design Recomendadas
- **BeRTA GUI:** Modelo de interface projetado especificamente para controlar o renderizador BRT.
- **SPARTA 6DoFconv:** Referência para a visualização de coordenadas espaciais em 3D.