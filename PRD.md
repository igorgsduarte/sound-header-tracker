# PRD — Estado Atual do Projeto

> **Última atualização:** 2026-04-17

## 1. Visão geral

**Nome observado no código:** `SHT`  
**Nome do repositório:** `sound-header-tracker`  
**Versão do projeto:** `1.0.0` (CMakeLists.txt)  
**Tipo de produto:** aplicativo desktop nativo em C++20 para áudio espacial com rastreamento de cabeça em tempo real, com interface gráfica Qt6/QML  
**Domínio:** sim racing e escuta musical, com foco em uso em monitores triplos e fones de ouvido  
**Plataforma-alvo primária:** Windows (com core preparado para portabilidade futura)

O produto recebe áudio multicanal (7.1 no modo Games, estéreo no modo Music) de uma fonte de entrada, recebe orientação da cabeça via OpenTrack por UDP e renderiza uma saída binaural estéreo para headphones. O objetivo é manter as fontes sonoras ancoradas no espaço do mundo sem mover a câmera do jogo.

Em termos práticos, o sistema combina duas pipelines:

1. **Tracking:** OpenTrack envia dados de orientação por UDP.
2. **Áudio:** um stream PortAudio captura a entrada, converte para ambisonics de 1ª ordem, rotaciona o campo sonoro pela orientação atual e renderiza estéreo por HRTF.

O produto evoluiu de uma ferramenta CLI para um **aplicativo desktop completo** com interface gráfica, onboarding guiado, modos de operação formais, perfis de usuário, catálogo de presets e driver de áudio virtual.

---

## 2. Problema que o produto resolve

Em uma configuração com monitores triplos, o jogador pode virar a cabeça fisicamente sem alterar a câmera do simulador. Sem compensação espacial, o áudio continua preso ao referencial da cabeça, quebrando a sensação de posicionamento das fontes no espaço.

O produto corrige isso ao rotacionar o campo sonoro na direção oposta ao movimento da cabeça, simulando um comportamento próximo ao de VR:

- ao virar a cabeça para a esquerda, o campo sonoro gira para a direita;
- ao virar a cabeça para a direita, o campo sonoro gira para a esquerda;
- ao olhar para cima, o campo sonoro desce;
- ao olhar para baixo, o campo sonoro sobe.

---

## 3. Objetivo do produto

Entregar uma engine de baixa latência que:

- consuma áudio 7.1 em tempo real;
- consuma orientação da cabeça em tempo real;
- produza áudio binaural estéreo para fones;
- preserve o posicionamento percebido das fontes no espaço;
- funcione com baixo overhead dentro de uma callback de áudio em tempo real.

---

## 4. Usuários-alvo

**Usuário A — Sim racer:**

- jogador de sim racing com monitor triplo;
- OpenTrack configurado para rastreamento de cabeça;
- áudio do simulador roteado para um dispositivo virtual de entrada (driver SHTVirtualAudio);
- fones de ouvido como saída final;
- interesse em espacialização sem usar VR.

**Usuário B — Ouvinte de música:**

- usuário de fones de ouvido que deseja espacialização binaural;
- entrada estéreo convencional (2 canais);
- foco em conforto sonoro, comparação bypass e presets de escuta.

---

## 5. Escopo funcional atual

### 5.1 Implementado

**Core engine (DSP / áudio / tracking):**
- leitura de configuração em JSON;
- inicialização de PortAudio via `PortAudioContext` (ponto único de lifecycle);
- enumeração e seleção de dispositivos de áudio de saída;
- listener UDP para receber orientação em graus do OpenTrack;
- predição simples de movimento angular;
- codificação de 7.1 para ambisonics de 1ª ordem;
- rotação do campo ambisônico conforme a orientação do usuário;
- renderização binaural por HRTF;
- fallback para dataset HRTF sintético;
- suporte a WASAPI exclusive mode no Windows;

**Arquitetura de aplicação:**
- dois modos de operação formais: `Games` e `Music`;
- sistema de perfis (`AppProfile`) com roteamento de áudio e tracking por perfil;
- catálogo de presets (`PresetCatalog`) com parâmetros diferenciados por modo;
- `DependencyValidator` com checks por modo, severidades e mensagens de remediação;
- `RuntimeContract` com inventário de requisitos do runtime;
- `ModeCapabilities` declarando requisitos por modo (tracking, canais, virtual device, HRTF);
- `AppStateMachine` com estados `Splash → Validating → Dashboard/GuidedSetup/SafeMode`;
- `AppController` implementando `IAppServices`, centraliza todo acesso da GUI ao engine;
- `ProfileStore` para persistência e restauração de perfis;
- `DriverManager` para consulta do estado do driver virtual `SHTVirtualAudio.sys`;
- `GameOnboarding`, `GameModeReadiness`, `VirtualDeviceValidator` para onboarding de Games;
- `MusicModeValidator` e `MusicModePolicy` para validação específica de Music;
- auto-detecção de dispositivos virtuais SHT por nome;
- persistência da configuração de volta ao `config.json`.

**Interface gráfica — Qt6/QML (shell primário):**
- `QtQmlAppShell`: shell de produção em Qt6/QML;
- `AppBridge`: QObject bridge que expõe `AppController` como Q_PROPERTYs e Q_INVOKABLEs para QML;
- `MainWindow.qml`: janela principal frameless, dark, always-on-top com:
  - botão de ligar/desligar processamento;
  - modo Music/Game via `SegmentedControl`;
  - visualização radar (`VisualizationCanvas`) com `SpatialRadarViewModel`;
  - indicador de status do tracker (dot verde/amarelo/cinza);
  - botão de tracking toggle;
  - botão de settings (abre `ConfigWindow`);
  - botão de setup guide (abre `SetupWizard`);
- `ConfigWindow.qml`: painel deslizante de configurações com seleção de devices, sample rate, buffer size, tracker host/port, HRTF path com file browser, smoothing factor;
- `SetupWizard.qml`: wizard de 5 passos (Virtual Audio Device, OpenTrack, Simulator Routing, HRTF, Conclusão) com links externos e checklist;
- componentes reutilizáveis: `IconButton`, `CustomComboBox`, `CustomTextField`, `CustomSlider`, `SegmentedControl`, `VisualizationCanvas`.

**Interface gráfica — shells alternativos:**
- `ImGuiAppShell`: shell Dear ImGui (Win32 + OpenGL3 backend);
- `Win32AppShell`: shell Win32 nativo;
- `preferredGuiStack` no config seleciona qual shell ativar (default: `qt6-widgets`).

**Presenters (camada toolkit-agnóstica):**
- `DashboardPresenter`, `SplashPresenter`, `SetupWizardPresenter`, `SettingsPresenter`, `DevicePickerPresenter`, `MusicModePresenter`, `TrackingConfigPresenter`, `SessionPreflightPresenter`.

**Visualização espacial:**
- `SpatialRadarViewModel` com até 16 fontes sonoras (`kMaxRadarSources`), orientação da cabeça e estado do tracker;
- atualização a ~20 Hz pela UI via `QTimer`;
- toggle de enable/disable do radar.

**Empacotamento e driver:**
- regras de install via CPack / NSIS para Windows;
- driver de áudio virtual `SHTVirtualAudio.sys` incluso no instalador;
- `pnputil /add-driver` automático no install e `/delete-driver` no uninstall;
- dois endpoints virtuais: `SHT Virtual Input` (8ch 7.1) e `SHT Binaural Out` (2ch estéreo).

**Testes:**
- `orientation_tests`: cobertura de Orientation, rotações, ambisonics, binaural, convolução, HRTF sintético, lock-free queue, predição;
- `startup_tests`: cobertura de `AppStateMachine`, `SplashPresenter`, `SetupWizardPresenter`, `AppController` (processing toggle, config delta, profile loading), `SpatialRadarViewModel`.

### 5.2 Fora do escopo atual / não implementado de forma completa

- carregamento SOFA real: o método existe, mas cai em fallback sintético;
- pipeline FFT particionada: interface menciona FFT, mas implementação usa convolução no domínio do tempo;
- `output_channels` no JSON é ignorado no runtime (hardcoded 2 canais);
- `tracker_host` não restringe a interface de escuta (bind em `INADDR_ANY`);
- `DeviceManager::validateSelection()` declarado mas não chamado antes de abrir o stream;
- screens de ImGui (`src/ui/screens/`) estão compiladas mas o shell ImGui não é o default;
- telemetria de latência em tempo real na UI (estrutura existe, não exposta na janela principal);
- auto-detecção do processo em foco para trocar modo/preset;
- tray mode e start with OS;
- export/import de perfis;
- modo demo sem tracker;
- library de HRTF personalizadas com download na UI.

---

## 6. Arquitetura funcional atual

### 6.1 Camadas do sistema

```
┌───────────────────────────────────────────────────────────────────────┐
│  GUI / Shell Layer                                                    │
│  QtQmlAppShell + AppBridge ←→ MainWindow.qml / ConfigWindow.qml /    │
│  SetupWizard.qml + components                                         │
│  ImGuiAppShell (alternativo)  │  Win32AppShell (alternativo)          │
├───────────────────────────────────────────────────────────────────────┤
│  Presenter Layer (toolkit-agnóstico)                                  │
│  DashboardPresenter │ SplashPresenter │ SetupWizardPresenter          │
│  SettingsPresenter │ DevicePickerPresenter │ MusicModePresenter       │
│  TrackingConfigPresenter │ SessionPreflightPresenter                  │
├───────────────────────────────────────────────────────────────────────┤
│  Application Services (IAppServices → AppController)                 │
│  AppStateMachine │ ProfileStore │ PresetCatalog │ DependencyValidator │
│  DependencyValidator │ DriverManager │ ModeCapabilities              │
│  GameModeReadiness │ GameOnboarding │ MusicModeValidator              │
├───────────────────────────────────────────────────────────────────────┤
│  Pipeline Layer (IPipeline)                                           │
│  GameModePipeline (7.1 → binaural + tracking)                        │
│  MusicModePipeline (stereo → binaural, tracking opcional)            │
├───────────────────────────────────────────────────────────────────────┤
│  Core Engine (real-time callback, lock-free)                          │
│  AudioEngine │ Ambisonics │ BinauralRenderer │ DeviceManager          │
│  OpenTrackUDP │ HRTFLoader │ SpatialMath │ Convolution                │
└───────────────────────────────────────────────────────────────────────┘
```

### 6.2 Módulos principais

| Módulo | Responsabilidade atual |
|---|---|
| `src/main.cpp` | bootstrap, carga de config, inicialização de Qt6, registro de AppBridge, loop de eventos Qt |
| `src/app/Bootstrap.{h,cpp}` | `runBootstrap()` — sequência de inicialização desacoplada do shell |
| `src/app/Config.{h,cpp}` | `AppConfig`, `EngineConfig`, `AppPreferences`, `ProfileConfig`; carga/migração JSON |
| `src/app/AppServices.h` | interface `IAppServices` consumida pela GUI |
| `src/app/RuntimeContract.{h,cpp}` | inventário declarativo dos requisitos do runtime |
| `src/app/DependencyValidator.{h,cpp}` | checks de startup por modo, retorna `ValidationReport` |
| `src/app/ModeCapabilities.{h,cpp}` | `ModeRequirements` por `OperatingMode` |
| `src/app/ProfileStore.{h,cpp}` | carrega/salva/lista `AppProfile` do `AppConfig` |
| `src/app/PresetCatalog.{h,cpp}` | catálogo de presets por modo e por jogo |
| `src/app/DriverManager.{h,cpp}` | consulta instalação do `SHTVirtualAudio.sys` |
| `src/app/GameModeReadiness.{h,cpp}` | readiness checks específicos de Games mode |
| `src/app/GameOnboarding.{h,cpp}` | guias de onboarding para jogos específicos |
| `src/app/VirtualDeviceValidator.{h,cpp}` | valida device virtual de captura |
| `src/app/MusicModeValidator.{h,cpp}` | validação de pré-condições do modo Music |
| `src/ui/AppStateMachine.{h,cpp}` | máquina de estados `Splash→Validating→Dashboard/GuidedSetup/SafeMode` |
| `src/ui/AppController.{h,cpp}` | implementa `IAppServices`; dono do `PortAudioContext`, `DeviceManager` e `IPipeline` ativo |
| `src/ui/AppBridge.{h,cpp}` | QObject Qt6 que expõe `AppController` ao QML via Q_PROPERTYs e Q_INVOKABLEs |
| `src/ui/QtQmlAppShell.{h,cpp}` | shell de produção Qt6/QML |
| `src/ui/ImGuiAppShell.{h,cpp}` | shell alternativo Dear ImGui |
| `src/ui/Win32AppShell.{h,cpp}` | shell alternativo Win32 nativo |
| `src/ui/SpatialRadarViewModel.h` | view model para radar espacial (~20 Hz, até 16 fontes) |
| `src/ui/qml/MainWindow.qml` | janela principal: power, mode, radar, tracking toggle, settings, setup |
| `src/ui/qml/ConfigWindow.qml` | painel de configurações deslizante |
| `src/ui/qml/SetupWizard.qml` | wizard de 5 passos de onboarding |
| `src/pipeline/IPipeline.h` | interface para pipelines de áudio |
| `src/pipeline/GameModePipeline.{h,cpp}` | pipeline 7.1 → ambisonics → HRTF binaural com tracking |
| `src/pipeline/MusicModePipeline.{h,cpp}` | pipeline estéreo → binaural com tracking opcional |
| `src/tracking/OpenTrackUDP.{h,cpp}` | listener UDP em thread dedicada, atomic lock-free |
| `src/audio/AudioEngine.{h,cpp}` | stream PortAudio + callback RT |
| `src/audio/Ambisonics.{h,cpp}` | 7.1 → B-format FOA + rotação |
| `src/audio/BinauralRenderer.{h,cpp}` | B-format → estéreo via HRTF |
| `src/audio/DeviceManager.{h,cpp}` | enumeração, validação e seleção de devices |
| `src/audio/PortAudioContext.{h,cpp}` | ponto único de `Pa_Initialize` / `Pa_Terminate` |
| `src/dsp/SpatialMath.{h,cpp}` | matrizes de rotação Eigen |
| `src/dsp/Convolution.{h,cpp}` | convolução por IR com estado de overlap |
| `src/hrtf/HRTFLoader.{h,cpp}` | carrega HRTF CIPIC, tenta SOFA, fallback sintético |
| `src/util/Orientation.h` | struct `Orientation` com yaw/pitch/roll em graus |
| `src/util/LockFreeQueue.h` | SPSC ring buffer |
| `src/util/Timer.h` | timer de alta resolução para latência |

### 6.3 Fluxo macro

```text
[OpenTrack UDP thread]
  UDP "yaw,pitch,roll" → OpenTrackUDP → std::atomic<Orientation> (lock-free)

[PortAudio RT callback]
  input (7.1 ou estéreo) → IPipeline (GameMode ou MusicMode)
    → AudioEngine → Ambisonics (encode + rotate) → BinauralRenderer (HRTF)
    → estéreo interleavado → PortAudio output → headphones

[Qt UI thread @ ~20 Hz]
  AppBridge timer → AppController::spatialRadarSnapshot()
    → SpatialRadarViewModel → QML VisualizationCanvas
```

### 6.4 Máquina de estados da aplicação

```text
Splash
  ──[ValidationStarted]──→ Validating
                              ──[ValidationPassed]──→ Dashboard
                              ──[ValidationFailed]──→ GuidedSetup
                                                          ──[SetupCompleted]──→ Validating
                                                          ──[SetupCancelled]──→ SafeMode
  ──[ForceSafeMode]──→ SafeMode
  ──[Reset]────────→ Splash (qualquer estado)
```

---

## 7. Fluxo de dados detalhado

### 7.1 Fluxo de inicialização da aplicação

1. `main.cpp` carrega config via `loadAppConfig()` (migra layout legado se necessário).
2. `AppBridge` é instanciado com config + configPath e registrado como context property `"appBridge"` no QML engine.
3. `AppController::initialise()` inicializa `PortAudioContext` e enumera devices.
4. `AppController::loadStartupProfile()` carrega o perfil ativo do `ProfileStore`; se inválido, instala safe profile → `ForceSafeMode`.
5. `AppStateMachine` começa em `Splash`; ao disparar `ValidationStarted`, executa `DependencyValidator::validateStartup()` com o modo do perfil ativo.
6. Se não houver issues bloqueantes → `ValidationPassed` → `Dashboard`.
7. Se houver issues → `ValidationFailed` → `GuidedSetup` (SetupWizard abre automaticamente).
8. `MainWindow.qml` abre `SetupWizard` automaticamente se `bridge.configValid === false`.

### 7.2 Fluxo de configuração

1. Config JSON `config/config.json` com schema v2.
2. Layout legado (campos planos) é detectado e migrado em memória na carga.
3. Parâmetros alimentam `EngineConfig`, `AppPreferences` e `[]ProfileConfig`.
4. `AppController::applyConfigDelta()` aplica alterações do wizard sem persistir.
5. `AppController::persistConfig()` salva de volta ao arquivo JSON.
6. `AppBridge::saveConfig()` chama `persistConfig()` quando o usuário pressiona Save.

### 7.3 Fluxo de tracking

```text
OpenTrack
  → pacote UDP binário (formato OpenTrack — 6 doubles: x,y,z,yaw,pitch,roll)
  → OpenTrackUDP::listenerLoop recebe pacote
  → parse dos valores em graus
  → grava yaw/pitch/roll em estado atômico com generation counter
  → AudioEngine::onAudio lê snapshot consistente (lock-free, memory_order_acquire)
  → orientação aplicada diretamente na rotação ambisônica
```

**Observações do comportamento atual:**

- o listener faz bind em `INADDR_ANY`; o parâmetro `tracker_host` não influencia o bind;
- o protocolo aceito é o protocolo binário do OpenTrack (UDP over network);
- se não houver pacote válido, a última orientação conhecida é mantida;
- se o listener não iniciar, o áudio continua com orientação neutra;
- `AppBridge` expõe `trackerReceivingData` para o QML, atualizado a ~20 Hz.

### 7.4 Fluxo de áudio

```text
PortAudio callback (GameMode)
  → recebe bloco float interleavado 7.1 (8 canais)
  → consulta orientação atual
  → Ambisonics::process
       → zera buffer WXYZ
       → aplica ganhos fixos por caixa 7.1
       → soma contribuição de cada canal ao B-format
       → aplica matriz de rotação ambisônica (Eigen)
  → BinauralRenderer::process
       → decodifica WXYZ para 8 caixas virtuais
       → convolui cada caixa com IR esquerda/direita
       → soma as contribuições
       → normaliza pelo número de caixas virtuais
  → escreve saída estéreo interleavada

PortAudio callback (MusicMode)
  → recebe bloco float interleavado estéreo (2 canais)
  → aplica widthFactor e processingIntensity do preset ativo
  → BinauralRenderer::process (com tracking opcional)
  → escreve saída estéreo interleavada
```

### 7.5 Fluxo de HRTF

1. Se `hrtf_path` estiver preenchido:
   - tenta carregar CIPIC em `hrtf_data.csv`;
   - se falhar, tenta `loadSOFA` (stub — sempre falha);
   - se SOFA falhar, usa dataset sintético.
2. Se `hrtf_path` estiver vazio:
   - usa dataset sintético imediatamente.
3. O `BinauralRenderer` prepara convoluções para cada uma das 8 caixas virtuais.
4. `AppBridge::hrtfUsingFallback` indica ao QML quando o fallback sintético está ativo.

### 7.6 Fluxo do radar espacial

```text
QTimer @ 20 Hz (UI thread)
  → AppBridge::onRadarTick()
  → AppController::spatialRadarSnapshot()
  → IPipeline::spatialSnapshot()
  → SpatialRadarViewModel { headOrientation, sources[], enabled, hasValidTracker }
  → AppBridge::radarUpdated(sources, yaw, pitch) signal
  → QML VisualizationCanvas recebe e redesenha
```

---

## 8. Jornada operacional atual

### 8.1 Primeira execução

1. App abre com `MainWindow.qml` (frameless, dark, always-on-top).
2. Se nenhum dispositivo estiver configurado (`configValid = false`), `SetupWizard` abre automaticamente com 5 passos guiados:
   - Passo 1: Virtual Audio Device (VB-Audio Hi-Fi Cable ou Voicemeeter);
   - Passo 2: Configure OpenTrack (UDP over network → 127.0.0.1:4242);
   - Passo 3: Route Simulator Audio;
   - Passo 4: HRTF Configuration (SOFA file opcional);
   - Passo 5: Checklist de conclusão.
3. Usuário seleciona dispositivos em `ConfigWindow` (⚙) e salva.
4. App executa `DependencyValidator` — se ok, pipeline fica pronta para iniciar.

### 8.2 Operação contínua

1. Usuário pressiona ⏻ para iniciar processamento (`toggleProcessing()`).
2. `AppController::enableProcessing()` bloqueia se nenhum dispositivo estiver configurado.
3. Quando processamento está ativo (botão ⏻ roxo):
   - callback de áudio processa em tempo real;
   - radar atualiza a 20 Hz;
   - dot do tracker fica verde se dados UDP chegam, amarelo se esperando, cinza se pipeline parado.
4. Usuário pode alternar modo Music/Game via `SegmentedControl` no footer.
5. Usuário pode ativar/desativar tracking via botão ⊕ (UI-level toggle, não reinicia pipeline).
6. Configurações editáveis em tempo real via `ConfigWindow` — salvas ao clicar Save.

### 8.3 Encerramento

1. Usuário fecha a janela → `Qt.quit()`.
2. Destrutor de `AppBridge` para e destrói `AppController`.
3. `AppController` para a pipeline, fecha PortAudio, encerra tracker UDP.

### 8.4 Modo seguro (SafeMode)

- Acionado por `ForceSafeMode` (falha de perfil, erro irrecuperável).
- App instala safe profile mínimo e continua parcialmente operacional.
- Usuário pode fazer retry após corrigir o ambiente.

---

## 9. Regras de negócio e regras operacionais atuais

### 9.1 Entrada e saída

1. **No modo Games, a entrada esperada é áudio float multicanal 7.1 (8 canais).**
2. **No modo Music, a entrada esperada é áudio estéreo (2 canais).**
3. **A saída final é sempre estéreo binaural (2 canais) em ambos os modos.**
4. **O stream de saída usa 2 canais independentemente do conteúdo de `output_channels` no JSON.**
5. **O mapeamento de canais 7.1 é fixo:** FL, FR, C, LFE, RL, RR, SL, SR.
6. **No modo Music, `processingIntensity = 0.0` configura bypass total (pass-through).**

### 9.2 Modos de operação

1. **`OperatingMode::Games`** — tracking obrigatório, entrada 8ch, virtual device recomendado.
2. **`OperatingMode::Music`** — tracking opcional, entrada estéreo, virtual device não exigido.
3. **O modo ativo é persistido no perfil ativo do usuário.**
4. **A troca de modo via UI não reinicia o pipeline imediatamente; o usuário deve parar e reiniciar o processamento.**

### 9.3 Tracking

1. **O protocolo de tracking aceito é o protocolo binário UDP do OpenTrack (6 doubles).**
2. **A orientação mais recente substitui a anterior; não existe fila de histórico.**
3. **A extrapolação existe somente após haver uma amostra anterior válida.**
4. **Se o tracking falhar na inicialização, a engine continua operando com orientação neutra.**
5. **O toggle de tracking na UI é UI-level: não encerra o listener UDP.**
6. **`smoothingFactor` (0.0–1.0) controla suavização IIR aplicada à orientação bruta.**

### 9.4 Perfis e presets

1. **O perfil ativo é carregado na inicialização a partir de `profiles.active_profile_id`.**
2. **Se o perfil ativo for inválido, um safe profile mínimo é instalado e o app entra em SafeMode.**
3. **`applyConfigDelta()` atualiza o perfil em memória sem persistir ao disco.**
4. **`persistConfig()` serializa a config atual de volta ao JSON em disco.**
5. **Presets têm parâmetros distintos por modo (`widthFactor`, `processingIntensity`, `smoothingFactor`, `sensitivityScale`, `rearElevationDeg`).**
6. **Presets de Games incluem `targetGame` (ex.: `iracing`, `acc`) para onboarding específico.**

### 9.5 HRTF

1. **Se não houver HRTF externa disponível, o sistema não falha; usa um dataset sintético.**
2. **SOFA não é suportado de fato na build atual; qualquer tentativa cai em fallback sintético.**
3. **`hrtfUsingFallback` é exposto ao QML com indicação visual amarela na UI.**
4. **As IRs são preparadas por caixa virtual antes da execução em tempo real.**

### 9.6 Tempo real

1. **A callback de áudio é proibida de alocar heap, travar mutex ou fazer I/O bloqueante.**
2. **Buffers críticos são pré-alocados dentro de `AudioEngine`.**
3. **O bloco máximo suportado por buffers internos é 512 amostras.**
4. **Não há validação explícita impedindo `buffer_size > 512`; é uma restrição implícita.**
5. **O radar snapshot (`IPipeline::spatialSnapshot()`) é lock-free e seguro de chamar da UI thread.**

### 9.7 Validação de dependências

1. **`DependencyValidator` executa checks distintos por modo.**
2. **Issues do tipo `Error` ou `Failed` são bloqueantes e impedem o Dashboard.**
3. **Issues do tipo `Warning` / `Info` não bloqueiam mas são exibidas.**
4. **Checks incluem:** dispositivos de entrada/saída configurados, canais de entrada suficientes, tracker disponível (Games), virtual device disponível (Games, recomendado).

### 9.8 Fallbacks e tolerância a falha

1. **Arquivo de configuração ausente não impede execução.**
2. **Erro de parse do JSON não impede execução.**
3. **Falha ao carregar CIPIC ou SOFA não impede execução.**
4. **Falha ao abrir ou iniciar o stream de áudio impede `enableProcessing()` (retorna `false`).**
5. **`enableProcessing()` retorna `false` se nenhum dispositivo de entrada/saída estiver configurado.**

### 9.9 Modelo espacial

1. **O canal W ambisônico não é alterado pela rotação.**
2. **Os canais X, Y e Z são rotacionados pela orientação do listener via Eigen.**
3. **A renderização binaural usa 8 caixas virtuais em posições fixas de cubo.**
4. **O resultado final é normalizado pelo número de caixas virtuais.**

---

## 10. Configuração atual

Arquivo: `config/config.json`, schema version `2`.

```json
{
  "schema_version": 2,
  "engine": {
    "audio": {
      "sample_rate": 48000,
      "buffer_size": 64,
      "input_device": -1,
      "output_device": -1,
      "input_channels": 1,
      "output_channels": 2,
      "exclusive_output": false,
      "smoothing_factor": 0.5
    },
    "tracking": { "host": "127.0.0.1", "port": 4242 },
    "hrtf": { "path": "" }
  },
  "app": {
    "debug_logging": false,
    "windows": { "preferred_gui_stack": "qt6-widgets" }
  },
  "profiles": {
    "active_profile_id": "default-music",
    "items": [
      { "id": "default-music",  "name": "Default Music", "mode": "music", "tracking_enabled": false },
      { "id": "default-games",  "name": "Default Games", "mode": "games", "tracking_enabled": true  }
    ]
  }
}
```

| Chave | Valor default | Uso atual |
|---|---:|---|
| `engine.audio.sample_rate` | `48000` | taxa de amostragem do stream |
| `engine.audio.buffer_size` | `64` | frames por callback (máx. 512) |
| `engine.audio.input_device` | `-1` | índice PortAudio; `-1` usa default |
| `engine.audio.output_device` | `-1` | índice PortAudio; `-1` usa default |
| `engine.audio.input_channels` | `1` | canais de entrada; Games usa 8, Music usa 2 |
| `engine.audio.output_channels` | `2` | presente no JSON, **ignorado** no runtime |
| `engine.audio.exclusive_output` | `false` | WASAPI exclusive mode no Windows |
| `engine.audio.smoothing_factor` | `0.5` | suavização IIR da orientação (0–1) |
| `engine.tracking.host` | `127.0.0.1` | logado; **não** restringe o bind do socket |
| `engine.tracking.port` | `4242` | porta UDP do listener |
| `engine.hrtf.path` | `""` | caminho para CIPIC/SOFA; vazio = sintético |
| `app.debug_logging` | `false` | logs de diagnóstico |
| `app.windows.preferred_gui_stack` | `qt6-widgets` | seleciona o shell de UI |
| `profiles.active_profile_id` | `default-music` | ID do perfil carregado na abertura |
| `profiles.items[].mode` | `music`/`games` | modo de operação do perfil |
| `profiles.items[].tracking_enabled` | `true`/`false` | tracking ativo por perfil |

---

## 11. Requisitos funcionais atuais do sistema

### RF-01 — Carga de configuração

O sistema deve aceitar um arquivo JSON com schema v2, migrar layouts legados automaticamente e operar com defaults quando o arquivo não existir.

### RF-02 — Captura de orientação

O sistema deve aceitar orientação da cabeça por UDP no protocolo binário do OpenTrack (6 doubles).

### RF-03 — Predição e suavização de orientação

O sistema deve aplicar suavização IIR configurável e estimar orientação futura para compensar latência da pipeline.

### RF-04 — Modo Games: conversão espacial 7.1

O sistema deve transformar entrada 7.1 em ambisonics de 1ª ordem, rotacionar pelo yaw/pitch/roll do usuário e renderizar binaural estéreo.

### RF-05 — Modo Music: renderização binaural estéreo

O sistema deve processar entrada estéreo com HRTF e tracking opcional, com parâmetros de widthFactor e processingIntensity.

### RF-06 — Continuidade operacional

O sistema deve continuar operando sem tracking ativo e sem HRTF externo, desde que os dispositivos de áudio estejam configurados.

### RF-07 — Validação de pré-condições por modo

O sistema deve checar pré-condições antes de ativar o processamento, reportando issues bloqueantes e não-bloqueantes com mensagens de remediação.

### RF-08 — Máquina de estados de abertura

O sistema deve seguir o fluxo `Splash → Validating → Dashboard/GuidedSetup/SafeMode` e expor o estado atual à interface.

### RF-09 — Perfis persistentes

O sistema deve manter perfis com configurações de roteamento, tracking e modo, carregando o último perfil válido na abertura e recuperando safe profile quando necessário.

### RF-10 — Catálogo de presets

O sistema deve expor presets por modo com parâmetros de renderização, incluindo presets por jogo para Games mode.

### RF-11 — Interface gráfica Qt6/QML

O sistema deve apresentar janela frameless, dark, com radar espacial em tempo real, controles de processamento, settings e wizard de setup.

### RF-12 — Wizard de onboarding

O sistema deve guiar o usuário em 5 passos pelo setup de virtual audio, OpenTrack, roteamento do simulador, HRTF e checklist de conclusão.

### RF-13 — Visualização espacial

O sistema deve atualizar um radar 2D com orientação da cabeça e fontes sonoras a ~20 Hz na interface.

### RF-14 — Driver de áudio virtual

O sistema deve integrar o instalador do `SHTVirtualAudio.sys` no pacote Windows, expondo dois endpoints (`SHT Virtual Input` 8ch e `SHT Binaural Out` 2ch).

---

## 12. Requisitos não funcionais observados

### RNF-01 — Baixa latência

Meta total: **2–5 ms**, apoiada em:

- buffers de 64 samples;
- callback lock-free (sem mutex, sem heap allocation);
- buffers pré-alocados;
- leitura direta de orientação por atomic;
- predição de movimento.

### RNF-02 — Segurança de tempo real

A callback de áudio (`AudioEngine::onAudio`) deve evitar:

- alocação heap;
- mutex;
- chamadas bloqueantes.

### RNF-03 — Portabilidade do core

O core engine é estruturado para Linux/macOS/Windows via CMake. O shell Qt6/QML e o empacotamento são primariamente Windows, mas o código-fonte não impede build em outras plataformas.

### RNF-04 — Build nativa C++20

Dependências obrigatórias: C++20, Eigen3, PortAudio, nlohmann/json, Qt6. FFTW3 opcional.

### RNF-05 — Interface responsiva

O radar espacial atualiza a ~20 Hz sem bloquear a callback de áudio (snapshot lock-free).

### RNF-06 — Empacotamento Windows

O instalador NSIS deve incluir executável, config, recursos Qt6 e instalar automaticamente o driver `SHTVirtualAudio.sys`.

---

## 13. Restrições técnicas importantes

1. O modo Games é orientado a **entrada 7.1 fixa** (8 canais); não há negociação dinâmica de layout.
2. O modo Music é orientado a **entrada estéreo fixa** (2 canais).
3. O projeto é orientado a **saída estéreo fixa** (2 canais binaural).
4. O tamanho máximo de bloco processado pelos buffers estáticos é **512 samples**.
5. A convolução usa estado de overlap com limite conservador em stack.
6. O carregamento de HRTF externa depende de formato CIPIC simplificado em CSV.
7. O caminho SOFA não representa uma integração funcional completa (sempre cai em fallback).
8. O shell Qt6/QML exige Qt6 com componentes `Core`, `Gui`, `Quick`, `Qml`, `QuickControls2`.
9. Dear ImGui está embutido em `extern/imgui` e `extern/implot` (não via package manager).
10. O driver `SHTVirtualAudio.sys` é distribuído via NSIS; não há instalação automática fora do instalador.
11. LTO (Link-Time Optimization) é ativado automaticamente em Release builds quando suportado.

---

## 14. Qualidade, testes e cobertura atual

### `tests/orientation_tests.cpp`

Cobre:

- aritmética de `Orientation` (degrees);
- `degreesToRadians()`;
- ortogonalidade de matriz de rotação;
- preservação do canal W na rotação ambisônica;
- fila lock-free SPSC;
- predição básica de movimento;
- convolução com impulso unitário;
- conversão cartesiana para esférica;
- carga do HRTF sintético;
- processamento ambisônico end-to-end;
- renderização binaural end-to-end.

### `tests/startup_tests.cpp`

Cobre:

- transições da `AppStateMachine` (`Splash → Validating → GuidedSetup → Validating → Dashboard`);
- `SplashPresenter::runValidation()` — cacheia `ValidationReport` e aciona transição correta;
- `SetupWizardPresenter::finish()` — re-entra em validação;
- `AppController::enableProcessing()` bloqueado sem dispositivos configurados;
- `AppController::applyConfigDelta()` — atualiza perfil ativo em memória;
- `SpatialRadarViewModel`: enabled by default, toggle, snapshot disabled retorna vazio, snapshot enabled sem pipeline, addSource até limit.

### Gaps de cobertura

Sem testes de integração para:

- stream PortAudio real;
- tracking UDP em ambiente real;
- compatibilidade de dispositivos;
- comportamento ponta a ponta com simulador;
- migração de config legada;
- persistência de perfil em disco;
- driver SHTVirtualAudio instalado/ausente.

---

## 15. Lacunas e inconsistências do estado atual

Esta seção reflete o produto real, não o produto idealizado.

### 15.1 `tracker_host` não restringe origem

O campo existe na configuração e é impresso no log, mas o socket faz bind em `INADDR_ANY`. O host configurado não é usado para filtrar ou selecionar a interface de escuta.

### 15.2 `output_channels` é decorativo

O JSON contém `output_channels`, porém `AudioEngine::open()` força a saída para 2 canais.

### 15.3 `DeviceManager::validateSelection()` não está no fluxo principal

O sistema seleciona dispositivos, mas não chama `validateSelection()` antes de abrir o stream para confirmar suporte ao número de canais.

### 15.4 SOFA é stub

`HRTFLoader::loadSOFA()` existe mas sempre resulta em fallback sintético.

### 15.5 Convolução diverge da interface documentada

O header descreve **overlap-add partitioned FFT convolution**, mas a implementação atual usa **convolução time-domain** com estado de overlap. Com FFTW3 disponível, a define `SHT_HAS_FFTW` é setada, mas a integração com o path FFT não está finalizada.

### 15.6 Interpolação HRTF simplificada

O loader menciona interpolação bilinear entre quatro medições, mas o algoritmo atual usa os dois vizinhos mais próximos.

### 15.7 Screens do ImGui compiladas mas não exercitadas

Os arquivos em `src/ui/screens/` (`SplashScreen`, `DashboardScreen`, `AdvancedSettingsScreen`, `DiagnosticsScreen`, `SetupWizardScreen`, `SafeModeScreen`, `NavigationBar`) são compilados em `sht_lib`, mas o shell ImGui não é o default e essas telas não têm cobertura de testes.

### 15.8 Radar sem dados reais de pipeline

`SpatialRadarViewModel` está integrado ao `AppBridge` e ao QML, mas `GameModePipeline` e `MusicModePipeline` retornam snapshots sem fontes sonoras reais — as posições das caixas virtuais não são ainda propagadas para o radar.

### 15.9 Troca de modo não reinicia a pipeline

A troca de modo Music/Game via `SegmentedControl` atualiza apenas a propriedade `activeMode` do bridge; não para e reconstrói a pipeline com o novo `OperatingMode`. O usuário precisa parar e reiniciar manualmente o processamento.

---

## 16. Dependências externas e ambiente operacional

### 16.1 Dependências de build obrigatórias

- **C++20** (MSVC, GCC, Clang)
- **Eigen3** — matrizes de rotação
- **PortAudio** — I/O de áudio multiplataforma
- **nlohmann/json** (≥3.2) — parse de configuração
- **Qt6** (Core, Gui, Quick, Qml, QuickControls2) — shell de produção

### 16.2 Dependências de build opcionais

- **FFTW3** — convolução FFT de alta performance (fallback: time-domain)
- **libsndfile** — I/O de arquivos de áudio (testes)
- **libmysofa** — carregamento de SOFA (stub — não implementado de fato)

### 16.3 Dependências embutidas (vendor)

- **Dear ImGui** (`extern/imgui`) — shell alternativo Win32+OpenGL3
- **ImPlot** (`extern/implot`) — gráficos para o shell ImGui

### 16.4 Dependências operacionais em runtime

- **OpenTrack** emitindo UDP (protocolo binário OpenTrack over network)
- **Simulador ou fonte de áudio** enviando para device virtual
- **Virtual audio device**: VB-Audio Hi-Fi Cable, Voicemeeter, ou `SHTVirtualAudio.sys`
- **Fones de ouvido** ou saída estéreo física

### 16.5 Empacotamento Windows

- **NSIS** para geração do instalador `.exe`
- **SHTVirtualAudio.sys** driver instalado via `pnputil`
- Build via `cmake --build out\build\x64-Debug --config Debug --parallel` (VsDevCmd.bat)

---

## 17. Critérios de sucesso do produto atual

O produto, no estado atual, pode ser considerado funcional quando:

1. a aplicação inicializa com interface Qt6/QML visível;
2. o wizard de setup guia o usuário até a configuração de devices;
3. o `DependencyValidator` conclui sem issues bloqueantes;
4. o stream de áudio abre com entrada multicanal e saída estéreo;
5. o botão ⏻ ativa o processamento e o radar começa a atualizar;
6. a orientação de cabeça recebida do OpenTrack gira o campo sonoro em tempo real;
7. a saída binaural responde ao movimento do usuário com latência ≤ 5 ms;
8. a aplicação continua operando com fallback HRTF sintético;
9. a configuração é persistida após Save e restaurada na próxima abertura.

---

## 18. Resumo executivo do estado atual

O projeto evoluiu de uma **ferramenta CLI de protótipo** para um **aplicativo desktop funcional** com interface gráfica Qt6/QML, onboarding guiado, dois modos de operação formais (Music e Games), sistema de perfis persistentes, catálogo de presets, validação de dependências por modo, máquina de estados de abertura, radar espacial em tempo real e suporte a driver de áudio virtual no Windows.

O **núcleo de DSP** continua tecnicamente sólido: tracking UDP lock-free, transformação ambisônica, rotação espacial por Eigen e renderização binaural HRTF, com meta de 2–5 ms de latência end-to-end.

A **arquitetura de produto** está bem estruturada em camadas: core engine → IPipeline → AppController/IAppServices → presenters → shell (Qt6/QML, ImGui ou Win32). A interface GUI/engine está desacoplada via `AppBridge`.

As lacunas remanescentes são conhecidas e documentadas: SOFA não implementado de fato, `output_channels` ignorado, `tracker_host` não restringe bind, validação de device não conectada ao fluxo de abertura do stream, convolução ainda no domínio do tempo, e radar sem dados reais de fontes sonoras da pipeline.

Este PRD reflete o **produto como ele existe hoje**, não o produto idealizado.
