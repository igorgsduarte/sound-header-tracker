# PRD — Estado Atual do Projeto

> **Última atualização:** Fase 5 completa — Global Hotkeys, System Tray, Smooth Return-to-Center configurável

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
2. **Áudio:** um stream captura a entrada do device virtual próprio, passa cada canal por um `SourceModel` na BRT Library (HRTF real via arquivo SOFA, convolução UPOLS particionada, atenuação near-field), atualiza a orientação do listener em tempo real e renderiza binaural estéreo.

O produto é **aplicativo desktop completo** com interface gráfica, modos de operação formais, perfis de usuário, catálogo de presets e driver de áudio virtual.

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

- consuma áudio 7.1 em tempo real do virtual device;
- consuma orientação da cabeça em tempo real (open tracker);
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
- entrada de áudio deve ser o virtual device criado pela aplicação;
- enumeração e seleção de dispositivos de áudio de saída;
- listener UDP para receber orientação em graus do OpenTrack;
- codificação de 7.1 para ambisonics de 1ª ordem;
- rotação do campo ambisônico conforme a orientação do usuário;
- renderização binaural por HRTF via BRT Library (`CListenerDirectHRTFConvolutionModel`);
- carregamento de HRTF em arquivo SOFA real via `BRTReaders::CSOFAReader`;
- convolução particionada UPOLS ativa (padrão do `ListenerDirectHRTFConvolution` da BRT);
- atenuação near-field configurável (`nearFieldEnabled`, distância padrão 0.70 m);
- ITD simulation toggle (`itdEnabled`; mapeia para `EnableITDSimulation()` / `DisableITDSimulation()` da BRT);
- HRTF interpolation toggle (`hrtfInterpolationEnabled`; "Alta Qualidade" = ON / "Alta Performance" = OFF; mapeia para `EnableInterpolation()` da BRT; **não** alterna entre UPOLS e IIR — BRT v3.0.2 sempre usa UPOLS);
- 8 SourceModels em posições fixas de azimute 7.1 (FL, FR, C, LFE pass-through, RL, RR, SL, SR);
- orientação do listener atualizada dinamicamente via `CQuaternion::FromYawPitchRoll()`;
- fallback para dataset HRTF sintético quando nenhum arquivo SOFA for fornecido;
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
- auto-detecção de dispositivos virtuais da própria aplicação;
- persistência da configuração de volta ao `config.json`.

**Interface gráfica — Qt6/QML (shell primário):**
- `QtQmlAppShell`: shell de produção em Qt6/QML;
- `AppBridge`: QObject bridge que expõe `AppController` como Q_PROPERTYs e Q_INVOKABLEs para QML;
- `MainWindow.qml`: janela principal frameless, dark, com:
  - botão de ligar/desligar processamento;
  - modo Music/Game via `SegmentedControl`;
  - visualização radar (`VisualizationCanvas`) com `SpatialRadarViewModel`;
  - indicador de status do tracker (dot verde/amarelo/cinza);
  - botão de tracking toggle;
  - botão de settings (abre `ConfigWindow`);
  - botão de setup guide (abre `SetupWizard`);
  - **ícone de bandeja do sistema** (`Platform.SystemTrayIcon`) com menu Show/Hide, Toggle Processing, Centralizar Áudio, Sair;
  - **`onClosing`** redireciona para bandeja quando `minimizeToTray = true`;
- `ConfigWindow.qml`: painel deslizante de configurações com seleção de devices, sample rate, buffer size, tracker host/port, HRTF path com file browser, smoothing factor, WASAPI exclusive toggle, Near-Field Attenuation toggle, Head Circumference SpinBox, ITD Simulation toggle, "Qualidade HRTF" SegmentedControl, **"Tempo para Centralizar"** (timeout perda + duração retorno), **"Sistema"** (minimizar para bandeja, iniciar com Windows), **"Hotkeys Globais"** (toggle enable + exibição dos atalhos Ctrl+F9/F10/F11);
- `SetupWizard.qml`: wizard de 5 passos (Virtual Audio Device, OpenTrack, Simulator Routing, HRTF, Conclusão) com links externos e checklist;
- componentes reutilizáveis: `IconButton`, `CustomComboBox`, `CustomTextField`, `CustomSlider`, `SegmentedControl`, `VisualizationCanvas`.

**Hotkeys globais (Fase 5):**
- `GlobalHotkeys`: classe C++ com loop de mensagens Win32 (`RegisterHotKey`/`UnregisterHotKey`) em thread dedicada; stubs vazios em não-Windows;
- Ctrl+F9 → toggle processing, Ctrl+F10 → toggle tracking, Ctrl+F11 → centralizar áudio;
- configurável via `HotkeysConfig` (VK codes como `int`, `hotkeysEnabled`); serializado em `app.hotkeys` no JSON;
- `AppBridge` instancia e inicia `GlobalHotkeys` no construtor; reinicia no `saveConfig()`;
- callbacks via `std::function` — marshaling para Qt thread via `QMetaObject::invokeMethod` com `Qt::QueuedConnection`.

**System Tray (Fase 5):**
- `Platform.SystemTrayIcon` (Qt.labs.platform) em `MainWindow.qml`;
- `onClosing` redireciona para bandeja quando `bridge.minimizeToTray = true`;
- `minimizeToTray` e `startWithOS` em `AppPreferences`; `startWithOS` persiste em `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` via `AppController::setStartWithOS()` (sem elevação).

**Smooth Return-to-Center (configurável desde Fase 5):**
- `lossTimeoutMs` (ms até iniciar o retorno, default 500) e `returnToNeutralMs` (duração do slerp, default 1500) em `EngineConfig`;
- vive em `engine.tracking` no JSON; propagado para `AudioConfig` via pipelines;
- exposto na UI via SpinBoxes em ConfigWindow.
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

### 5.2 Não implementado de forma completa

- `output_channels` no JSON é ignorado no runtime (hardcoded 2 canais);
- `tracker_host` não restringe a interface de escuta (bind em `INADDR_ANY`);
- `DeviceManager::validateSelection()` declarado mas não chamado antes de abrir o stream;
- telemetria de latência em tempo real na UI (estrutura existe, não exposta na janela principal);
- auto-detecção do processo em foco para trocar modo/preset;
- modo demo sem tracker;
- library de HRTF personalizadas com download na UI;
- Air Absorption: `CListenerDirectHRTFConvolutionModel` do BRT v3.0.2 não expõe API para absorção de ar — não implementado.

---

## 6. Arquitetura funcional atual

### 6.1 Camadas do sistema

```
┌───────────────────────────────────────────────────────────────────────┐
│  GUI / Shell Layer                                                    │
│  QtQmlAppShell + AppBridge ←→ MainWindow.qml / ConfigWindow.qml /    │
│  SetupWizard.qml + components                                         │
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
│  AudioEngine │ BRTContext (BRT Library) │ HRTFLoader (SOFA/CIPIC)    │
│  OpenTrackUDP │ SpatialMath │ Convolution (fallback)                  │
└───────────────────────────────────────────────────────────────────────┘
```

### 6.2 Fluxo macro

```text
[OpenTrack UDP thread]
  UDP "yaw,pitch,roll" → OpenTrackUDP → std::atomic<Orientation> (lock-free)

[PortAudio RT callback]
  input (7.1 ou estéreo) → IPipeline (GameMode ou MusicMode)
    → AudioEngine → BRTContext (8 SourceModels + ListenerModel HRTF/SOFA + UPOLS + near-field)
    → estéreo interleavado → PortAudio output → headphones

[Qt UI thread @ ~20 Hz]
  AppBridge timer → AppController::spatialRadarSnapshot()
    → SpatialRadarViewModel → QML VisualizationCanvas
```

### 6.3 Máquina de estados da aplicação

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

## 7. Jornada operacional atual

### 7.1 Primeira execução

1. App abre com `MainWindow.qml` (frameless, dark, always-on-top).
2. Se nenhum dispositivo estiver configurado (`configValid = false`), `SetupWizard` abre automaticamente com 5 passos guiados:
   - Passo 1: Virtual Audio Device (VB-Audio Hi-Fi Cable ou Voicemeeter);
   - Passo 2: Configure OpenTrack (UDP over network → 127.0.0.1:4242);
   - Passo 3: Route Simulator Audio;
   - Passo 4: HRTF Configuration (SOFA file opcional);
   - Passo 5: Checklist de conclusão.
3. Usuário seleciona dispositivos em `ConfigWindow` (⚙) e salva.
4. App executa `DependencyValidator` — se ok, pipeline fica pronta para iniciar.

### 7.2 Operação contínua

1. Usuário pressiona ⏻ para iniciar processamento (`toggleProcessing()`).
2. `AppController::enableProcessing()` bloqueia se nenhum dispositivo estiver configurado.
3. Quando processamento está ativo (botão ⏻ roxo):
   - callback de áudio processa em tempo real;
   - radar atualiza a 20 Hz;
   - dot do tracker fica verde se dados UDP chegam, amarelo se esperando, cinza se pipeline parado.
4. Usuário pode alternar modo Music/Game via `SegmentedControl` no footer.
5. Usuário pode ativar/desativar tracking via botão ⊕ (UI-level toggle, não reinicia pipeline).
6. Configurações editáveis em tempo real via `ConfigWindow` — salvas ao clicar Save.

### 7.3 Encerramento

1. Se `minimizeToTray = true`, fechar a janela principal esconde-a para a bandeja; o processo continua rodando.
2. Para sair de vez: menu de contexto do ícone de bandeja → "Sair" → `Qt.quit()`.
3. Destrutor de `AppBridge` para `GlobalHotkeys`, para e destrói `AppController`.
4. `AppController` para a pipeline, fecha PortAudio, encerra tracker UDP.

---

## 8. Regras de negócio e regras operacionais atuais

### 8.1 Entrada e saída

1. **No modo Games, a entrada esperada é áudio float multicanal 7.1 (8 canais).**
2. **No modo Music, a entrada esperada é áudio estéreo (2 canais).**
3. **A saída final é sempre estéreo binaural (2 canais) em ambos os modos.**
4. **O stream de saída usa 2 canais independentemente do conteúdo de `output_channels` no JSON.**
5. **O mapeamento de canais 7.1 é fixo:** FL, FR, C, LFE, RL, RR, SL, SR.
6. **No modo Music, `processingIntensity = 0.0` configura bypass total (pass-through).**

### 8.2 Modos de operação

1. **`OperatingMode::Games`** — tracking obrigatório, entrada 8ch, virtual device recomendado.
2. **`OperatingMode::Music`** — tracking opcional, entrada estéreo, virtual device não exigido.
3. **O modo ativo é persistido no perfil ativo do usuário.**
4. **A troca de modo via UI não reinicia o pipeline imediatamente; o usuário deve parar e reiniciar o processamento.**

### 8.3 Tracking

1. **O protocolo de tracking aceito é o protocolo binário UDP do OpenTrack (6 doubles).**
2. **A orientação mais recente substitui a anterior; não existe fila de histórico.**
3. **A extrapolação existe somente após haver uma amostra anterior válida.**
4. **Se o tracking falhar na inicialização, a engine continua operando com orientação neutra.**
5. **O toggle de tracking na UI é UI-level: não encerra o listener UDP.**
6. **`smoothingFactor` (0.0–1.0) controla suavização IIR aplicada à orientação bruta.**

### 8.4 Perfis e presets

1. **O perfil ativo é carregado na inicialização a partir de `profiles.active_profile_id`.**
2. **Se o perfil ativo for inválido, um safe profile mínimo é instalado e o app entra em SafeMode.**
3. **`applyConfigDelta()` atualiza o perfil em memória sem persistir ao disco.**
4. **`persistConfig()` serializa a config atual de volta ao JSON em disco.**
5. **Presets têm parâmetros distintos por modo (`widthFactor`, `processingIntensity`, `smoothingFactor`, `sensitivityScale`, `rearElevationDeg`).**
6. **Presets de Games incluem `targetGame` (ex.: `iracing`, `acc`) para onboarding específico.**

### 8.5 HRTF

1. **Se não houver HRTF externa disponível, o sistema não falha; usa um dataset sintético.**
2. **SOFA é suportado via `BRTReaders::CSOFAReader` dentro da BRT Library. Se o carregamento falhar, cai em fallback sintético.**
3. **`hrtfUsingFallback` é exposto ao QML com indicação visual amarela na UI.**
4. **As IRs são preparadas na BRT Library na fase de setup (fora do callback RT).**

### 8.6 Tempo real

1. **A callback de áudio é proibida de alocar heap, travar mutex ou fazer I/O bloqueante.**
2. **Buffers críticos são pré-alocados dentro de `AudioEngine`.**
3. **O bloco máximo suportado por buffers internos é 512 amostras.**
4. **Não há validação explícita impedindo `buffer_size > 512`; é uma restrição implícita.**
5. **O radar snapshot (`IPipeline::spatialSnapshot()`) é lock-free e seguro de chamar da UI thread.**

### 8.7 Validação de dependências

1. **`DependencyValidator` executa checks distintos por modo.**
2. **Issues do tipo `Error` ou `Failed` são bloqueantes e impedem o Dashboard.**
3. **Issues do tipo `Warning` / `Info` não bloqueiam mas são exibidas.**
4. **Checks incluem:** dispositivos de entrada/saída configurados, canais de entrada suficientes, tracker disponível (Games), virtual device disponível (Games, recomendado).

### 8.8 Fallbacks e tolerância a falha

1. **Arquivo de configuração ausente não impede execução.**
2. **Erro de parse do JSON não impede execução.**
3. **Falha ao carregar CIPIC ou SOFA não impede execução.**
4. **Falha ao abrir ou iniciar o stream de áudio impede `enableProcessing()` (retorna `false`).**
5. **`enableProcessing()` retorna `false` se nenhum dispositivo de entrada/saída estiver configurado.**

### 8.9 Modelo espacial (BRT)

1. **No modo Games com `SHT_HAS_BRT` ativo, o pipeline BRT substitui o Ambisonics/BinauralRenderer.**
2. **8 SourceModels ficam em posições fixas no mundo (azimute: FL +30°, FR -30°, C 0°, RL +110°, RR -110°, SL +90°, SR -90°); a câmera gira via orientação do listener.**
3. **CH3 (LFE) é somado diretamente ao mix estéreo sem passar pela HRTF.**
4. **A orientação do listener é passada como `CQuaternion::FromYawPitchRoll(yaw, pitch, roll)` em radianos antes de cada bloco.**
5. **Quando `SHT_HAS_BRT` não está definido, o fallback legado (`Ambisonics` + `BinauralRenderer`) continua ativo.**
6. **`itdEnabled = false` chama `DisableITDSimulation()` antes do primeiro bloco. Não causa crash; reduz carga de CPU.**
7. **`hrtfInterpolationEnabled = false` chama `DisableInterpolation()` antes do primeiro bloco. A BRT continua usando UPOLS; apenas a interpolação entre ângulos de medição é desativada.**

---

## 9. Configuração atual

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
      "exclusive_output": true,
      "near_field_enabled": true,
      "head_circumference_cm": 57.0,
      "itd_enabled": true,
      "hrtf_interpolation": true,
      "smoothing_factor": 0.72
    },
    "tracking": {
      "host": "127.0.0.1",
      "port": 4242,
      "loss_timeout_ms": 500,
      "return_to_neutral_ms": 1500
    },
    "hrtf": { "path": "" }
  },
  "app": {
    "debug_logging": false,
    "minimize_to_tray": true,
    "start_with_os": false,
    "hotkeys": {
      "enabled": true,
      "toggle_processing": 120,
      "toggle_tracking": 121,
      "zero_tracker": 122
    },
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
| `engine.audio.exclusive_output` | `true` | WASAPI exclusive mode no Windows |
| `engine.audio.near_field_enabled` | `true` | atenuação near-field BRT (~0.70 m); requer restart |
| `engine.audio.head_circumference_cm` | `57.0` | circunferência da cabeça (cm) para ITD Woodworth; requer restart |
| `engine.audio.itd_enabled` | `true` | habilita ITD simulation (`EnableITDSimulation()`); requer restart |
| `engine.audio.hrtf_interpolation` | `true` | habilita HRTF interpolation (`EnableInterpolation()`); `false` = Alta Performance; requer restart |
| `engine.audio.smoothing_factor` | `0.72` | suavização IIR da orientação (0–1) |
| `engine.tracking.host` | `127.0.0.1` | logado; **não** restringe o bind do socket |
| `engine.tracking.port` | `4242` | porta UDP do listener |
| `engine.tracking.loss_timeout_ms` | `500` | ms sem dados antes de iniciar retorno ao centro |
| `engine.tracking.return_to_neutral_ms` | `1500` | duração do slerp de retorno ao centro |
| `engine.hrtf.path` | `""` | caminho para arquivo SOFA/CIPIC; vazio = sintético |
| `app.debug_logging` | `false` | logs de diagnóstico |
| `app.minimize_to_tray` | `true` | oculta para bandeja ao fechar janela |
| `app.start_with_os` | `false` | registra em `HKCU\Run` para auto-iniciar |
| `app.hotkeys.enabled` | `true` | ativa hotkeys globais Win32 |
| `app.hotkeys.toggle_processing` | `120` (F9) | VK code para toggle processing |
| `app.hotkeys.toggle_tracking` | `121` (F10) | VK code para toggle tracking |
| `app.hotkeys.zero_tracker` | `122` (F11) | VK code para centralizar áudio |
| `app.windows.preferred_gui_stack` | `qt6-widgets` | seleciona o shell de UI |
| `profiles.active_profile_id` | `default-music` | ID do perfil carregado na abertura |
| `profiles.items[].mode` | `music`/`games` | modo de operação do perfil |
| `profiles.items[].tracking_enabled` | `true`/`false` | tracking ativo por perfil |

---

## 10. Requisitos funcionais atuais do sistema

### RF-01 — Carga de configuração

O sistema deve aceitar um arquivo JSON, e operar com defaults quando o arquivo não existir.

### RF-02 — Captura de orientação

O sistema deve aceitar orientação da cabeça por UDP no protocolo binário do OpenTrack (6 doubles).

### RF-03 — Modo Games: renderização espacial 7.1

O sistema deve processar entrada 7.1 através de 8 SourceModels da BRT Library (posições fixas de azimute), atualizar a orientação do listener a cada bloco e renderizar binaural estéreo com HRTF SOFA e convolução UPOLS.

### RF-04 — Modo Music: renderização binaural estéreo

O sistema deve processar entrada estéreo com HRTF e tracking, com parâmetros de widthFactor e processingIntensity.

### RF-05 — Continuidade operacional

O sistema deve continuar operando sem tracking ativo e sem HRTF externo, desde que os dispositivos de áudio estejam configurados.

### RF-06 — Validação de pré-condições por modo

O sistema deve checar pré-condições antes de ativar o processamento, reportando issues bloqueantes e não-bloqueantes com mensagens de remediação.

### RF-07 — Máquina de estados de abertura

O sistema deve seguir o fluxo `Splash → Validating → Dashboard/GuidedSetup/SafeMode` e expor o estado atual à interface.

### RF-08 — Perfis persistentes

O sistema deve manter perfis com configurações de roteamento, tracking e modo, carregando o último perfil válido na abertura e recuperando safe profile quando necessário.

### RF-09 — Catálogo de presets

O sistema deve expor presets por modo com parâmetros de renderização, incluindo presets por jogo para Games mode.

### RF-10 — Interface gráfica Qt6/QML

O sistema deve apresentar janela frameless, dark, com radar espacial em tempo real, controles de processamento, settings e wizard de setup.

### RF-11 — Wizard de onboarding

O sistema deve guiar o usuário em 5 passos pelo setup de virtual audio, OpenTrack, roteamento do simulador, HRTF e checklist de conclusão.

### RF-12 — Visualização espacial

O sistema deve atualizar um radar 2D com orientação da cabeça e fontes sonoras a ~20 Hz na interface.

### RF-13 — Driver de áudio virtual

O sistema deve integrar o instalador do `SHTVirtualAudio.sys` no pacote Windows, expondo dois endpoints (`SHT Virtual Input` 8ch e `SHT Binaural Out` 2ch).

### RF-14 — Hotkeys globais

O sistema deve registrar hotkeys globais no Windows (`RegisterHotKey`) para permitir controle sem focar a janela: Ctrl+F9 (toggle processing), Ctrl+F10 (toggle tracking), Ctrl+F11 (centralizar áudio). As teclas devem ser configuráveis via JSON e ativáveis/desativáveis na ConfigWindow.

### RF-15 — System Tray e inicialização com OS

O sistema deve suportar minimização para a bandeja do sistema (hide da janela, ícone com menu de contexto) e inicialização automática com o Windows via `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, ambos configuráveis pelo usuário.

### RNF-14— Baixa latência

Meta total: **2–5 ms**, apoiada em:
- **Priorização da Convolução Particionada (FFT):** O documento menciona que a pipeline FFT não está implementada e usa convolução no domínio do tempo (Time-Domain). Processar HRTF para 8 canais no domínio do tempo com buffers de 64 amostras (que equivalem a apenas ~1.33 ms a 48kHz) vai esgotar o tempo da CPU rapidamente, gerando _dropouts_ de áudio.
    - **Ação:** Mova a implementação de convolução particionada de frequência (usando FFTW3) para a seção de **Escopo Funcional Crítico**. Não é um "nice to have", é um requisito vital para estabilidade da CPU.
- **Isolamento do Tracking:** A leitura UDP do OpenTrack e a atualização das variáveis `std::atomic` são lock-free, o que é perfeito. No entanto, certifique-se de definir no PRD que a thread de rede do UDP não deve sofrer starvation pela thread de áudio de alta prioridade.
- **Watchdog / Sobrecarga de DSP:** O sistema precisa de um mecanismo de defesa. Se a callback estourar o tempo limite (DSP Load > 100%), o sistema deve fazer um _bypass_ inteligente temporário em vez de corromper o áudio com _glitches_ metálicos.

### RNF-15 — Segurança de tempo real

A callback de áudio (`AudioEngine::onAudio`) deve evitar:

- alocação heap;
- mutex;
- chamadas bloqueantes.

### RNF-16 — **Experiência e Operação em Sim Racing**

Para usuários submetidos a longas sessões ininterruptas de pilotagem, o conforto e a previsibilidade são fundamentais.
- **Comportamento em Falha de Tracking (Smooth Fallback):** A regra atual (8.3) diz que, em falha de inicialização, a engine opera com orientação neutra. Mas e se a conexão UDP cair durante o uso? Um "snap" abrupto do áudio rotacionado de volta para o centro (0, 0, 0) pode desorientar o usuário ou causar náusea leve no meio de uma curva.
    - **Ação:** Defina um RNF de "Decaimento Suave" (Smooth Return to Center). Se o sinal do tracker for perdido por mais de `X` milissegundos, a matriz de rotação deve interpolar suavemente de volta para a posição neutra ao longo de 1 a 2 segundos.
- **Integração com Hardware Externo (Button Boxes):** Muitos usuários desse nicho utilizam periféricos customizados com encoders rotativos e botões físicos para gerenciar o simulador.
    - **Ação:** Adicione um requisito para suportar atalhos globais (Global Hotkeys via Windows API) ou escuta de mensagens simples para que o usuário possa alternar entre os perfis (Games/Music), ligar/desligar o tracking e ajustar o volume sem precisar focar a janela do aplicativo.
- **Perfis Específicos por Veículo/Simulador:** Além dos presets de jogos (iRacing, ACC), considere permitir que o preset carregue configurações diferentes de _rearElevationDeg_ dependendo se o carro é um fórmula (motor atrás da cabeça) ou um GT3 (física e isolamento de cabine diferentes).

### RNF-17 — Transparência e Visualização de Dados**

Usuários avançados confiam no que podem medir.
- **Exposição da Telemetria (RF-12 e 5.2):** O PRD afirma que a estrutura de latência existe, mas não está exposta. Traga isso para a interface principal.
    - **Ação:** Adicione ao painel um pequeno gráfico ou indicador numérico atualizado a 2Hz mostrando: **DSP Load (%)**, **Buffer Dropouts (count)** e **Tracking Jitter**. Isso transforma a aba de configurações de um simples formulário para um painel analítico robusto, provando ao usuário que o RNF-14 está sendo cumprido em tempo real.
- **Feedback Visual de Áudio (Clipping):** No RF-10 (Visualização espacial), adicione a exigência de medidores de nível (VU meters) discretos para a entrada multicanal e a saída estéreo, com indicação clara em vermelho caso ocorra _clipping_ digital.

---

## 11. Dependências externas e ambiente operacional

### 11.1 Dependências de build obrigatórias

- **C++20** (MSVC, GCC, Clang)
- **Eigen3** — matrizes de rotação
- **PortAudio** — I/O de áudio multiplataforma
- **nlohmann/json** (≥3.2) — parse de configuração
- **Qt6** (Core, Gui, Quick, Qml, QuickControls2) — shell de produção
- **FFTW3** — convolução FFT de alta performance (fallback: time-domain)
- **BRTLibrary** (header-only, GPL-3; `third_party/brtlibrary`) — engine binaural UPOLS + near-field + SOFA
- **libmysofa** (pré-compilado, incluso no BRTLibrary) — carregamento de arquivos SOFA AES69-2022
- https://github.com/VirtualDrivers/Virtual-Audio-Driver - driver de audio virtual

### 11.2 Dependências operacionais em runtime

- **OpenTrack** emitindo UDP (protocolo binário OpenTrack over network)
- **Simulador ou fonte de áudio** enviando para device virtual
- **Virtual audio device**: https://github.com/VirtualDrivers/Virtual-Audio-Driver
- **Fones de ouvido**

---

## 12. Critérios de sucesso do produto atual

O produto, no estado atual, pode ser considerado funcional quando:

1. a aplicação inicializa com interface Qt6/QML visível;
2. o wizard de setup guia o usuário até a configuração de devices;
3. o `DependencyValidator` conclui sem issues bloqueantes;
4. o stream de áudio abre com entrada multicanal e saída estéreo;
5. o botão ⏻ ativa o processamento e o radar começa a atualizar;
6. a orientação de cabeça recebida do OpenTrack gira o campo sonoro em tempo real;
7. a saída binaural responde ao movimento do usuário com latência ≤ 5 ms;
8. quando um arquivo SOFA válido é fornecido, a HRTF real é carregada; sem SOFA, o fallback sintético é aplicado com indicação visual na UI;
9. a configuração é persistida após Save e restaurada na próxima abertura.

## 13. Design
### 13.1. Janela Principal (Main Window.png)

![[Main Window.png]]


A janela principal apresenta uma estética **dark mode** moderna, com cantos arredondados e uma paleta de cores baseada em tons de cinza muito escuro e detalhes em branco/roxo.

- **Barra de Título:**
    - No canto esquerdo, um ícone de "Power" (ligar/desligar) em contorno roxo.
    - Centralizado, o título **"SOUND HEADER TRACKER"** em caixa alta, fonte sem serifa e peso negrito.
    - No canto direito, um ícone de fechar "X".
- **Área de Visualização Central:**
    - Exibe uma representação gráfica 3D minimalista.
    - No centro, há o ícone de uma cabeça humana simplificada (vista de cima ou em perspectiva).
    - Ao redor da cabeça, há uma esfera de pontos guia e vários cones ou "ondas" que representam a posição das fontes sonoras no espaço tridimensional (palco sonoro).
    - No canto superior direito desta área, um ícone de engrenagem discreto dá acesso às configurações.
- **Seletor de Modo (Bottom Bar):**
    - Localizado na base, um interruptor estilo _pill_ (pílula) permite alternar entre dois modos: **"Music"** e **"Game"**.
    - O modo selecionado ("Music") destaca-se com um fundo branco e texto preto, enquanto o modo inativo ("Game") permanece com texto cinza sobre fundo escuro.

### 13.2. Janela de Configurações (Config.png)

![[Config.png]]

Esta janela mantém a identidade visual da principal, mas sobrepõe os controles de ajuste técnico.
### Seções de Controle:
- **Dispositivo de Saída:**
    - Um menu suspenso (dropdown) largo rotulado como "Dispositivo de saída". Atualmente selecionado: **"headfone"**.
- **Parâmetros de Áudio e Rede (Grid de 4 colunas):**
    - **Sample rate:** Menu suspenso definido em `48000`.
    - **Buffer size:** Menu suspenso definido em `64`.
    - **Host tracker:** Campo de texto para IP, configurado como `127.0.01` (localhost).
    - **Host port:** Campo de texto numérico definido em `4242`.
- **HRTF (Head-Related Transfer Function):**
    - Um campo de seleção de arquivo com o caminho do diretório (ex: `C:\User...`).
    - À direita, um botão **"browser"** para abrir o explorador de arquivos.
- **Smoothing Factor (Fator de Suavização):**
    - Um controle deslizante (_slider_) horizontal.
    - A barra de progresso é roxa vibrante à esquerda do marcador e cinza à direita. O marcador é uma pílula roxa com efeito de brilho/gradiente.
- **Botão de Ação:**
    - Um botão grande e centralizado na cor roxa com o texto **"salvar"** em branco, posicionado na parte inferior.

### 13.3 Atributos de Design (Guia de Estilo)

| **Elemento**        | **Descrição**                                                                      |
| ------------------- | ---------------------------------------------------------------------------------- |
| **Paleta de Cores** | Fundo: `#121214` (aproximado); Destaque: Roxo Vibrante; Texto: Branco/Cinza claro. |
| **Tipografia**      | Sans-serif (ex: Inter, Roboto ou similar), priorizando legibilidade.               |
| **Componentes**     | Inputs com bordas finas e arredondadas, sombras sutis para profundidade.           |
| **UX**              | Feedback visual claro para estados ativos (botões roxos e seletores brancos).      |
### 13.4 Tabela de Cores da Interface

| **Categoria** | **Elemento**          | **Hexadecimal (Estimado)** | **Uso e Contexto**                                      |
| ------------- | --------------------- | -------------------------- | ------------------------------------------------------- |
| **Fundo**     | Janela Principal      | `#121214`                  | Cor base de toda a aplicação (Surface).                 |
| **Fundo**     | Área Interna / Inputs | `#1C1C1E`                  | Destaca campos de formulário e a área do gráfico 3D.    |
| **Destaque**  | Primário (Roxo)       | `#7B1FA2`                  | Botão "Salvar", Slider e ícone de Power.                |
| **Acento**    | Roxo Intermediário    | `#6200EA`                  | Gradiente do marcador do slider e estados de hover.     |
| **Texto**     | Títulos e Labels      | `#FFFFFF`                  | Texto principal, títulos em negrito e labels de campos. |
| **Texto**     | Secundário / Inativo  | `#8E8E93`                  | Texto de placeholders, modo "Game" (quando inativo).    |
| **Bordas**    | Divisores / Inputs    | `#3A3A3C`                  | Contorno sutil dos campos de texto e menus dropdown.    |
| **Seleção**   | Toggle Ativo          | `#F2F2F7`                  | Fundo do botão "Music" quando selecionado.              |
