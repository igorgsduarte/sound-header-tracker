# Documentação Técnica de Engenharia: Projeto SHT (Sound Header Tracker)
**Domínio:** Processamento Digital de Sinais (DSP), Áudio Espacial, Sim Racing.

---

## 1. Contexto e Visão Geral
O SHT é um software de processamento binaural de alta performance projetado para usuários de fones de ouvido em cockpits de simulação (Sim Racing). O sistema deve capturar áudio multicanal do sistema, aplicar transformações baseadas na anatomia humana (HRTF) e na movimentação da cabeça do usuário (Head Tracking) e entregar uma saída estéreo binaural de latência ultra-baixa.

---

## 2. Diagnóstico de Problemas Atuais (Estado Crítico)
* **Feedback/Ghosting de Áudio:** Ocorrência de áudio duplicado nos fones de ouvido. Causa provável: Conflito entre a captura de loopback do Windows e o monitoramento direto, ou falta de exclusividade no endpoint de saída.
* **Efeito de Rotação Invertido/Inativo:** A engine não está aplicando a rotação do campo sonoro em relação ao movimento da cabeça.
* **Perda de Imersão Espacial:** Falta de profundidade nas fontes sonoras. As fontes 7.1 precisam ser tratadas como objetos espaciais a distâncias específicas (~60-70cm), permitindo paralaxe sonora (aproximação/afastamento) conforme o movimento do usuário.

---

## 3. Arquitetura de Solução Proposta

### 3.1 Pipeline de Áudio (PortAudio + WASAPI Exclusive)
O sistema deve operar como um "Audio Hijacker" de baixa latência:
* **Captura (Input):** Utilizar `WASAPI Loopback` para capturar o stream 7.1 (8 canais) ou 2.0 (Stereo) diretamente da saída de áudio do Windows.
* **Saída (Output):** Utilizar `PortAudio` configurado para **Modo Exclusivo WASAPI**. Isso ignora o mixer do Windows (Apo), reduzindo a latência para < 10ms e eliminando a duplicação de áudio.
* **Prioridade de Processo:** Implementar o serviço **MMCSS (Multimedia Class Scheduler Service)** com o perfil `"Pro Audio"`.

### 3.2 Engine de Espacialização (BRT Library + SOFA)
A inteligência de áudio 3D baseia-se na **BRT Library** (Binaural Rendering Tool):
* **Cena Sonora Fixa:** Configurar 8 fontes virtuais (`SourceModels`) em coordenadas fixas representando o setup 7.1 físico.
* **Ouvinte Dinâmico (Listener Model):** Diferente de engines básicas, aqui o ouvinte se move dentro da cena. Os dados de Yaw, Pitch e Roll devem rotacionar o `ListenerModel` da BRT.
* **Processamento HRTF:** Carregamento de arquivos **SOFA (AES69-2022)**. A engine deve usar convolução particionada (**UPOLS**) para evitar artefatos de fase durante movimentos rápidos.

### 3.3 Receptor de Tracking (OpenTrack via UDP)
* **Protocolo:** Escuta assíncrona de pacotes UDP (porta 4242).
* **Payload:** Parser binário de 48 bytes (6 valores `double`).
* **Sincronização:** Os dados de orientação devem ser armazenados em **variáveis atômicas** (`std::atomic<float>`) para garantir acesso thread-safe e lock-free pela callback de áudio em tempo real.

---

## 4. Estrutura de Implementação (Frentes de Trabalho)

### Módulo A: Camada de I/O e Driver Virtual
* Implementação de captura e saída via PortAudio.
* Gestão de buffers (Frame Size: 64 a 256 samples).
* Lógica para evitar loopback infinito (Audio Isolation).

### Módulo B: Middleware de Tracking e Matemática
* Listener UDP e parser de pacotes OpenTrack.
* Cálculo de offsets e centralização do áudio (Zeroing).
* Transformações geométricas via Eigen3.

### Módulo C: Engine DSP Binaural
* Integração com BRT Library.
* Gerenciamento de arquivos SOFA e interpolação de ITD (Interaural Time Difference).
* Modelagem de atenuação por distância (Near-field).

### Módulo D: Interface e Controle (Qt6/QML)
* Widget visual de radar espacial para posicionamento das fontes.
* Exposição de métricas de performance (DSP Load, Latência real).
* Configurações antropométricas (Circunferência da cabeça).

---

## 5. Referências e Dependências Obrigatórias
* **Audio I/O:** [PortAudio Documentation](http://portaudio.com/docs/v19-doxydoc/)
* **Low Latency:** [Microsoft IAudioClient (Exclusive Mode)](https://learn.microsoft.com/en-us/windows/win32/coreaudio/exclusive-mode-streams)
* **DSP Engine:** [BRT/3DTI Audio Toolkit Library](https://github.com/3dtune-in/3dti_AudioToolkit)
* **Tracking Protocol:** [OpenTrack UDP Wiki](https://github.com/opentrack/opentrack/wiki/UDP-protocol)
* **HRTF Format:** [SOFA Conventions (AES69)](https://www.sofaconventions.org/)
* **Matemática Linear:** [Eigen3 Geometry Module](https://eigen.tuxfamily.org/dox/group__Geometry__Module.html)

## 6. Documentações das telas e funcionaliades
* [[Tela de Configurações]] - Design
* [[Arquitetura Técnica para Processamento de Áudio 7.1 Binaural e Tracking]] - Audio engine
* [[Arquitetura de Software]] - Organização dos arquivos

---
**Nota para o Agente:** Ao processar esta documentação, priorize a estabilidade da thread de áudio e a precisão da latência. A coesão entre os dados do Módulo B e o processamento do Módulo C é crítica para o sucesso da imersão.