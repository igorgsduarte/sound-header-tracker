# Plano de Evolucao — sound-header-tracker

## Problema

Transformar a engine atual, hoje focada em sim racing e operada por CLI/config JSON, em um aplicativo desktop com interface grafica, onboarding guiado, validacao de dependencias na abertura e dois modos de uso claramente distintos:

- **Music**: experiencia centrada no usuario, com configuracao simples e foco em conforto/qualidade.
- **Games**: experiencia orientada a espacializacao com tracking, roteamento por device virtual e presets por jogo.

## Estado atual observado

- O projeto atual e uma base nativa em **C++20** com **PortAudio**, **OpenTrack via UDP**, **MotionPredictor**, **Ambisonics** e **BinauralRenderer**.
- O core atual ja resolve o caso principal de sim racing: entrada 7.1, tracking de cabeca e saida binaural estereo.
- A aplicacao ainda e **CLI-first**, com configuracao em `config/config.json` e sem GUI, perfis, onboarding, instalador ou persistencia de estado do usuario.
- O PRD atual documenta lacunas tecnicas que afetam a evolucao do produto:
  - unidade angular inconsistente;
  - dupla inicializacao do PortAudio no bootstrap;
  - validacao de devices existente, mas fora do fluxo principal;
  - `tracker_host` e `output_channels` parcialmente decorativos;
  - suporte SOFA ainda incompleto;
  - pipeline atual rigida e especializada em 7.1 -> binaural.

## Direcao proposta

### 1. Reestruturar o produto em camadas

- **Core engine**: audio, tracking, DSP e renderizacao em tempo real.
- **Application services**: configuracao, perfis, validacao de dependencias, diagnostico, integracao com sistema operacional.
- **Desktop UI**: splash/validation, setup wizard, dashboard, configuracoes, status e perfis.

Essa separacao preserva a seguranca de tempo real do core e evita acoplamento da GUI com a callback de audio.

### 2. Introduzir modos de operacao formais

Criar um `OperatingMode` com contratos e comportamentos distintos:

- **GameMode**
  - tracking ativo;
  - audio world-locked;
  - entrada multicanal/virtual device;
  - presets por titulo (ex.: iRacing, Assetto Corsa Competizione);
  - calibracao e diagnostico de latencia/tracking.
- **MusicMode**
  - experiencia head-locked/head-centered por padrao;
  - configuracao mais simples;
  - foco em output device, conforto e processamento opcional;
  - tracking opcional ou desabilitado por default.

### 3. Criar startup guiado

Ao abrir o app, a experiencia deve seguir este fluxo:

1. **Splash/Validation Screen**
2. **Guided Setup** se faltar dependencia critica
3. **Dashboard principal** se o ambiente estiver pronto

## Fases de implementacao

### Fase 1 — Fundacao e estabilizacao do core

Objetivo: preparar a base atual para suportar produto desktop e multiplos modos sem fragilizar a pipeline de tempo real.

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F1-01` | Inventariar o contrato real do runtime | Revisar `main.cpp`, `config/config.json`, `AudioEngine`, `DeviceManager` e `OpenTrackUDP` para documentar o que hoje e obrigatorio, opcional, ignorado ou inconsistente. |
| `F1-02` | Normalizar a unidade de orientacao | Escolher e consolidar a convencao oficial de yaw/pitch/roll em todo o projeto, alinhando comments, helpers, predictor, tracking, DSP e testes. |
| `F1-03` | Unificar o lifecycle do PortAudio | Criar um ponto unico de inicializacao/finalizacao para eliminar a dupla inicializacao entre `main` e `DeviceManager`. |
| `F1-04` | Conectar validacao real de devices | Fazer `DeviceManager::validateSelection()` participar do bootstrap antes de abrir stream, com erros acionaveis para GUI e CLI. |
| `F1-05` | Endurecer limites de runtime | Validar `buffer_size`, numero de canais e outras pre-condicoes implicitas hoje escondidas na implementacao. |
| `F1-06` | Reestruturar configuracao | Separar config tecnica do engine, preferencias de interface e perfis do usuario; preparar versionamento/migration. |
| `F1-07` | Modelar `DependencyValidator` | Criar a estrutura de checks, resultados, severidades e mensagens que sera reutilizada pela splash, wizard e safe mode. |
| `F1-08` | Decidir stack da GUI Windows | Escolher a stack da interface considerando integracao com C++, fluidez, manutencao, instalador e alinhamento com padroes do Windows. |

### Fase 2 — Arquitetura de modos e perfis

Objetivo: deixar de ter uma unica pipeline fixa e passar a ter comportamentos por dominio.

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F2-01` | Definir `OperatingMode` | Formalizar `Music` e `Games` como modos de produto, cada um com regras, capacidades, defaults e dependencias proprias. |
| `F2-02` | Definir o modelo de perfis | Criar entidades como `AppProfile`, `AudioRoutingProfile`, `TrackerProfile` e `PresetProfile`, pensando em persistencia e restauracao segura. |
| `F2-03` | Extrair a pipeline atual para `GameModePipeline` | Tirar o fluxo atual de sim racing do bootstrap generico e colocá-lo em uma camada explicita de modo de jogo. |
| `F2-04` | Projetar `MusicModePipeline` | Definir um caminho de audio mais simples, sem exigir tracker ou input multicanal, mas preservando espaco para processamento opcional. |
| `F2-05` | Declarar capabilities por modo | Registrar por modo quais devices, canais, checks e servicos sao obrigatorios, opcionais ou proibidos. |
| `F2-06` | Definir matriz de presets | Planejar presets por titulo de jogo, por estilo de escuta e por finalidade (competitive, comfort, reference etc.). |
| `F2-07` | Criar contratos de servicos para a GUI | Padronizar como a interface consulta status, inicia validacoes, troca devices, salva perfis e aplica presets sem tocar no core em tempo real. |

### Fase 3 — Shell desktop e UX principal

Objetivo: sair de CLI/config JSON e passar a ter produto utilizavel por usuario final.

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F3-01` | Desenhar a state machine de abertura | Definir os estados `splash -> validation -> guided setup -> dashboard -> safe mode` e as transicoes entre eles. |
| `F3-02` | Implementar Splash/Validation Screen | Exibir checklist de readiness, progresso, erros bloqueantes e recomendacoes antes de liberar o dashboard. |
| `F3-03` | Implementar Guided Setup Wizard | Criar um fluxo guiado com instrucoes, downloads e passos de configuracao para tracker, device virtual e assets opcionais. |
| `F3-04` | Construir dashboard principal | Exibir selecao de modo, devices, preset ativo, health do engine, tracker e dependencia operacional em uma tela unica. |
| `F3-05` | Separar settings por contexto | Criar sessoes de configuracao distintas para `Music`, `Games`, devices, tracking, audio e diagnosticos. |
| `F3-06` | Criar UX de devices e preview | Permitir enumerar, testar e validar input/output devices com feedback claro antes de aplicar mudancas. |
| `F3-07` | Implementar persistencia de perfil na UX | Carregar ultimo perfil valido, salvar alteracoes e oferecer restauracao segura se algo quebrar no startup. |

### Fase 4 — Experiencia especializada por tipo

#### Music

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F4-M1` | Definir a proposta sonora do modo Music | Confirmar como o audio deve se comportar no modo musica: head-locked, centrado no usuario e sem depender de tracking por padrao. |
| `F4-M2` | Implementar roteamento simplificado | Tratar o modo Music como output-first, com foco em escolha de device e pipeline menos friccional que a de Games. |
| `F4-M3` | Criar presets de escuta | Entregar perfis como comfort, reference, cinematic e binaural enhancement. |
| `F4-M4` | Implementar controles de comparacao | Adicionar bypass e A/B rapido para o usuario perceber o efeito dos processamentos. |
| `F4-M5` | Criar validacao dedicada do modo Music | Garantir que o app nao exija tracker ou virtual device quando o usuario estiver apenas ouvindo musica. |

#### Games

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F4-G1` | Formalizar requisitos do modo Games | Definir claramente as dependencias de tracking, device virtual, layout de canais e readiness minima para entrar no modo. |
| `F4-G2` | Implementar onboarding por jogo | Criar guias iniciais para **iRacing** e **Assetto Corsa Competizione**, com passos especificos de configuracao. |
| `F4-G3` | Criar configuracao de tracking na UX | Expor calibration, prediction horizon, smoothing e sensibilidade de forma amigavel ao usuario. |
| `F4-G4` | Implementar validacao de device virtual | Detectar se a rota de captura esta pronta e orientar o usuario quando houver configuracao ausente ou invalida. |
| `F4-G5` | Adicionar preflight da sessao | Rodar teste de canais, tracker e pipeline antes de iniciar uma sessao de jogo. |
| `F4-G6` | Entregar presets por titulo | Salvar defaults especificos para iRacing e ACC, com espaco para novos jogos no futuro. |

### Fase 5 — Qualidade, observabilidade e distribuicao

| ID | Tarefa | Contexto de execucao |
|---|---|---|
| `F5-01` | Expandir cobertura de testes | Adicionar testes para services, perfis, validacao de dependencias e migracao de configuracao. |
| `F5-02` | Criar smoke tests de bootstrap | Cobrir os caminhos de abertura: sucesso, dependencia ausente, safe mode e configuracao invalida. |
| `F5-03` | Estruturar logging e diagnostico | Criar uma camada de logs e health events que alimente tanto debug tecnico quanto feedback para a interface. |
| `F5-04` | Implementar safe mode | Permitir abrir o app em modo reduzido quando faltarem dependencias ou quando o ultimo perfil falhar. |
| `F5-05` | Definir empacotamento Windows | Planejar instalador, prerequisitos, verificacao pos-instalacao e caminhos de atualizacao para o ecossistema Windows. |
| `F5-06` | Planejar migracao futura | Deixar preparadas as bases para updates de schema, novos modos e eventual expansao para outras plataformas. |

## Sugestoes adicionais de features

- perfis por app/jogo;
- auto-deteccao do processo em foco para trocar modo/preset;
- teste de device por canal com feedback visual;
- wizard de calibracao de head tracking;
- painel de latencia/health em tempo real;
- tray mode e start with OS;
- export/import de perfis;
- modo demo sem tracker;
- restauracao automatica da ultima configuracao valida;
- biblioteca de presets "cinematic", "competitive", "reference" e "comfort";
- hotkeys para alternar modo/preset sem abrir a janela principal.

## Recomendacoes de arquitetura de produto

- A interface da **v1** deve ser **Windows-first**, com shell, onboarding e instalacao pensados para o ecossistema Windows.
- A GUI deve usar componentes e comportamento alinhados ao sistema operacional, evitando uma interface excessivamente customizada.
- O core deve continuar modular para preservar portabilidade futura, mas a camada de produto pode otimizar a experiencia inicial para Windows.
- Isso favorece uma stack de UI com boa integracao com C++ e com o ambiente Windows, alem de instalacao/guias coerentes com esse sistema.
- O ideal e escolher uma stack de UI que preserve:
  - integracao com C++;
  - persistencia local simples;
  - views fluidas;
  - facil manutencao do dashboard e do wizard;
  - possibilidade futura de expansao multiplataforma.

## Backlog inicial detalhado

### Prioridade alta

- `F1-02` Normalizar unidade de orientacao
- `F1-03` Unificar lifecycle do PortAudio
- `F1-04` Conectar validacao real de devices
- `F1-07` Modelar `DependencyValidator`
- `F2-01` Definir `OperatingMode`
- `F2-03` Extrair `GameModePipeline`
- `F3-01` Desenhar a state machine de abertura
- `F3-02` Implementar Splash/Validation Screen

### Prioridade media

- `F2-02` Definir modelo de perfis
- `F2-04` Projetar `MusicModePipeline`
- `F3-03` Implementar Guided Setup Wizard
- `F3-04` Construir dashboard principal
- `F4-M2` Implementar roteamento simplificado do modo Music
- `F4-G3` Criar configuracao de tracking na UX
- `F4-G5` Adicionar preflight da sessao

### Prioridade de fechamento

- `F5-01` Expandir cobertura de testes
- `F5-03` Estruturar logging e diagnostico
- `F5-04` Implementar safe mode
- `F5-05` Definir empacotamento Windows

## Notas e pontos a confirmar

- Assumicao atual: **MusicMode** deve ser head-locked/head-centered por padrao e nao exigir tracking.
- Confirmado: a interface da **v1** sera **Windows-first**, mantendo o core preparado para futura expansao multiplataforma.
- A escolha da stack de GUI deve acontecer logo no inicio da implementacao, porque impacta shell, instalador, onboarding e integracao com o sistema operacional.
