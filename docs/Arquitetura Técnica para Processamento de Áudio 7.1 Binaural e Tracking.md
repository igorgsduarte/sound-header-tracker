Para detalhar o seu plano de desenvolvimento, estruturamos a aplicação em quatro pilares técnicos: **Captura de Áudio (I/O)**, **Comunicação UDP (Tracking)**, **Motor de Processamento (BRT)** e **Otimização de Latência**.

Abaixo está o detalhamento técnico e as fontes de documentação para cada etapa:

## Captura e Saída de Áudio (PortAudio + WASAPI)

A aplicação deve atuar como um "escritor de áudio". Ela captura o som 7.1 que sai do jogo e envia os 2 canais processados para o fone de ouvido.

- **Captura via Loopback:** No Windows, você utilizará o modo **WASAPI Loopback** para capturar a saída de áudio do sistema (ou do jogo específico) sem a necessidade de cabos virtuais externos.
- **Saída de Baixa Latência:** O PortAudio deve ser configurado para usar o **Modo Exclusivo WASAPI**, que ignora o mixer do Windows e reduz drasticamente o atraso.
- **Configuração de Canais:** Abra um stream com 8 canais de entrada (7.1) e 2 canais de saída (Binaural).

**Fontes de Documentação:**

- [PortAudio API Overview](https://www.google.com/url?sa=E&q=http%3A%2F%2Fwww.portaudio.com%2Fdocs%2Fv19-doxydoc%2Findex.html): Documentação oficial para gerenciar Host APIs, Streams e Callbacks.
- [IAudioClient (Microsoft Learn)](https://www.google.com/url?sa=E&q=https%3A%2F%2Flearn.microsoft.com%2Fen-us%2Fwindows%2Fwin32%2Fcoreaudio%2Fexclusive-mode-streams): Detalhes sobre fluxos em Modo Exclusivo e como o WASAPI lida com buffers.

## Receptor de Rastreamento (OpenTrack via UDP)

Você precisa implementar um socket UDP que escute continuamente os dados vindos do OpenTrack.

- **Formato de Dados:** O OpenTrack envia pacotes binários brutos de **48 bytes**.
- **Estrutura do Pacote:** O pacote contém 6 valores `double` (float 64-bit). Para monitores fixos, os campos cruciais são: **Yaw, Pitch e Roll**.
- **Lógica de Sincronia:** Como o OpenTrack envia dados a cerca de 50-60Hz e o áudio processa frames a cada 2-5ms (dependendo do seu buffer), você deve manter o valor de orientação mais recente em uma variável atômica para ser lido pelo callback de áudio.

**Fontes de Documentação:**

- [OpenTrack UDP Protocol](https://www.google.com/url?sa=E&q=https%3A%2F%2Fgithub.com%2Fopentrack%2Fopentrack%2Fwiki%2FUDP-network-protocol): Detalha a ordem dos bytes e os intervalos de valores para X, Y, Z e as rotações.

## Motor de Renderização (BRT Library)

Esta é a "inteligência" da aplicação, onde os 8 canais do jogo se tornam objetos espaciais.

- **Cena Sonora Fixa:** Configure 8 objetos `Source Model` na BRT, representando a disposição física de um sistema 7.1 (ex: canais frontais a +/- 30°, surround a +/- 90°, traseiros a +/- 150°).
- **Ouvinte Dinâmico:** Em vez de mover as fontes, você atualizará a orientação do `Listener Model` usando os dados de Yaw, Pitch e Roll capturados do UDP.
- **Convolução UPOLS:** A BRT usará a técnica de convolução particionada para garantir que, mesmo quando você vira a cabeça rapidamente, o som responda sem estalos ou falhas.
- **Recursos (SOFA):** Você deve carregar arquivos no padrão **AES69-2022 (SOFA)** que contenham as HRTFs (funções de transferência que simulam a orelha humana).

**Fontes de Documentação:**

- [BRT Documentation](https://www.google.com/url?sa=E&q=https%3A%2F%2Fgrupodiana.github.io%2FBRT-Documentation%2F): Guia completo sobre a arquitetura da biblioteca, modelos de fonte e ouvinte, e integração em C++.
- [3DTI Toolkit Paper (Base da BRT)](https://www.google.com/url?sa=E&q=https%3A%2F%2Fdoi.org%2F10.1371%2Fjournal.pone.0211899): Artigo científico que detalha os algoritmos de interpolação e tratamento de ITD que foram migrados para a BRT.

## Plano de Implementação e Otimização

Para garantir que o iRacing não sofra com latência sonora:

1. **Thread de Áudio de Alta Prioridade:** Use o serviço **MMCSS (Multimedia Class Scheduler Service)** do Windows com o nome de tarefa **"Pro Audio"** para garantir que o processo de áudio não seja interrompido pelo sistema.
2. **Tamanho do Buffer:** Configure o PortAudio para um `frameSize` entre **128 e 256 amostras** (aproximadamente 2.9ms a 5.8ms em 44.1kHz).
3. **Compensação de Transição:** A BRT gerencia automaticamente o "stretching/squeezing" do áudio durante a rotação da cabeça para evitar artefatos de fase (efeito pente).

**Links Úteis para Código Base:**

- [Exemplos de Implementação C++ (3DTI/BRT)](https://www.google.com/url?sa=E&q=https%3A%2F%2Fgithub.com%2F3DTune-In%2F3dti_AudioToolkit_Examples): Código de referência para inicializar a biblioteca e processar buffers.
- [Repositório Principal da BRTLibrary](https://www.google.com/url?sa=E&q=https%3A%2F%2Fgithub.com%2FGrupoDiana%2FBRTLibrary): Onde você encontrará as classes `MtxConvMaster` e os leitores de SOFA.