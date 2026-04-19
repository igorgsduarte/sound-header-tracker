# SHT — Plano Detalhado de Implementação

> **Referência base:** `docs/IMPLEMENTATION_PLAN.md`
> **Status geral do projeto:** Estrutura C++20 + Qt6/QML + WASAPI/ASIO existente, DSP próprio funcional (Ambisonics + BinauralRenderer), mas sem BRT Library, sem SOFA real e com bugs críticos de rotação e feedback de áudio.

---

## Diagnóstico do Estado Atual

### ✅ Já Implementado
| Componente | Arquivo(s) |
|---|---|
| WASAPI capture (loopback) + render | `src/audio/AudioEngine.cpp`, `WASAPIContext` |
| ASIO backend (FlexASIO) | `src/audio/ASIOBackend`, `ASIOContext` |
| Encoder Ambisonics 7.1→B-format | `src/audio/Ambisonics` |
| Renderizador binaural próprio | `src/audio/BinauralRenderer` |
| HRTFLoader (sintético + CIPIC CSV) | `src/hrtf/HRTFLoader` |
| Receptor OpenTrack UDP | `src/tracking/OpenTrackUDP` |
| DeviceManager WASAPI + ASIO | `src/audio/DeviceManager` |
| UI Qt6/QML (main, config, wizard) | `resources/qml/` |
| AppStateMachine | `src/ui/AppStateMachine` |
| Pipeline Game/Music | `src/pipeline/` |
| Config JSON (nlohmann) | `src/app/Config` |
| ProfileStore / Presets | `src/app/ProfileStore`, `PresetCatalog` |

### ❌ Ausente / Stub
| Problema | Impacto |
|---|---|
| `HRTFLoader::loadSOFA()` sempre retorna falso (sintético) | Sem HRTF real |
| Rotação invertida/inativa na engine | Zero imersão espacial |
| Ghosting de áudio (loopback feedback) | Áudio duplicado nos fones |
| BRT Library não integrada | Sem convolução particionada (UPOLS), sem near-field |
| Zeroing/calibração de tracker ausente | Desalinhamento de referência |
| `DeviceManager::validateSelection()` nunca chamado | Crash potencial ao abrir stream |
| Radar espacial não conectado ao QML | UI incompleta |
| ITD por circunferência da cabeça não exposto | Personalização impossível |

---

## Auditoria de Consistência (2026-04-18)

> Validação deste plano contra o código atual do repositório.

### Itens do plano que estão **desatualizados** (já implementados)
- `DeviceManager::validateSelection()` **já é chamado** em `GameModePipeline::prepare()` e
  `MusicModePipeline::prepare()`.
- `OpenTrackUDP::zero()` e fluxo "Centralizar Áudio" **já existem** (`AppBridge`/`AppController`).
- `MMCSS Pro Audio` **já está aplicado** na thread WASAPI (`AudioEngine::audioThread()`).
- Integração base da BRT (`BRTContext`, toggles near-field/ITD/interpolação, head radius) **já existe**.
- Radar/telemetria de tracking em tempo real **já estão conectados** na UI (`AppBridge` + QML).
- Hotkeys globais (Ctrl+F9/F10/F11) **já estão implementadas**.

### Itens parcialmente corretos
- `HRTFLoader::loadSOFA()` permanece stub no caminho legado, mas o carregamento SOFA real está
  no caminho BRT (`BRTContext::loadSOFA()`).
- O plano mistura requisitos do pipeline legado com o pipeline BRT; precisa separar claramente
  o que vale para cada caminho.

### Problema crítico atual confirmado
- A falha de processamento de áudio atual está concentrada na abertura ASIO/FlexASIO:
  `CoCreateInstance('FlexASIO') failed: 0x80004002`.
- A prioridade correta é robustecer a ativação COM do driver ASIO e validar instanciabilidade
  antes de iniciar a pipeline.

---

## FASE 0 — Correção dos Bugs Críticos  

> **Prioridade: BLOQUEANTE** — Esses bugs invalidam qualquer uso real do software.

### T0.1 — Diagnóstico e Correção do Ghosting de Áudio
**Problema:** Audio feedback loop — o loopback WASAPI captura o próprio output processado.
**Causa raiz provável:** O endpoint de captura loopback captura o default render endpoint, que é o mesmo usado para output.
**Solução:**
- Ativar `exclusiveOutput = true` na `AudioConfig` para saída
- O modo exclusivo WASAPI retira o endpoint do mixer do Windows, quebrando o loopback circular
- Verificar se `AUDCLNT_SHAREMODE_EXCLUSIVE` está sendo corretamente aplicado em `AudioEngine::open()`
- Testar: capturar output de um jogo (7.1) enquanto fones estão em dispositivo diferente

**Arquivos:** `src/audio/AudioEngine.cpp`, `src/app/Config.cpp`, `config/config.json`
**Teste:** Reproduzir 5.1 no jogo → verificar ausência de eco nos fones

---

### T0.2 — Correção do Efeito de Rotação (Invertido/Inativo)
**Problema:** A engine não aplica rotação do campo sonoro conforme movimento da cabeça.
**Causa provável:** Convenção de sinal de yaw/pitch/roll do OpenTrack vs Ambisonics diverge.
**OpenTrack:** X=left/right, Y=up/down, Z=fwd/back, Yaw=esquerda+, Pitch=cima+, Roll
**Ambisonics:** rotação Y-axis = yaw, X-axis = pitch, Z-axis = roll

**Ação:**
1. Inspecionar `Ambisonics::process()` em `src/audio/Ambisonics.cpp`
2. Verificar mapeamento `orientation.yaw → rotação do campo sonoro em Y`
3. Validar sinal: virar cabeça para esquerda → som de frente deve parecer vir da direita (perspectiva da fonte fixa no espaço)
4. Corrigir sign convention se necessário
5. Adicionar teste unitário em `test/orientation_tests.cpp` validando rotação para ±90°

**Arquivos:** `src/audio/Ambisonics.cpp`, `src/dsp/SpatialMath.cpp`, `test/orientation_tests.cpp`

---

## FASE 1 — Módulo A: Camada de I/O e Driver

### T1.1 — Validar e Ativar WASAPI Exclusive Mode na Saída
**Objetivo:** Latência < 10 ms, eliminar mixer APO do Windows.
**Protocolo WASAPI Exclusive:**
- `IAudioClient::Initialize()` com `AUDCLNT_SHAREMODE_EXCLUSIVE`
- Período de buffer: alvo 256 amostras @ 48kHz = 5.3ms (use `IAudioClient::GetDevicePeriod()` para mínimo suportado)
- Se o formato não for suportado pelo hardware, fallback para shared mode com log de aviso

**Ação:**
1. Verificar implementação atual em `AudioEngine::open()` — buscar `AUDCLNT_SHAREMODE_EXCLUSIVE`
2. Garantir que `cfg.exclusiveOutput = true` é propagado corretamente
3. Adicionar fallback gracioso com log: se exclusive falhar, tentar shared mode
4. Expor `exclusiveOutput` como toggle na UI (Config → Seção Áudio)

**Arquivos:** `src/audio/AudioEngine.cpp`, `resources/qml/ConfigWindow.qml`, `src/app/Config.cpp`
**Referência:** [Microsoft IAudioClient Exclusive Mode](https://learn.microsoft.com/en-us/windows/win32/coreaudio/exclusive-mode-streams)

---

### T1.2 — MMCSS "Pro Audio" Thread Priority
**Objetivo:** Processo de áudio nunca interrompido pelo escalonador do Windows.
**Como funciona:** `AvSetMmThreadCharacteristics("Pro Audio", &taskIndex)` eleva a thread para classe RT.
**WASAPI aplica automaticamente** quando `devicePeriod < 10ms`, mas é melhor aplicar explicitamente.

**Ação:**
1. Verificar se `avrt.h` / `avrt.lib` já está linkado (sim, está em `AudioEngine.cpp`)
2. Localizar onde a thread de áudio é criada em `AudioEngine::audioThread()`
3. Adicionar chamada `AvSetMmThreadCharacteristics(L"Pro Audio", &taskIndex)` no início da thread
4. Adicionar chamada `AvRevertMmThreadCharacteristics(handle)` ao finalizar

**Arquivos:** `src/audio/AudioEngine.cpp`

---

### T1.3 — Verificar e Integrar `DeviceManager::validateSelection()`
**Problema conhecido:** `validateSelection()` existe mas nunca é chamado antes de `AudioEngine::open()`.
**Risco:** Stream abre com dispositivo inválido → crash ou comportamento indefinido.

**Ação:**
1. Chamar `dm.validateSelection(cfg)` em `Bootstrap::start()` ou `GameModePipeline::start()`
2. Retornar erro descritivo se validação falhar, exibindo mensagem na UI

**Arquivos:** `src/audio/DeviceManager.cpp`, `src/app/Bootstrap.cpp`, `src/pipeline/GameModePipeline.cpp`

---

### T1.4 — Seletor de Frame Size (64/128/256/512)
**Objetivo:** Permitir tradeoff latência × estabilidade pelo usuário.
**Nota técnica:**
- 128 amostras @ 48kHz = **2.7ms** (ideal para simulação competitiva)
- 256 amostras @ 48kHz = **5.3ms** (padrão seguro)
- 512 amostras @ 48kHz = **10.7ms** (fallback para hardware lento)

**Ação:**
1. Adicionar combobox de `bufferSize` em `ConfigWindow.qml` com valores: 64, 128, 256, 512
2. Mapear seleção para `AudioConfig::bufferSize`
3. Validar que `bufferSize <= kMaxBlockSize (512)` em `Config.cpp`
4. Reabrir stream ao alterar (stop → reconfigure → start)

**Arquivos:** `resources/qml/ConfigWindow.qml`, `src/app/Config.cpp`, `src/ui/AppBridge.cpp`

---

## FASE 2 — Módulo B: Middleware de Tracking e Matemática

### T2.1 — Zeroing / Calibração de Orientação de Referência
**Objetivo:** Botão "Centralizar Áudio" define a orientação atual do OpenTrack como (0,0,0) relativo.
**Como funciona:** Armazena snapshot de orientação como offset, subtrai de cada leitura subsequente.

**Ação:**
1. Adicionar `void zero()` e `Orientation offset_` em `OpenTrackUDP` (ou em `AudioEngine`)
2. Método: `currentOffset_ = getOrientation()`, depois `getOrientation()` retorna `raw - offset`
3. Conectar ao botão "Centralizar Áudio" em `ConfigWindow.qml` via `AppBridge::zeroTracker()`
4. Persistir offset em `config.json` (opcional, para sessões)

**Arquivos:** `src/tracking/OpenTrackUDP.h/.cpp`, `src/ui/AppBridge.h/.cpp`, `resources/qml/ConfigWindow.qml`

---

### T2.2 — Exposição de Posição 6DoF (X/Y/Z) para Near-Field
**Objetivo:** Usar posição da cabeça (cm) para calcular paralaxe sonora → profundidade no cockpit.
**OpenTrack payload (48 bytes):** `double[6]` = X, Y, Z, Yaw, Pitch, Roll
**Estado atual:** `HeadPosition` existe em `OpenTrackUDP` mas não é usado pelo `AudioEngine`.

**Ação:**
1. Passar `HeadPosition` do tracker para `Ambisonics::process()` ou BRT ListenerModel
2. Usar X/Y/Z para posição do ouvinte no BRT (fase 3)
3. Monitorar no UI (T4.5 — indicadores numéricos de posição)

**Arquivos:** `src/tracking/OpenTrackUDP.h`, `src/audio/AudioEngine.cpp`, `src/audio/Ambisonics.h`

---

### T2.3 — Suavização de Orientação (Slerp Low-Pass)
**Objetivo:** Eliminar artefatos de fase durante rotações rápidas.
**Estado atual:** `AudioEngine` já tem `smoothOrientation_` e `returnToNeutralMs` — verificar se está ativo.

**Ação:**
1. Verificar `AudioEngine::processBlock()` — confirmar que `smoothOrientation_` é aplicado via slerp
2. Expor coeficiente de suavização como parâmetro (ex: `orientationSmoothingMs`)
3. Para BRT: a biblioteca tem gestão própria de interpolação HRTF (UPOLS), garantir que não há dupla suavização

**Arquivos:** `src/audio/AudioEngine.cpp`, `src/util/Orientation.h`

---

## FASE 3 — Módulo C: Engine DSP Binaural (BRT Library)

> Esta é a fase mais complexa. A BRT Library substitui a cadeia `Ambisonics → BinauralRenderer` por um pipeline mais preciso: `8 SourceModels 7.1 fixos → ListenerModel dinâmico (HRTF SOFA) → stereo binaural`.

### T3.1 — Integração da BRT Library no CMake
**Objetivo:** Adicionar BRTLibrary como dependência compilável.
**BRT é header-only em C++** — não requer compilação separada.

**Ação:**
1. Adicionar como git submodule: `git submodule add https://github.com/GrupoDiana/BRTLibrary third_party/brtlibrary`
2. Em `CMakeLists.txt`: adicionar `add_library(brtlibrary INTERFACE)` + `target_include_directories(brtlibrary INTERFACE third_party/brtlibrary/include)`
3. Linkar `sht_lib` contra `brtlibrary`
4. Adicionar flag `SHT_HAS_BRT` quando submodule presente
5. Adicionar `libmysofa` como dependência para SOFA loading: `find_package(mysofa)` ou incluir via vcpkg
6. Documentar em `README.md` como inicializar submodules: `git submodule update --init --recursive`

**Arquivos:** `CMakeLists.txt`, `README.md`, `.gitmodules`
**Referência:** [BRTLibrary GitHub](https://github.com/GrupoDiana/BRTLibrary), [BRT Examples](https://github.com/GrupoDiana/BRTLibrary_Examples)

---

### T3.2 — Criar `BRTContext` — Gerenciador de Ciclo de Vida da BRT
**Objetivo:** Encapsular inicialização/teardown da BRT Library.
**BRT init pattern (C++):**
```cpp
BRT::CBRTManager brtManager;
brtManager.BeginSetup();
// ... add sources, listener ...
brtManager.EndSetup();
```

**Ação:**
1. Criar `src/audio/BRTContext.h/.cpp`
2. Membro `BRT::CBRTManager manager_` — objeto central
3. Método `bool initialize(double sampleRate, int bufferSize)`
4. Métodos: `addSource(int id, float azDeg, float elDeg)`, `setListener(HRTFLoader& hrtf)`
5. Método `void process(const float* input8ch, float* outL, float* outR, int frames)`
6. Thread safety: o processamento ocorre na audio thread — sem mutex, sem alloc

**Arquivos:** `src/audio/BRTContext.h`, `src/audio/BRTContext.cpp`

---

### T3.3 — Definir as 8 Fontes Sonoras 7.1 como SourceModels BRT
**Objetivo:** Cada canal 7.1 vira um objeto espacial fixo na cena.
**Posições físicas 7.1 (azimute, elevação):**
```
CH0 Front Left:   +30°, 0°
CH1 Front Right:  -30°, 0°
CH2 Center:         0°, 0°
CH3 LFE:            0°, 0°  (sem espacialização HRTF — passa direto ou mono)
CH4 Rear Left:   +110°, 0°
CH5 Rear Right:  -110°, 0°
CH6 Side Left:    +90°, 0°
CH7 Side Right:   -90°, 0°
```
**Distância padrão:** ~0.70m (near-field cockpit)

**Ação:**
1. Em `BRTContext::initialize()`: instanciar 8 `BRT::CSingleSourceDSP` (ou `OmnidirectionalSourceModel`)
2. Definir posições fixas via `source->SetSourceTransform(position)` usando Eigen3 ou BRT transform
3. CH3 (LFE): roteamento especial — somar para ambos os canais sem HRTF (sub-bass omnidirecional)
4. Tornar posições configuráveis via `AudioConfig::sourcePositions[8]` (futuramente arrastável na UI)

**Arquivos:** `src/audio/BRTContext.cpp`, `src/audio/AudioEngine.h` (struct AudioConfig)

---

### T3.4 — BRT ListenerModel Dinâmico com Yaw/Pitch/Roll
**Objetivo:** Ouvinte se move na cena conforme dados do OpenTrack.
**BRT approach:**
- Criar `BRT::CListenerModelHRTF` ou equivalente
- Atualizar `listener->SetListenerTransform(rotation)` a cada callback de áudio
- A BRT interpola HRTFs automaticamente entre frames

**Ação:**
1. Em `BRTContext`: instanciar `BRT::CListenerModelHRTF`
2. Em `BRTContext::process()`: antes do processamento, chamar `updateListenerOrientation(yaw, pitch, roll)`
3. Converter graus → quaternion/matrix usando Eigen3 (`SpatialMath::rotationMatrix()`)
4. Respeitar convenção: yaw positivo = rotação para esquerda (OpenTrack)
5. Teste: virar cabeça 90° para esquerda → som de frente deve vir claramente da direita nos fones

**Arquivos:** `src/audio/BRTContext.cpp`, `src/dsp/SpatialMath.cpp`

---

### T3.5 — SOFA File Loading via libmysofa
**Objetivo:** Carregar HRTFs reais (ex: CIPIC, KU100, MIT KEMAR) em formato SOFA AES69-2022.
**Estado atual:** `HRTFLoader::loadSOFA()` é stub — sempre retorna false.
**libmysofa:** biblioteca C para leitura de arquivos SOFA (usada pela BRT internamente).

**Ação:**
1. Adicionar `libmysofa` como dependência em `CMakeLists.txt`:
   ```cmake
   find_package(mysofa QUIET)
   # ou via vcpkg: vcpkg install mysofa
   ```
2. Implementar `HRTFLoader::loadSOFA(path)` usando `mysofa_open()` + parsing de `MYSOFA_EASY`
3. Mapear `mysofa` measurements → `HRTFEntry` (azimuth, elevation, leftIR, rightIR)
4. Validar: taxa de amostragem do arquivo vs taxa do stream (resampling se divergir)
5. Fallback já existente: se SOFA falhar, mantém `loadSynthetic()`
6. Remover log `"[deprecated] fromDegrees"` warnings existentes

**Arquivos:** `src/hrtf/HRTFLoader.cpp`, `CMakeLists.txt`
**Referência:** [sofaconventions.org](https://www.sofaconventions.org/), [libmysofa GitHub](https://github.com/hoene/libmysofa)

---

### T3.6 — Configurar UPOLS (Convolução Particionada) na BRT
**Objetivo:** Evitar artefatos de fase (comb filter) durante rotações rápidas.
**UPOLS = Uniformly Partitioned Overlap-Save** — a BRT usa isso internamente quando configurado.
**Estado atual:** `src/dsp/Convolution.cpp` usa overlap-save próprio.

**Ação:**
1. Ao usar BRT: a convolução UPOLS é gerenciada internamente — verificar flag de configuração da BRT
2. Para o renderizador próprio (fallback sem BRT): verificar `Convolution::process()` em `src/dsp/Convolution.cpp`
3. Garantir que não há alloc no callback — `Convolution` já pré-aloca buffers
4. Parâmetro `partitionSize` na BRT = tamanho do buffer de áudio (256 amostras)

**Arquivos:** `src/dsp/Convolution.cpp`, `src/audio/BRTContext.cpp`

---

### T3.7 — Near-Field Attenuation (Atenuação de Campo Próximo)
**Objetivo:** Sons a ~60-70cm (cockpit) têm paralaxe e ganho elevado → maior imersão.
**BRT suporta near-field:** `EnableNearFieldEffect()` na BRT Library.

**Ação:**
1. Ativar near-field no `BRTContext::initialize()`: `listener->EnableNearFieldEffect(true)`
2. Definir distância padrão das fontes: `source->SetSourceTransform(position_0_70m)`
3. Expor toggle "Near-Field Attenuation" na UI (Config → Seção Binaural)
4. Expor toggle "Air Absorption" (filtragem passa-baixa para distâncias > 15m) — relevante para modo music

**Arquivos:** `src/audio/BRTContext.cpp`, `resources/qml/ConfigWindow.qml`

---

### T3.8 — ITD por Circunferência da Cabeça
**Objetivo:** ITD (Interaural Time Difference) calculado com anatomia real do usuário.
**Fórmula de Woodworth:** `ITD = (r/c) * (θ + sin(θ))` onde r = raio da cabeça, c = velocidade do som.
**Estado atual:** `HRTFLoader` usa raio fixo de 0.0875m na sintética.

**Ação:**
1. Adicionar `headCircumferenceCm` em `AudioConfig` (default: 57cm → raio 9.1cm)
2. Passar para `BRTContext` e para `HRTFLoader` sintético
3. Recomputar ITD sintético ao mudar o valor
4. Para SOFA: usar ITD medido do arquivo (modo "Measured")
5. Para BRT: configurar via API do listener model se disponível

**Arquivos:** `src/audio/AudioEngine.h` (AudioConfig), `src/hrtf/HRTFLoader.cpp`, `src/app/Config.cpp`

---

## FASE 4 — Módulo D: Interface Qt6/QML

### T4.1 — Widget Radar Espacial (Vista 2D Superior)
**Objetivo:** Visualização em tempo real das 8 fontes 7.1 + orientação do ouvinte.
**Estado atual:** `SpatialRadarViewModel.h` existe em `src/ui/` mas pode não estar conectado ao QML.

**Ação:**
1. Verificar `SpatialRadarViewModel.h` — expor via `Q_PROPERTY` para QML:
   - `QList<QPointF> sourcePositions` — posições fixas dos 8 alto-falantes
   - `float listenerYaw` — orientação atual do ouvinte
2. Criar/atualizar `VisualizationCanvas.qml` para desenhar radar com `Canvas`:
   - Círculo de fundo (campo espacial)
   - 8 ícones de fonte com rótulos (FL, FR, C, LFE, RL, RR, SL, SR)
   - Seta de orientação do ouvinte girando em tempo real
3. Conectar `AppBridge::updateRadar(yaw)` chamado a ~20Hz (não 50Hz — não precisa de mais)
4. Incluir no `MainWindow.qml` (painel lateral ou aba)

**Arquivos:** `src/ui/SpatialRadarViewModel.h`, `resources/qml/components/VisualizationCanvas.qml`, `src/ui/AppBridge.h/.cpp`

---

### T4.2 — Métricas de Performance em Tempo Real
**Objetivo:** Exibir DSP Load (%) e Latência real (ms) no dashboard.
**Dados disponíveis:** `AudioEngine::lastCallbackMs()` e `dropoutCount()`.

**Ação:**
1. Expor via `AppBridge`:
   - `Q_PROPERTY double dspLoadMs` — atualizado a cada ~500ms via QTimer
   - `Q_PROPERTY quint64 dropoutCount`
2. Calcular `dspLoad% = (lastCallbackMs / bufferDurationMs) * 100`
3. Exibir em `MainWindow.qml` como barra de progresso + texto (ex: "DSP: 3.2ms / 5.3ms [60%]")
4. Colorir vermelho se > 80% de uso

**Arquivos:** `src/ui/AppBridge.h/.cpp`, `resources/qml/MainWindow.qml`

---

### T4.3 — SOFA File Picker na UI
**Objetivo:** Usuário seleciona arquivo `.sofa` via diálogo de arquivo.

**Ação:**
1. Em `ConfigWindow.qml`: adicionar botão "Carregar HRTF (SOFA)" e campo de texto com caminho atual
2. Usar `Qt.labs.platform.FileDialog` para seleção de arquivo
3. Ao confirmar: chamar `AppBridge::loadSOFAFile(path)` → `HRTFLoader::loadSOFA(path)` → `AudioEngine::setHRTF()`
4. Exibir status: "HRTF carregada: MIT KEMAR (512 medições)" ou "Erro: taxa de amostragem incompatível"
5. Persistir caminho em `config.json`

**Arquivos:** `resources/qml/ConfigWindow.qml`, `src/ui/AppBridge.h/.cpp`, `src/app/Config.cpp`

---

### T4.4 — Campos de Personalização Binaural
**Objetivo:** Expor configurações de ITD e qualidade de renderização.

**Ação:**
1. Campo numérico "Circunferência da Cabeça (cm)" — default 57, range 50-65
2. SegmentedControl "Método ITD": ["Sintetizado", "Do arquivo SOFA"]
3. SegmentedControl "Modo de Qualidade": ["Alta Qualidade (UPOLS)", "Alta Performance (IIR)"]
4. Conectar via `AppBridge` → `AudioConfig`
5. Reiniciar engine ao alterar qualidade (não precisa reiniciar ao mudar circunferência)

**Arquivos:** `resources/qml/ConfigWindow.qml`, `src/ui/AppBridge.h/.cpp`

---

### T4.5 — Indicadores de Tracking em Tempo Real
**Objetivo:** Mostrar dados de orientação e posição do OpenTrack ao vivo.

**Ação:**
1. Expor via `AppBridge`: `yaw`, `pitch`, `roll`, `x`, `y`, `z` como `Q_PROPERTY`
2. Atualizar a ~30Hz via QTimer
3. Em `ConfigWindow.qml` (seção OpenTrack): 6 campos numéricos read-only
4. LED de status: verde se pacotes chegando a > 30Hz, amarelo se < 30Hz, vermelho se offline
5. Botão "Centralizar Áudio" chama `AppBridge::zeroTracker()`

**Arquivos:** `resources/qml/ConfigWindow.qml`, `src/ui/AppBridge.h/.cpp`

---

### T4.6 — Toggles de Near-Field e Air Absorption
**Objetivo:** Expor controles de qualidade acústica opcionais.

**Ação:**
1. Toggle "Atenuação Near-Field" → `AudioConfig::nearFieldEnabled` → `BRTContext::setNearField(bool)`
2. Toggle "Absorção de Ar" → `AudioConfig::airAbsorptionEnabled` → BRT API correspondente
3. Seção "Espacialização 7.1" no ConfigWindow

**Arquivos:** `resources/qml/ConfigWindow.qml`, `src/audio/BRTContext.h/.cpp`, `src/app/Config.cpp`

---

## FASE 5 — Testes e Validação

### T5.1 — Testes Unitários: Rotação e Coordenadas
**Objetivo:** Garantir que yaw/pitch/roll mapeiam corretamente para posição auditiva.

**Casos de teste a adicionar em `test/orientation_tests.cpp`:**
- Yaw +90° → som de frente deve ser decodificado à direita do ouvinte (fonte fixa, ouvinte gira)
- Yaw -90° → som de frente à esquerda
- Pitch +30° → elevação percebida
- Roll: verificar que não inverte left/right incorretamente

---

### T5.2 — Testes do Pipeline BRT (quando integrado)
**Objetivo:** Verificar que o pipeline BRT produz saída válida (não NaN, não silêncio).

**Adicionar `test/brt_tests.cpp`:**
- Inicializar `BRTContext` com HRTF sintética
- Processar 1 bloco de 256 amostras com tom 440Hz no CH0 (Front Left)
- Verificar: `outL != outR` (binaural ativo), `outL != 0`, sem NaN/Inf
- Rotacionar 90° e verificar mudança de nível L/R

---

### T5.3 — Teste de Latência End-to-End
**Objetivo:** Verificar < 10ms de latência total.

**Metodologia:**
- Medir `AudioEngine::lastCallbackMs()` com buffer de 256 amostras @ 48kHz
- Alvo: < 5.3ms de processamento DSP
- Medir latência de round-trip via loopback (injetar tone → medir delay na saída)
- Documentar resultado em `docs/LATENCY_REPORT.md`

---

### T5.4 — Testes de Integração do Pipeline
**Expandir `test/pipeline_tests.cpp`:**
- `GameModePipeline`: start → processar 10 blocos → stop sem crash
- `MusicModePipeline`: mesmo
- Bypass mode: verificar que saída = entrada quando bypass ativo
- Tracker loss: verificar return-to-neutral após `lossTimeoutMs`

---

## Sequência de Execução Recomendada

```
FASE 0 (Bugs Críticos) → FASE 1 (I/O) → FASE 2 (Tracking)
         ↓
FASE 3.1-3.2 (BRT Setup) → FASE 3.3-3.4 (Sources+Listener) → FASE 3.5 (SOFA)
         ↓
FASE 3.6-3.8 (UPOLS + Near-field + ITD) → FASE 4 (UI) → FASE 5 (Testes)
```

**Critério de Done por fase:**
- [x] **F0:** Sem ghosting + rotação funcionando → testtável com fone e jogo - DONE
- [x] **F1:** Latência < 10ms medível, MMCSS ativo, dispositivos validados - DONE
- [x] **F2:** Centralização de tracker funcional via UI - DONE
- [ ] **F3:** BRT processando 7.1 → binaural com HRTF SOFA real, UPOLS ativo (parcial no estado atual)
- [ ] **F4:** Todas as seções da UI operacionais conforme `docs/Tela de Configurações.md` (parcial)
- [ ] **F5:** 100% dos testes passando, latência documentada (latência documentada pendente)
---

## Dependências Externas a Adicionar

| Biblioteca | Fonte | Uso |
|---|---|---|
| BRTLibrary (header-only, GPL-3) | `git submodule` | DSP binaural, UPOLS, near-field |
| libmysofa | vcpkg ou submodule | Leitura de arquivos SOFA AES69 |
| FFTW3 (opcional) | vcpkg | Aceleração da convolução (já detectado no CMake) |

---

## Referências Técnicas

| Recurso                | URL                                                                              |
| ---------------------- | -------------------------------------------------------------------------------- |
| BRT Library Docs       | https://grupodiana.github.io/BRT-Documentation/library/                          |
| BRT C++ Examples       | https://github.com/GrupoDiana/BRTLibrary_Examples                                |
| WASAPI Exclusive Mode  | https://learn.microsoft.com/en-us/windows/win32/coreaudio/exclusive-mode-streams |
| OpenTrack UDP Protocol | https://github.com/opentrack/opentrack/wiki/UDP-network-protocol                 |
| SOFA AES69-2022        | https://www.sofaconventions.org/                                                 |
| libmysofa              | https://github.com/hoene/libmysofa                                               |
| Eigen3 Geometry        | https://eigen.tuxfamily.org/dox/group__Geometry__Module.html                     |
