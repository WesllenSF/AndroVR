# Planejamento: Headset VR com Android

Dec 10, 2026 · @Wesllen

## Visão geral e decisões

O app transforma um celular Android comum (Android 8, 3 GB de RAM) num headset no estilo Meta Quest, com sala VR, realidade mista pela câmera, YouTube, apps Android espelhados e jogos do PC via Apollo. É de uso pessoal, sem redistribuição; o GitHub serve só para versionar.

Os princípios são: simples, intuitivo, leve o bastante para aparelhos fracos, e tudo o que pesa (6DoF, profundidade simulada, mãos, driver de PC) é opcional.

| # | Tema | Decisão |
| --- | --- | --- |
| 1 | Hardware | Celular em óculos tipo VRBOX/Cardboard como foco; headsets Android dedicados também suportados |
| 2 | Jogos do PC | Fase 1: tela de cinema via Apollo. Fase 2: módulo opcional para o PC (driver SteamVR); sem ele, usa-se a tela de cinema |
| 3 | Apps Android | Espelhar um app por vez, sem root |
| 4 | Controles | Toque com o celular fora do óculos (vertical, configuração); botão do óculos e joystick Bluetooth/USB dentro dele; mãos como módulo opcional |
| 5 | Aparelho mínimo | Android 8.0, 3 GB de RAM, OpenGL ES 3.0, giroscópio obrigatório; teto de 4 GB para recursos pesados, com aviso em aparelhos de 3 GB; desenvolvimento e testes no Redmi Note 8 |
| 6 | Rastreamento | Padrão 3DoF + 6DoF via ARCore quando houver; nas configurações dá para forçar só 3DoF ou 6DoF, com alerta de consumo |
| 7 | Tecnologia | Nativo: Kotlin + C++, OpenGL ES/Vulkan, Cardboard SDK; assistente de calibração no primeiro uso |
| 8 | Licença | Uso pessoal; GPL-3.0 do Apollo/moonlight-common-c não é problema |
| 9 | Realidade mista | Mesma imagem da câmera nos dois olhos; profundidade simulada opcional nas configurações |
| 10 | YouTube | App oficial espelhado e player próprio embutido (permite vídeo + outro app ao mesmo tempo) |
| 11 | Sala VR | Sala simples com temas, botões Menu, Voltar e Home como um sistema; câmera ou fundo escuro como modo economia |
| 12 | Conexão com o PC | Wi-Fi 2,4 GHz e 5 GHz, e cabo de rede (adaptador USB-C para Ethernet) |
| 13 | Bugs | Arquivo BUGS.md no repositório, cada bug com teste de regressão |

## Requisitos

O primeiro uso termina com a imagem alinhada nos dois olhos; sem isso, nada mais importa.

### Funcionais

1. **Calibração no primeiro uso (assistente)**
   - Imagem de grade com cruz central em cada olho, ajustada só com joystick ou botão.
   - Ajuste separado por olho: deslocamento horizontal e vertical, para as duas imagens se sobreporem numa só (o problema visto no StormVR).
   - Distância entre os olhos (IPD) e distância entre os centros das lentes.
   - Correção da curvatura da lente (coeficientes k1 e k2), para tirar o efeito "abaloado" visto no YouTube VR.
   - Campo de visão e máscara das bordas, para não aparecer onde a imagem começa e termina.
   - Perfis salvos por óculos (começando pelo VRBOX), com exportar/importar em arquivo e leitura do QR code de perfis Cardboard.
   - Recalibração a qualquer momento pelo menu.
2. **Sistema VR**: sala simples com temas; botões Menu, Voltar e Home sempre disponíveis; recentralizar a visão segurando um botão; fundo de câmera ou fundo escuro (modo economia).
3. **Realidade mista**: câmera traseira como fundo, mesma imagem nos dois olhos; profundidade simulada opcional.
4. **Mídia**: player próprio do YouTube numa janela (incluindo vídeos 360° e 3D lado a lado) e app oficial do YouTube espelhado.
5. **Apps Android**: um app espelhado por vez numa janela flutuante, controlado por joystick (cursor) ou toque, sem root.
6. **PC (Apollo)**: parear com PIN, listar apps do PC, jogar na tela de cinema; Wi-Fi 2,4/5 GHz e cabo de rede.
7. **Controles**: toque com o celular fora do óculos (vertical); botão do óculos e joystick dentro dele; mãos como módulo opcional.
8. **Rastreamento**: 3DoF sempre; 6DoF via ARCore quando o aparelho suportar; escolha nas configurações com alerta de consumo.

### Não funcionais

**Regra de memória**: o app base funciona com 3 GB de RAM. Um recurso pode exigir até 4 GB, nunca mais que isso. Num aparelho de 3 GB, ao ligar um recurso desses, o app mostra um aviso antes (ex.: "Este recurso precisa de 4 GB de RAM e pode travar neste aparelho") e deixa o usuário decidir.

- Roda a 60 quadros por segundo estáveis no aparelho mínimo (Android 8, 3 GB, OpenGL ES 3.0, giroscópio).
- Funciona sem internet e sem PC, exceto YouTube e streaming.
- Imagens da câmera ficam só na memória: nunca gravadas nem enviadas.
- Módulos opcionais não pesam no app base: só carregam quando ligados.

## Arquitetura

Um núcleo nativo em C++ recebe as entradas, junta todas as fontes de conteúdo numa cena e desenha uma imagem por olho já corrigida para a lente; a interface e as integrações com o Android ficam em Kotlin.

&#91;embedded content: arquitetura do app · 3 camadas e 2 extensões\]

As caixas tracejadas são módulos opcionais, carregados só quando ligados nas configurações.

| Módulo | Linguagem | Responsabilidade |
| --- | --- | --- |
| Rastreamento | C++ | Fusão de sensores (3DoF); ARCore para 6DoF quando ativo |
| Renderizador estéreo | C++ (OpenGL ES 3.0, Vulkan opcional) | Desenha a cena duas vezes ou com multiview |
| Calibração e distorção | C++ (Cardboard SDK) | Aplica o perfil do óculos: deslocamento por olho, IPD, k1/k2, bordas |
| Compositor de janelas | C++ | Posiciona janelas (YouTube, app espelhado, cinema) na sala |
| Interface e menus | Kotlin | Menus, configurações, assistente de calibração, teclado virtual |
| Fontes de vídeo | Kotlin + C++ | Câmera (Camera2), espelhamento (captura de tela), player, MediaCodec |
| Cliente Apollo | C++ (moonlight-common-c) | Pareamento, streaming, controle |

## Integração com o Apollo

O [Apollo](https://github.com/WesllenSF/Apollo) transmite uma tela 2D do PC e não recebe a posição da cabeça, então a fase 1 usa a tela de cinema e o VR de verdade depende de um módulo opcional no PC.

### Fase 1: tela de cinema (sem instalar nada além do Apollo)

- O Apollo é um servidor de streaming (derivado do Sunshine, GPL-3.0) feito para o cliente Artemis/Moonlight. Ele cria um monitor virtual (SudoVDA, só no Windows) com a resolução e a taxa pedidas pelo cliente.
- O app reaproveita a biblioteca [moonlight-common-c](https://github.com/ClassicOldSong/moonlight-common-c), a mesma do Artemis, compilada em C++ pelo NDK: pareamento por PIN, controle, áudio e vídeo.
- O vídeo (H.264 ou HEVC) é decodificado pelo hardware (MediaCodec) direto numa textura, sem cópia, e desenhado na tela de cinema da sala VR.
- O joystick conectado ao celular é repassado ao PC como controle de jogo.
- Permissões: o primeiro cliente pareado recebe acesso total; os outros só veem a lista de apps até receberem permissão no painel web do Apollo.
- Resolução pedida por perfil: 720p a 60 Hz no aparelho mínimo, 1080p a 60 Hz nos melhores.

### Fase 2: módulo PC opcional (VR de verdade)

- Um driver SteamVR (OpenVR) instalado no PC se apresenta como headset.
- O celular manda a posição da cabeça ao driver por um canal UDP próprio; o driver entrega ao SteamVR.
- O SteamVR desenha a imagem lado a lado no monitor virtual do Apollo, que a transmite como hoje; o app mostra em tela cheia, sem a sala.
- O app aplica reprojeção (corrige a imagem com o movimento mais recente da cabeça) para esconder o atraso da rede.
- Este caminho precisa de um protótipo antes de ser prometido: o atraso total pode ficar alto demais para jogos rápidos.

### Rede

| Conexão | Uso | Limite sugerido |
| --- | --- | --- |
| Cabo de rede (adaptador USB-C para Ethernet) | Melhor opção, menor atraso | Até 50 Mbps |
| Wi-Fi 5 GHz | Recomendado sem cabo | Até 30 Mbps |
| Wi-Fi 2,4 GHz | Funciona, com aviso de atraso e interferência | Até 10 Mbps, 720p |

Os limites são pontos de partida, ajustados após medir nos aparelhos reais.

## Metas de desempenho

A meta principal é 60 quadros por segundo estáveis no aparelho mínimo; todas as outras cedem a ela. Os números são metas iniciais, confirmadas com medição na fase 0.

| Métrica | Aparelho mínimo | Aparelho bom |
| --- | --- | --- |
| Quadros por segundo na sala VR | 60 estáveis | 60 a 90 (conforme a tela) |
| Atraso movimento da cabeça até a imagem (local) | menos de 30 ms | menos de 20 ms |
| Atraso do streaming do PC (cabo ou 5 GHz) | menos de 60 ms | menos de 40 ms |
| Abertura do app até a sala | menos de 3 s | menos de 2 s |
| Memória usada pelo app base | menos de 350 MB | menos de 500 MB |
| Tamanho do app base (sem módulos) | menos de 40 MB | menos de 40 MB |

### Como chegar lá

- **Perfis automáticos**: um teste rápido no primeiro uso escolhe Economia, Equilibrado ou Qualidade; o usuário pode trocar.
- **Resolução de renderização ajustável** (ex.: 70% a 100% da tela) e redução de qualidade nas bordas da lente, onde o olho não vê nitidez mesmo.
- **Multiview** (os dois olhos numa passada) quando o aparelho suportar.
- **Vídeo sem cópia**: câmera, YouTube, app espelhado e streaming vão direto para texturas da GPU.
- **Reprojeção**: a imagem é corrigida com a leitura mais recente do giroscópio pouco antes de ir para a tela.
- **Calor e bateria**: o app lê o estado térmico do Android e baixa a resolução e a taxa antes de o sistema derrubar o desempenho; o fundo escuro é o modo economia.
- **Painel de diagnóstico** opcional com quadros por segundo, temperatura, bateria e atraso da rede.

### Aparelho de referência: Redmi Note 8

O desenvolvimento começa no Xiaomi Redmi Note 8, e as metas acima são medidas primeiro nele. Ele atende a todos os requisitos mínimos; as limitações que mudam o plano são o Android 11 como última versão, a MIUI fechando apps em segundo plano e o ARCore ainda não confirmado.

| Item | Redmi Note 8 | O que muda no app |
| --- | --- | --- |
| Processador e GPU | Snapdragon 665, Adreno 610 | 60 quadros na sala é realista; começar no perfil Equilibrado e medir |
| Tela | 6,3", IPS LCD, 2340 × 1080 | Cerca de 1170 × 1080 por olho; LCD deixa mais rastro no movimento que OLED, então reprojeção e quadros estáveis pesam mais |
| Memória | 3, 4 ou 6 GB, conforme a versão | A versão usada é a de 4 GB: bate com o teto de memória; o app base deve ser medido abaixo de 3 GB nele |
| Android | Lançado com 9, atualiza até 11 (MIUI 12.5) | Sem a escolha de um app só na captura (isso é do Android 14); a captura é da tela inteira. Pedir para tirar o app da otimização de bateria e liberar a inicialização automática da MIUI |
| Wi-Fi | 802.11ac, 2,4 e 5 GHz | 5 GHz funciona |
| USB | USB-C 2.0 com OTG | Adaptador USB-C para Ethernet e joystick por cabo funcionam; preferir adaptador com entrada de carga para não descarregar jogando |
| Sensores | Giroscópio, acelerômetro, bússola | 3DoF garantido |
| Câmera | 48 MP principal, 8 MP ultra-wide de 120° | Realidade mista em 720p ou 1080p a 30 ou 60 qps, nunca 48 MP; a câmera fica no canto do aparelho, então a calibração ganha um ajuste de deslocamento da imagem da câmera; testar se a MIUI libera a ultra-wide para outros apps (campo de visão maior) |
| ARCore (6DoF) | Não confirmado; o Note 8 Pro recebeu suporte | Verificar na fase 0 se o "Google Play Services para RA" instala; se não, 6DoF fica indisponível nele e o padrão é 3DoF |

Fonte: [ficha do Redmi Note 8 na GSMArena](https://m.gsmarena.com/xiaomi_redmi_note_8-9814.php); [ARCore no Note 8 Pro](https://piunikaweb.com/2020/04/06/xiaomi-redmi-note-8-pro-google-arcore-google-play-service-for-ar-support-arrives/).

### Aparelho secundário: Galaxy S20 FE

O Galaxy S20 FE é usado quando o Redmi não estiver à mão. Ele é bem mais forte, então serve para desenvolver funcionalidades, mas as metas de desempenho só valem quando medidas no Redmi Note 8: algo fluido no S20 FE pode travar no Redmi.

| Item | Galaxy S20 FE | O que muda no app |
| --- | --- | --- |
| Processador e GPU | Exynos 990 (Mali-G77) ou Snapdragon 865 (Adreno 650), conforme a versão | Conferir qual é o seu; drivers de GPU e decodificador de vídeo diferem, então um bug de vídeo pode aparecer só num deles |
| Tela | 6,5", Super AMOLED, 2400 × 1080, até 120 Hz | Travar em 60 Hz para comparar com o Redmi; 120 Hz fica como extra. AMOLED deixa menos rastro no movimento |
| Calibração | Tela maior que a do Redmi | Perfil de calibração separado para cada combinação de celular e óculos |
| Android | Lançado com 10, atualiza até 13 (One UI 5.1) | Captura de tela inteira (a escolha de um app só é do Android 14); a One UI também restringe apps em segundo plano |
| Memória | 6 GB (versão usada) | Acima do teto de 4 GB, então não serve para testar falta de memória nem o aviso de 3 GB |
| Wi-Fi | Wi-Fi 6, 2,4 e 5 GHz | Streaming mais estável que no Redmi |
| USB | USB-C 3.2 com OTG | Cabo de rede e joystick funcionam |
| Câmera | 12 MP principal, ultra-wide de 123° | Mesma regra: realidade mista em 720p ou 1080p |
| ARCore (6DoF) | A confirmar | Verificar na fase 0, como no Redmi |

Fonte: [ficha do Galaxy S20 FE na GSMArena](https://m.gsmarena.com/samsung_galaxy_s20_fe-10428.php).

## Pontos não abordados e sugestões

Os pontos abaixo não estavam no pedido original, mas evitam enjoo, acidentes e frustrações com limites do Android.

### Conforto e enjoo

- Reprojeção sempre ligada e 60 quadros estáveis valem mais que gráficos bonitos.
- Recentralizar a visão segurando um botão; o giroscópio desvia com o tempo em celulares baratos.
- Lembrete de pausa configurável (ex.: a cada 30 minutos) e modo sentado.
- Movimento artificial na sala sempre por teleporte ou com vinheta, nunca deslizando.

### Segurança física

- Em 3DoF o app não sabe se você andou: tocar duas vezes no óculos (detectado pelo acelerômetro) ou um botão abre a câmera na hora.
- Movimento brusco do corpo também mostra a câmera por alguns segundos.

### Privacidade da câmera

- Imagens só na memória, nunca gravadas nem enviadas; ícone visível enquanto a câmera está ligada.
- A câmera desliga sozinha quando nada a usa (fundo escuro, sala sem realidade mista).

### Limitações do Android para apps em janela

- O espelhamento usa a captura de tela do Android, que pede autorização a cada sessão; no Android 14 ou mais novo dá para escolher só um app (no Redmi Note 8, que vai até o Android 11, a captura é da tela inteira).
- Para clicar no app espelhado, o app usa um serviço de acessibilidade que simula toques; precisa ser ativado uma vez nas configurações.
- Apps protegidos (bancos, Netflix e outros com proteção de conteúdo) aparecem pretos na captura: não há como contornar sem root.
- O app espelhado fica ativo na tela real do celular, então só um por vez, como decidido.

### Áudio

- Fone Bluetooth atrasa o som em cerca de 150 a 250 ms: ajuste de sincronia de áudio nas configurações; fone com fio é o recomendado para jogos.

### Usabilidade

- Teclado virtual controlável por joystick e ditado por voz do Android para digitar.
- Notificações e chamadas aparecem como aviso dentro do VR.
- Captura de tela e gravação do que se vê, para registrar bugs.

### Acessibilidade

- Tamanho de texto, alto contraste e modos para daltonismo nos menus.
- Modo de um olho só (imagem igual nos dois lados) para quem não enxerga em 3D.
- Leitura em voz dos menus, porque o leitor de tela do Android não funciona dentro do VR.

### Módulo de mãos (opcional)

- Usa o MediaPipe na mesma imagem da câmera; só liberado em aparelhos que passarem no teste de desempenho.

## Política de qualidade: bugs e testes de regressão

Todo bug encontrado é documentado no arquivo BUGS.md do repositório e ganha um teste de regressão; um bug só é marcado como corrigido quando esse teste existe e passa.

### Regras

1. Achou um bug: registra no BUGS.md antes de corrigir, com os passos para reproduzir.
2. Escreve o teste que reproduz o bug e confirma que ele falha.
3. Corrige; o teste passa a passar. O commit da correção cita o ID do bug (ex.: `BUG-012`).
4. O teste nunca é apagado nem desligado: se o bug voltar, o teste avisa.
5. Antes de cada versão, roda a suíte de regressão inteira: testes automáticos e a lista de testes manuais.

### Tipos de teste

| Tipo | O que cobre | Onde roda |
| --- | --- | --- |
| Unitário (Kotlin e C++) | Cálculos de calibração, distorção, perfis, protocolo | No PC, a cada commit (GitHub Actions) |
| Instrumentado | Câmera, decodificador de vídeo, espelhamento, joystick | No celular, antes de cada versão |
| Imagem de referência | A imagem gerada para cada olho com um perfil conhecido é comparada com uma imagem salva | No PC e no celular |
| Manual no óculos | O que só se vê com o óculos no rosto (alinhamento, conforto, enjoo) | Lista em `docs/testes-manuais.md`, item por bug |

Os testes rodam no Redmi Note 8 (aparelho de referência, 4 GB) e no Galaxy S20 FE (secundário); metas de desempenho só contam quando medidas no Redmi. Cada registro do BUGS.md diz em qual aparelho o bug apareceu.

### Modelo de registro no BUGS.md

```markdown
## BUG-012: imagens dos dois olhos não se sobrepõem no VRBOX
- Data: 2027-02-03
- Aparelho / Android: Moto G (Android 9), óculos VRBOX
- Passos: abrir o app, concluir a calibração, entrar na sala
- Esperado: uma imagem só, nítida
- Obtido: imagem do olho direito 12 px acima
- Causa: deslocamento vertical do perfil não era salvo
- Correção: commit a1b2c3d
- Teste de regressão: PerfilCalibracaoTest.salvaDeslocamentoVertical
- Teste manual: docs/testes-manuais.md#bug-012
- Status: corrigido
```

## Roadmap

O projeto anda em seis fases curtas; cada uma deixa o app utilizável e só termina quando passa no seu portão e na suíte de regressão.

&#91;embedded content: roadmap · 6 fases com portões\]

A calibração vem antes de tudo porque todas as outras fases dependem de uma imagem confortável; o VR de verdade do PC fica por último, como protótipo, porque é o item mais incerto. As datas ficam em aberto até medir o ritmo da fase 0.

## Riscos e mitigações

O maior risco é o aparelho mínimo não segurar 60 quadros com câmera ou vídeo ligados; por isso ele é testado desde a fase 0.

| Risco | Impacto | Mitigação |
| --- | --- | --- |
| Aparelho fraco não mantém 60 quadros | Enjoo, app inutilizável | Perfis automáticos, resolução ajustável, fundo escuro, medir desde a fase 0 |
| Superaquecimento em sessões longas | Queda de desempenho, bateria | Leitura do estado térmico e redução antecipada de qualidade |
| Giroscópio barato com desvio | Imagem gira sozinha | Fusão de sensores do Android, recentralizar com um botão |
| Atraso alto no VR de verdade do PC (fase 2) | Enjoo em jogos rápidos | Protótipo antes de investir; reprojeção; cabo de rede |
| Wi-Fi 2,4 GHz congestionado | Travadas no streaming | Aviso, limite de 10 Mbps e 720p, sugestão de 5 GHz ou cabo |
| Mudanças do Android na captura de tela e na acessibilidade | Espelhamento para de funcionar numa versão nova | Testes instrumentados por versão do Android; registro no BUGS.md |
| Apps protegidos aparecem pretos | Alguns apps não funcionam em janela | Documentar como limitação conhecida |
| Cada óculos tem lentes diferentes | Imagem distorcida ou desalinhada | Assistente de calibração e perfis por óculos |
| ARCore indisponível em muitos aparelhos fracos | Sem 6DoF | 3DoF como padrão; 6DoF só quando suportado |
| Escopo grande para uma pessoa | Projeto não termina | Fases curtas, cada uma utilizável sozinha |

## Resumo das sugestões principais

- **Calibração por olho primeiro**: é o que separa este app do YouTube VR e do StormVR.
- **60 quadros estáveis acima de tudo**, com reprojeção, perfis automáticos e controle de temperatura.
- **Segurança**: toque duplo no óculos abre a câmera na hora, e as imagens da câmera nunca saem da memória.
- **Expectativa realista com o Android**: um app espelhado por vez, autorização a cada sessão, apps protegidos pretos.
- **VR de verdade do PC só depois de um protótipo** medir o atraso; a tela de cinema já entrega valor na fase 4.
- **Conforto**: recentralizar com um botão, lembrete de pausa e ajuste de atraso do áudio Bluetooth.
- **Todo bug vai para o BUGS.md com teste de regressão**, e a suíte inteira roda antes de cada versão.
