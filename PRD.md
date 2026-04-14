# PRD — Estado Atual do Projeto

## 1. Visão geral

**Nome observado no código:** `Ultra Spatial Audio`  
**Nome do repositório:** `sound-header-tracker`  
**Tipo de produto:** engine nativa em C++ para áudio espacial com rastreamento de cabeça em tempo real  
**Domínio:** sim racing, com foco em uso em monitores triplos e fones de ouvido

O produto recebe áudio multicanal 7.1 do simulador, recebe orientação da cabeça via OpenTrack por UDP e renderiza uma saída binaural estéreo para headphones. O objetivo é manter as fontes sonoras ancoradas no espaço do mundo sem mover a câmera do jogo.

Em termos práticos, o sistema combina duas pipelines:

1. **Tracking:** OpenTrack envia `yaw,pitch,roll` por UDP.
2. **Áudio:** um stream PortAudio captura 7.1, converte para ambisonics de 1ª ordem, rotaciona o campo sonoro pela orientação atual e renderiza estéreo por HRTF.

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

## 4. Usuário-alvo

**Usuário principal:** jogador de sim racing com:

- OpenTrack configurado;
- áudio do simulador roteado para um dispositivo virtual de entrada;
- fones de ouvido como saída final;
- interesse em espacialização sem usar VR.

---

## 5. Escopo funcional atual

### 5.1 Implementado

- leitura de configuração em JSON;
- inicialização de PortAudio;
- enumeração de dispositivos de áudio;
- seleção de dispositivo de entrada e saída por índice;
- listener UDP para receber `yaw,pitch,roll`;
- predição simples de movimento angular;
- codificação de 7.1 para ambisonics de 1ª ordem;
- rotação do campo ambisônico conforme a orientação do usuário;
- renderização binaural por HRTF;
- fallback para dataset HRTF sintético;
- encerramento limpo por `Ctrl-C`;
- suíte básica de testes unitários.

### 5.2 Fora do escopo atual / não implementado de forma completa

- carregamento SOFA real: o método existe, mas hoje cai em fallback sintético;
- pipeline FFT particionada real: a interface menciona FFT, mas a implementação atual usa convolução no domínio do tempo;
- validação efetiva de compatibilidade dos dispositivos antes de abrir o stream;
- uso real de `tracker_host` para bind/restrição de origem;
- uso real de `output_channels` da configuração;
- parametrização dinâmica do número de caixas virtuais;
- UI, persistência de perfis, telemetria de uso ou monitoramento operacional.

---

## 6. Arquitetura funcional atual

### 6.1 Módulos principais

| Módulo | Responsabilidade atual |
|---|---|
| `src/main.cpp` | bootstrap da aplicação, carga de config, inicialização de áudio/tracking/HRTF, loop principal e shutdown |
| `tracking/OpenTrackUDP` | listener UDP em thread separada, armazenamento atômico da última orientação |
| `tracking/MotionPredictor` | estima velocidade angular e projeta orientação futura |
| `audio/AudioEngine` | abre o stream PortAudio e executa a callback em tempo real |
| `audio/Ambisonics` | codifica 7.1 em B-format FOA e aplica rotação |
| `audio/BinauralRenderer` | decodifica FOA em caixas virtuais e aplica HRTF para estéreo |
| `hrtf/HRTFLoader` | carrega HRTF CIPIC, tenta SOFA e gera dataset sintético |
| `dsp/SpatialMath` | matrizes de rotação e utilitários espaciais |
| `dsp/Convolution` | convolução por IR com estado de overlap |
| `audio/DeviceManager` | enumera e imprime dispositivos de áudio |
| `tests/orientation_tests.cpp` | valida orientação, rotações, fila lock-free, predictor, convolution, HRTF, ambisonics e binaural |

### 6.2 Fluxo macro

```text
OpenTrack
  -> UDP "yaw,pitch,roll"
  -> OpenTrackUDP (thread dedicada)
  -> estado atômico de orientação
  -> MotionPredictor
  -> AudioEngine callback

Áudio 7.1 do simulador
  -> PortAudio input stream
  -> Ambisonics (7.1 -> WXYZ)
  -> rotação do campo sonoro
  -> BinauralRenderer
  -> convolução HRTF por caixa virtual
  -> estéreo interleavado
  -> PortAudio output stream
  -> headphones
```

---

## 7. Fluxo de dados detalhado

### 7.1 Fluxo de configuração

1. A aplicação tenta carregar `../config/config.json`, salvo se um caminho for passado por argumento.
2. Se o arquivo não existir, o sistema registra mensagem em `stderr` e usa defaults embutidos.
3. Se houver erro de parse, registra erro e passa a depender dos defaults usados por `json.value(...)`.
4. Os parâmetros carregados alimentam:
   - inicialização do stream de áudio;
   - porta do listener UDP;
   - horizonte de predição;
   - tentativa de carga de HRTF;
   - logs de debug.

### 7.2 Fluxo de tracking

```text
OpenTrack
  -> envia pacote UDP em texto: "yaw,pitch,roll"
  -> OpenTrackUDP::listenerLoop recebe pacote
  -> parse via sscanf
  -> grava yaw/pitch/roll em estado atômico com generation counter
  -> AudioEngine::onAudio lê snapshot consistente
  -> MotionPredictor::update calcula velocidade angular
  -> retorna orientação prevista para compensar latência
```

**Observações do comportamento atual:**

- o listener faz bind em `INADDR_ANY`; o parâmetro `tracker_host` é recebido, mas não influencia o bind;
- o protocolo aceito é estritamente texto CSV com três floats;
- se não houver pacote válido, a última orientação conhecida é mantida;
- se o listener não iniciar, o áudio continua com orientação zerada.

### 7.3 Fluxo de áudio

```text
PortAudio callback
  -> recebe bloco float interleavado 7.1
  -> consulta orientação atual/predita
  -> Ambisonics::process
       -> zera buffer WXYZ
       -> aplica ganhos fixos por caixa 7.1
       -> soma contribuição de cada canal ao B-format
       -> aplica matriz de rotação ambisônica
  -> BinauralRenderer::process
       -> decodifica WXYZ para 8 caixas virtuais
       -> convolui cada caixa com IR esquerda/direita
       -> soma as contribuições
       -> normaliza pelo número de caixas virtuais
  -> escreve saída estéreo interleavada
```

### 7.4 Fluxo de HRTF

1. Se `hrtf_path` estiver preenchido:
   - tenta carregar CIPIC em `hrtf_data.csv`;
   - se falhar, tenta `loadSOFA`;
   - se SOFA falhar, usa dataset sintético.
2. Se `hrtf_path` estiver vazio:
   - usa dataset sintético imediatamente.
3. O `BinauralRenderer` prepara uma convolução esquerda e direita para cada uma das 8 caixas virtuais.
4. A cada bloco de áudio, essas convoluções são reutilizadas.

---

## 8. Jornada operacional atual

### 8.1 Inicialização

1. Registrar handlers para `SIGINT` e `SIGTERM`.
2. Carregar configuração.
3. Inicializar PortAudio.
4. Enumerar dispositivos por `DeviceManager`.
5. Carregar HRTF ou fallback sintético.
6. Criar listener OpenTrack.
7. Criar `MotionPredictor`.
8. Injetar dependências no `AudioEngine`.
9. Abrir stream de áudio.
10. Iniciar stream.
11. Entrar em loop ocioso principal.

### 8.2 Operação contínua

- a callback de áudio faz o processamento crítico em tempo real;
- o loop principal apenas dorme e, se `debug_logging=true`, imprime yaw/pitch/roll medidos e tempo da última callback;
- o tracking roda em thread própria separada da callback.

### 8.3 Encerramento

1. Usuário pressiona `Ctrl-C`.
2. Flag global `gRunning` vira `false`.
3. Loop principal termina.
4. Stream é parado e fechado.
5. Listener UDP é parado.
6. PortAudio é finalizado.

---

## 9. Regras de negócio e regras operacionais atuais

As regras abaixo representam o comportamento efetivo do sistema hoje.

### 9.1 Entrada e saída

1. **A entrada esperada é áudio float multicanal 7.1.**
2. **A saída final é sempre estéreo binaural.**
3. **O stream de saída usa 2 canais independentemente do conteúdo de `output_channels` no JSON.**
4. **O mapeamento de canais 7.1 é fixo:** FL, FR, C, LFE, RL, RR, SL, SR.

### 9.2 Tracking

1. **O protocolo de tracking aceito é `yaw,pitch,roll` em texto, separado por vírgulas.**
2. **A orientação mais recente substitui a anterior; não existe fila de histórico.**
3. **A primeira amostra recebida não gera extrapolação; ela é usada como valor medido.**
4. **A extrapolação passa a existir somente após haver uma amostra anterior válida.**
5. **Se o tracking falhar na inicialização, a engine continua operando com orientação neutra.**

### 9.3 HRTF

1. **Se não houver HRTF externa disponível, o sistema não falha; usa um dataset sintético.**
2. **SOFA não é suportado de fato na build atual; qualquer tentativa cai em fallback sintético.**
3. **As IRs são preparadas por caixa virtual antes da execução em tempo real.**

### 9.4 Tempo real

1. **A callback de áudio foi desenhada para evitar alocação dinâmica, lock e I/O bloqueante.**
2. **Buffers críticos são pré-alocados dentro de `AudioEngine`.**
3. **O bloco máximo suportado por buffers internos é 512 amostras.**
4. **Não há validação explícita impedindo `buffer_size > 512`; essa é uma restrição implícita da implementação.**

### 9.5 Fallbacks e tolerância a falha

1. **Arquivo de configuração ausente não impede execução.**
2. **Erro de parse do JSON não impede execução.**
3. **Falha ao carregar CIPIC ou SOFA não impede execução.**
4. **Falha ao abrir ou iniciar o stream de áudio encerra a aplicação com erro.**

### 9.6 Modelo espacial

1. **O canal W ambisônico não é alterado pela rotação.**
2. **Os canais X, Y e Z são rotacionados pela orientação do listener.**
3. **A renderização binaural usa 8 caixas virtuais em posições fixas de cubo.**
4. **O resultado final é normalizado pelo número de caixas virtuais.**

---

## 10. Configuração atual

Arquivo observado: `config/config.json`

| Chave | Valor default observado | Uso atual |
|---|---:|---|
| `sample_rate` | `48000` | taxa de amostragem do stream |
| `buffer_size` | `64` | frames por callback |
| `tracker_port` | `4242` | porta UDP do listener |
| `tracker_host` | `127.0.0.1` | exibido/logado e passado ao tracker, mas não usado no bind |
| `input_device` | `-1` | índice PortAudio de entrada; `-1` usa default |
| `output_device` | `-1` | índice PortAudio de saída; `-1` usa default |
| `input_channels` | `8` | quantidade de canais de entrada esperada |
| `output_channels` | `2` | presente no JSON, mas ignorado no runtime |
| `prediction_horizon_ms` | `7.0` | horizonte do `MotionPredictor` |
| `hrtf_path` | `""` | caminho para dataset HRTF |
| `debug_logging` | `false` | habilita logs de diagnóstico no loop principal |

---

## 11. Requisitos funcionais atuais do sistema

### RF-01 — Carga de configuração

O sistema deve aceitar um arquivo JSON opcional de configuração e operar com defaults quando o arquivo não existir ou não puder ser interpretado corretamente.

### RF-02 — Captura de orientação

O sistema deve aceitar orientação da cabeça por UDP no formato `yaw,pitch,roll`.

### RF-03 — Predição de orientação

O sistema deve estimar velocidade angular e prever orientação futura para compensar latência da pipeline.

### RF-04 — Conversão espacial

O sistema deve transformar entrada 7.1 em ambisonics de 1ª ordem e aplicar rotação conforme a orientação do usuário.

### RF-05 — Renderização binaural

O sistema deve converter o campo ambisônico rotacionado em saída estéreo binaural para headphones.

### RF-06 — Continuidade operacional

O sistema deve continuar operando mesmo sem tracking ativo e mesmo sem dataset HRTF externo, desde que o stream de áudio possa ser aberto.

### RF-07 — Diagnóstico mínimo

O sistema deve imprimir dispositivos de áudio e, opcionalmente, diagnósticos básicos de orientação e tempo de callback.

---

## 12. Requisitos não funcionais observados

### RNF-01 — Baixa latência

O README posiciona a meta total em **2–5 ms**, apoiada em:

- buffers de 64 samples;
- callback lock-free;
- buffers pré-alocados;
- predição de movimento.

### RNF-02 — Segurança de tempo real

A callback de áudio deve evitar:

- alocação heap;
- mutex;
- chamadas bloqueantes.

### RNF-03 — Portabilidade

O código foi estruturado para Linux/macOS/Windows, com tratamento específico de sockets e dependências via CMake.

### RNF-04 — Build nativa

O projeto depende de:

- C++20;
- Eigen3;
- PortAudio;
- nlohmann/json;
- FFTW3 opcional.

---

## 13. Restrições técnicas importantes

1. O projeto é orientado a **entrada 7.1 fixa**; não há negociação dinâmica de layout.
2. O projeto é orientado a **saída estéreo fixa**.
3. O tamanho máximo de bloco processado pelos buffers estáticos é **512 samples**.
4. A convolução usa buffers locais com limite conservador de extensão em stack.
5. O carregamento de HRTF externa depende de um formato CIPIC simplificado em CSV.
6. O caminho SOFA não representa uma integração funcional completa.

---

## 14. Qualidade, testes e cobertura atual

A suíte em `tests/orientation_tests.cpp` cobre:

- aritmética de `Orientation`;
- conversão por `fromDegrees`;
- ortogonalidade de matriz de rotação;
- preservação do canal W na rotação ambisônica;
- fila lock-free;
- predição básica de movimento;
- convolução com impulso unitário;
- conversão cartesiana para esférica;
- carga do HRTF sintético;
- processamento ambisônico;
- renderização binaural.

Isso indica boa cobertura unitária dos blocos matemáticos e DSP básicos, mas não há testes de integração completos para:

- stream PortAudio real;
- tracking UDP em ambiente real;
- compatibilidade de dispositivos;
- comportamento ponta a ponta com simulador.

---

## 15. Lacunas e inconsistências do estado atual

Esta seção é importante para que o PRD reflita o produto real, não apenas a intenção.

### 15.1 Unidade de orientação inconsistente

`util/Orientation.h` documenta yaw/pitch/roll como **radianos**, mas a execução real usa orientação em **graus** na maior parte da pipeline:

- OpenTrack envia graus;
- `OpenTrackUDP` armazena esses valores sem conversão;
- `MotionPredictor` opera diretamente nesses valores;
- `ambisonicsRotationMatrix` converte `Orientation` assumindo que está em graus.

Na prática, a convenção operacional atual é **graus**, embora os comentários da struct e o helper `fromDegrees()` apontem para radianos.

### 15.2 `tracker_host` não restringe origem

O campo existe na configuração e é impresso no log, mas o socket faz bind em `INADDR_ANY`. Logo, o host configurado não é usado para filtrar ou selecionar a interface de escuta.

### 15.3 `output_channels` é decorativo no estado atual

O JSON contém `output_channels`, porém `AudioEngine::open()` força a saída para `2` canais.

### 15.4 `DeviceManager::validateSelection()` não é usado

O sistema enumera e seleciona dispositivos, mas não valida formalmente se os devices escolhidos suportam o número de canais antes de abrir o stream.

### 15.5 PortAudio é inicializado duas vezes no bootstrap

`main.cpp` chama `Pa_Initialize()` e `DeviceManager::initialise()` também chama `Pa_Initialize()`. Isso não quebra necessariamente o fluxo, mas mostra redundância de ciclo de vida.

### 15.6 Implementação de convolution diverge da interface documentada

O header fala em **overlap-add partitioned FFT convolution**, mas a implementação atual efetiva é um caminho **time-domain** com estado de overlap.

### 15.7 Interpolação HRTF simplificada

O comentário do loader fala em interpolação bilinear entre quatro medições, mas o algoritmo atual mistura apenas os **dois vizinhos mais próximos**.

---

## 16. Dependências externas e ambiente operacional

### 16.1 Dependências de build

- Eigen3
- PortAudio
- nlohmann/json
- FFTW3 opcional

### 16.2 Dependências operacionais

- OpenTrack emitindo UDP
- simulador ou outra fonte fornecendo áudio 7.1
- dispositivo virtual de entrada de áudio, quando aplicável
- fones de ouvido ou saída estéreo física

---

## 17. Critérios de sucesso do produto atual

O produto, no estado atual, pode ser considerado funcional quando:

1. a aplicação inicializa e lista dispositivos;
2. o stream de áudio abre com entrada multicanal e saída estéreo;
3. a orientação de cabeça recebida altera a rotação do campo sonoro;
4. a saída binaural responde em tempo real ao movimento do usuário;
5. a aplicação continua operando com fallback HRTF sintético quando necessário.

---

## 18. Resumo executivo do estado atual

O projeto atual já implementa o **núcleo funcional** da proposta: tracking UDP, predição simples, transformação ambisônica, rotação espacial e renderização binaural estéreo. A base é tecnicamente coerente para um protótipo de baixa latência e possui separação clara entre bootstrap, tracking, DSP, render e testes.

Ao mesmo tempo, o estado atual ainda é de **produto técnico em maturação**, com lacunas de robustez e consistência documental: unidade angular divergente, configuração parcialmente ignorada, SOFA não implementado de fato, validação de device não conectada ao fluxo principal e simplificações na convolução/HRTF.

Esse é, portanto, um PRD do **produto como ele existe hoje**, não do produto idealizado.
