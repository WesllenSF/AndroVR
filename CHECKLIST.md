# Checklist de desenvolvimento — AndroVR

Baseado em `docs/PLANEJAMENTO.md`. Cada fase deixa o app utilizável e só
termina quando passa no **portão** e na **suíte de regressão**. Marque `[x]` ao concluir.

Legenda: `[ ]` pendente · `[x]` concluído · `[~]` em andamento · `[-]` descartado (com motivo)
Aparelhos: **R** = Redmi Note 8 (referência, 4 GB) · **S** = Galaxy S20 FE (secundário).
Metas de desempenho só contam quando medidas no **R**.

---

## Fase 0 — Fundação e medição

Objetivo: projeto compilando (Kotlin + C++), imagem estéreo simples a 60 qps no Redmi e números
reais medidos para confirmar as metas.

### 0.1 Repositório e organização
- [x] 0.1.1 Criar repositório git próprio na pasta do projeto (hoje a pasta está dentro de um git da pasta do usuário, sem commits)
- [x] 0.1.2 Definir nome do pacote (applicationId) e nome do app — AndroVR / `com.androvr`
- [x] 0.1.3 `.gitignore` (Gradle, Android Studio, `local.properties`, builds nativos, chaves)
- [x] 0.1.4 Mover o planejamento para `docs/PLANEJAMENTO.md`
- [x] 0.1.5 Criar `docs/testes-manuais.md` (lista de testes no óculos, um item por bug)
- [x] 0.1.7 Pasta `APK/` na raiz para a versão instalável (arquivos `.apk` fora do git)
- [x] 0.1.6 Criar repositório no GitHub e configurar o remoto — `origin` = github.com/WesllenSF/AndroVR, branch `main`

### 0.2 Ambiente de build
- [x] 0.2.1 Instalar NDK e CMake pelo SDK Manager — NDK 28.2.13676358, CMake 3.31.6, cmdline-tools, plataforma 35
- [x] 0.2.2 Usar o JDK 21 do Android Studio1 (o Java do sistema é o 25, incompatível com o Gradle)
- [x] 0.2.3 Projeto Gradle (Kotlin DSL) com version catalog: `minSdk 26` (Android 8.0), `targetSdk 35` — Gradle 9.9.4, AGP 9.5.3 (Kotlin embutido), APK copiado para `APK/`
- [x] 0.2.4 Módulos: `app` (Kotlin) e `core` (C++ via CMake/NDK), ABIs `arm64-v8a` e `armeabi-v7a` — C++20, STL estática; `cpp/nucleo` (portátil) + `cpp/android` (JNI)
- [x] 0.2.5 Ponte JNI Kotlin ↔ C++ funcionando (chamada de teste) — confirmado no S20
- [x] 0.2.6 Compilar o Cardboard SDK (fonte do GitHub) e integrar ao projeto — v1.36.0 em `third_party/cardboard`, sem Vulkan/Unity; testado no S20
- [x] 0.2.7 `adb` instala e roda no R e no S (depuração USB e Wi-Fi)

### 0.3 Testes e integração contínua
- [x] 0.3.1 Testes unitários Kotlin (JUnit) rodando no PC — `./gradlew test`
- [x] 0.3.2 Testes unitários C++ (GoogleTest) rodando no PC — `scripts/testes-cpp.sh` (LLVM-MinGW, GoogleTest 1.18.0)
- [x] 0.3.3 Testes instrumentados (AndroidX Test) rodando no aparelho — `:app:connectedDebugAndroidTest`
- [x] 0.3.4 Infra de teste de **imagem de referência** (render de um olho comparado a imagem salva) — PC e celular; ver `docs/testes-imagem-referencia.md`
- [ ] 0.3.4.1 Comparar a imagem desenhada pela GPU (`glReadPixels`) com referência — captura pronta (`Renderizador.capturarOlhos`); falta a referência aprovada com tolerância
- [x] 0.3.5 GitHub Actions: build + testes unitários a cada commit — `.github/workflows/ci.yml`, guarda o APK como artefato
- [x] 0.3.6 Script único para rodar a suíte inteira localmente — `scripts/testes.sh` (`--sem-aparelho` para só o PC)

### 0.4 Núcleo mínimo
- [x] 0.4.1 Atividade em tela cheia, paisagem, tela sempre ligada, sem barras do sistema — `TelaVr.kt`; tamanho real 2400 x 1080 no S20
- [x] 0.4.2 Contexto OpenGL ES 3.0 no C++ (EGL) com laço de renderização próprio — `LacoRenderizacao`; S20: ES 3.2, 60 qps
- [x] 0.4.3 Renderizador estéreo: cena de teste desenhada uma vez por olho — imagem fora da tela com os 2 olhos lado a lado, IPD 64 mm, `EstereoTest` mede a disparidade
- [x] 0.4.4 Multiview quando o aparelho suportar (com detecção e alternativa)
- [x] 0.4.5 Rastreamento 3DoF: fusão de sensores com o rastreador do Cardboard SDK (giroscópio + acelerômetro, correção de desvio, previsão de 50 ms, modelo de pescoço; escolhido no lugar do `GAME_ROTATION_VECTOR` em 2026-12-14), recentralizar segurando o toque 1 s
- [x] 0.4.6 Verificação de requisitos mínimos na abertura (Android 8, GL ES 3.0, giroscópio) — se faltar algo, aviso com "Fechar" e "Continuar mesmo assim" (decisão de 2026-12-14)
- [x] 0.4.7 Detecção de RAM total e base da **regra de memória** (aviso para recursos de 4 GB em aparelhos de 3 GB) — RAM fora do aviso de abertura; abaixo de 3 GB também só avisa (decisões de 2026-12-14)
- [x] 0.4.8 Painel de diagnóstico simples: qps, tempo de quadro, temperatura, bateria, memória — desligado por padrão; liga na tela de Configurações aberta pela engrenagem da tela VR (decisões de 2026-12-14)

### 0.5 Medição nos aparelhos
- [ ] 0.5.1 Medir qps na cena de teste no R (meta: 60 estáveis) e no S (travado em 60 Hz) — app trava a tela em 60 Hz; medição automática no `MedicaoQuadrosTest` (15 s por modo, resultado em `adb logcat -d -s AndroVR-Medicao`)
  - S20 (2026-12-14, painel desligado, rastreamento ligado): multiview 60,3 qps, mediana 16,6 ms, p99 19,8 ms, pior 22,3 ms, 0 atrasados; sequencial 60,3 qps, p99 19,9 ms, pior 26,2 ms, 1 atrasado em 904 (0,1%). O "pior quadro de 20 ms" era variação do horário, não quadro perdido.
  - Falta: Redmi Note 8
- [ ] 0.5.2 Medir atraso movimento → imagem (meta R: < 30 ms) — medição pelo app (momento em que o quadro aparece na tela, `EGL_ANDROID_get_frame_timestamps`, no `MedicaoQuadrosTest`) e física com câmera lenta (TM-004); a previsão da pose passou a usar o atraso medido
  - S20 (2026-12-14): era ~75 ms (fila de quadros, BUG-009); corrigido para **31,5 ms** da leitura da pose até a tela (p99 32 ms), nos dois modos, com 60,3 qps. Sem contar o sensor e os pixels, ainda um pouco acima dos 30 ms
  - Falta: Redmi Note 8 e o TM-004
- [ ] 0.5.3 Medir memória do app base (meta: < 350 MB) e tamanho do APK (meta: < 40 MB) — memória no `MemoriaAppTest` (PSS com a cena rodando, resultado em `AndroVR-Medicao`); todo `assemble` falha se o APK passar de 40 MB (`conferirTamanhoApk*`)
  - APK (2026-12-14): depuração 8,7 MB, lançamento 3,3 MB (sem assinatura). Meta cumprida
  - S20 (2026-12-14): app sozinho 120 MB (gráfica 61, código 26, Java 10, nativa 7); no teste, com o executor junto, 136 MB
  - Falta: memória no Redmi Note 8
- [ ] 0.5.4 Medir tempo de abertura até a cena (meta: < 3 s) — do início do processo até o primeiro quadro da cena na tela, com o app fechado antes (`scripts/medir-abertura.sh`, também na suíte)
  - S20 (2026-12-14): mediana 370 ms em 5 aberturas (a primeira depois de instalar: ~590 ms)
  - Falta: Redmi Note 8
- [ ] 0.5.5 Verificar se o "Google Play Services para RA" (ARCore) instala no R e no S
  - S20 (2026-12-14): já instalado e atualizado pela Play Store (versão 1.58): compatível
  - Falta: Redmi Note 8 (procurar "Google Play Services para RA" na Play Store; ver `pm list packages com.google.ar.core`)
- [ ] 0.5.6 Verificar se a MIUI libera a câmera ultra-wide para outros apps (R)
- [x] 0.5.7 Conferir a versão do S20 FE (Exynos ou Snapdragon) — SM-G781B, Snapdragon 865 (Adreno 650), Android 13
- [ ] 0.5.8 Registrar resultados em `docs/medicoes.md` e ajustar metas se preciso

**Portão da fase 0:** cena estéreo a 60 qps estáveis no R, 3DoF funcionando, CI verde, medições registradas.

---

## Fase 1 — Calibração (assistente de primeiro uso)

Objetivo: o primeiro uso termina com a imagem alinhada nos dois olhos.

### 1.1 Entradas básicas
- [x] 1.1.1 Leitura do botão do óculos (toque na tela / ímã, conforme o modelo) — não se aplica: o VRBOX do usuário não tem botão (2026-12-14); dentro do óculos o controle é o joystick (e as mãos, módulo opcional da fase 5). O toque segurado 1 s (recentralizar) continua valendo com o celular fora do óculos
- [x] 1.1.2 Joystick Bluetooth/USB: botões e analógicos (`InputDevice`/`KeyEvent`/`MotionEvent`) — `EstadoControle` (botões, analógicos com zona morta, gatilhos, setas por tecla ou chapéu); B/voltar do controle não fecha o app; linha "controle:" no painel de diagnóstico; testado com eventos injetados (controle de verdade: TM-005)
- [x] 1.1.3 Mapeamento de botões configurável e tela de teste de controle
  - Padrão (nomes PlayStation, troca para Xbox): ✕ seleciona, ◯ volta, Options menu, segurar
    Options 1 s recentraliza. Na tela de Configurações, com teste ao vivo. Teste manual TM-006

### 1.2 Distorção e perfil
- [x] 1.2.1 Modelo de dados do perfil: deslocamento H/V por olho, IPD, distância entre lentes, k1/k2, campo de visão, máscara das bordas, deslocamento da câmera
  - `nucleo/perfil_calibracao.*`: medidas em mm/graus, padrão = Cardboard V1, limites, texto
    "androvr-perfil 1" (chave=valor, tolerante a chaves novas e valores ilegíveis). Inclui a
    distância tela–lente (necessária para a malha)
- [x] 1.2.2 Malha de correção de distorção (k1/k2) em C++ + testes unitários
  - `nucleo/malha_distorcao.*` (modelo do Cardboard) e cópia para a tela pela malha. Opcional
    nas Configurações, desligada por padrão (decisão do usuário, 2026-12-14). Teste manual TM-007
- [x] 1.2.3 Aplicar deslocamento por olho, IPD e máscara das bordas
  - Valem com a correção da curvatura ligada ou desligada; máscara desligada por padrão (decisões
    do usuário, 2026-12-14). Ainda sem tela para ajustar (vem no assistente, 1.3) e sem salvar (1.4.1)
- [x] 1.2.4 Testes de imagem de referência com perfil conhecido — compositor por software (`nucleo/compositor_software.*`) + `ReferenciaPerfilTest` (GPU = software); padrão de alinhamento dos olhos

### 1.3 Assistente
- [~] 1.3.1 Tela de grade com cruz central em cada olho — imagem da grade pronta no núcleo (`gerarGradeCalibracao`); falta exibir
- [ ] 1.3.2 Passo 1: sobrepor as imagens (deslocamento H/V por olho) só com joystick/botão
- [ ] 1.3.3 Passo 2: IPD e distância entre lentes
- [ ] 1.3.4 Passo 3: curvatura da lente (k1/k2) — tirar o efeito "abaloado"
- [ ] 1.3.5 Passo 4: campo de visão e máscara das bordas
- [ ] 1.3.6 Instruções faladas/visuais claras em cada passo, com "desfazer" e "padrão"

### 1.4 Perfis
- [ ] 1.4.1 Perfis salvos por combinação celular + óculos (começando pelo VRBOX)
- [ ] 1.4.2 Exportar/importar perfil em arquivo
- [ ] 1.4.3 Ler QR code de perfil Cardboard
- [ ] 1.4.4 Recalibrar a qualquer momento pelo menu

### 1.5 Perfil de desempenho automático
- [ ] 1.5.1 Teste rápido no primeiro uso → Economia / Equilibrado / Qualidade
- [ ] 1.5.2 Resolução de renderização ajustável (70% a 100%)

**Portão da fase 1:** no R com VRBOX, assistente concluído → uma imagem só, nítida, sem curvatura visível; perfil sobrevive a reiniciar o app; testes de calibração verdes.

---

## Fase 2 — Sistema VR (sala, controles, realidade mista)

### 2.1 Sala VR
- [ ] 2.1.1 Sala simples com temas (pelo menos 2)
- [ ] 2.1.2 Fundo escuro (modo economia)
- [ ] 2.1.3 Botões Menu, Voltar e Home sempre disponíveis
- [ ] 2.1.4 Recentralizar segurando um botão
- [ ] 2.1.5 Compositor de janelas: posicionar, mover e redimensionar janelas na sala
- [ ] 2.1.6 Movimento na sala só por teleporte ou com vinheta

### 2.2 Controles
- [ ] 2.2.1 Cursor por olhar (centro da visão) + clique pelo botão do óculos
- [ ] 2.2.2 Cursor por joystick
- [ ] 2.2.3 Modo celular fora do óculos (vertical) para configurações por toque
- [ ] 2.2.4 Teclado virtual controlável por joystick + ditado por voz do Android

### 2.3 Desempenho e conforto
- [ ] 2.3.1 Reprojeção com a leitura mais recente do giroscópio
- [ ] 2.3.2 Leitura do estado térmico e redução antecipada de resolução/taxa
- [ ] 2.3.3 Redução de qualidade nas bordas da lente
- [ ] 2.3.4 Lembrete de pausa configurável e modo sentado

### 2.4 Realidade mista
- [ ] 2.4.1 Câmera traseira (Camera2) direto em textura da GPU, 720p/1080p, nunca 48 MP
- [ ] 2.4.2 Mesma imagem nos dois olhos + ajuste de deslocamento da câmera
- [ ] 2.4.3 Câmera como fundo da sala (alternando com fundo escuro)
- [ ] 2.4.4 Ícone visível com câmera ligada; imagens só em memória; desliga quando nada usa
- [ ] 2.4.5 Segurança: toque duplo no óculos (acelerômetro) abre a câmera na hora
- [ ] 2.4.6 Segurança: movimento brusco do corpo mostra a câmera por alguns segundos

### 2.5 Usabilidade e acessibilidade
- [ ] 2.5.1 Configurações (tela fora do óculos e menu dentro do VR)
- [ ] 2.5.2 Notificações e chamadas como aviso dentro do VR (hoje o aviso de chamada do Android aparece por cima da imagem dos dois olhos, visto no S20)
- [ ] 2.5.3 Tamanho de texto, alto contraste, modos para daltonismo
- [ ] 2.5.4 Modo de um olho só
- [ ] 2.5.5 Leitura em voz dos menus (TTS)
- [ ] 2.5.6 Captura de tela e gravação do que se vê (para registrar bugs)

**Portão da fase 2:** sala a 60 qps estáveis no R com câmera ligada e com fundo escuro; navegação completa só com joystick e só com o botão do óculos; testes verdes.

---

## Fase 3 — Mídia e apps Android

### 3.1 YouTube — player próprio
- [ ] 3.1.1 Player embutido numa janela da sala (decodificação MediaCodec → textura)
- [ ] 3.1.2 Busca e navegação controláveis por joystick
- [ ] 3.1.3 Vídeos 360°
- [ ] 3.1.4 Vídeos 3D lado a lado
- [ ] 3.1.5 Player + outro app ao mesmo tempo

### 3.2 Apps espelhados (um por vez, sem root)
- [ ] 3.2.1 Captura de tela (MediaProjection) → textura, com autorização a cada sessão
- [ ] 3.2.2 Janela flutuante na sala com o app espelhado
- [ ] 3.2.3 Lançador de apps (lista de apps instalados)
- [ ] 3.2.4 Serviço de acessibilidade para simular toques (ativação guiada)
- [ ] 3.2.5 Controle por cursor (joystick) e por toque
- [ ] 3.2.6 App oficial do YouTube espelhado
- [ ] 3.2.7 Aviso de apps protegidos (tela preta) como limitação conhecida
- [ ] 3.2.8 Guia para tirar o app da otimização de bateria e liberar inicialização automática (MIUI / One UI)

### 3.3 Áudio
- [ ] 3.3.1 Ajuste de sincronia de áudio para fone Bluetooth

**Portão da fase 3:** vídeo do YouTube (comum, 360° e 3D) e um app espelhado controlado por joystick, a 60 qps na sala no R; testes instrumentados verdes.

---

## Fase 4 — PC via Apollo (tela de cinema)

- [ ] 4.1 Compilar moonlight-common-c (fork do Apollo/Artemis) pelo NDK
- [ ] 4.2 Descobrir o PC na rede e parear por PIN
- [ ] 4.3 Listar apps do PC (tratando o caso "sem permissão" do Apollo)
- [ ] 4.4 Vídeo H.264/HEVC → MediaCodec → textura sem cópia
- [ ] 4.5 Tela de cinema na sala (tamanho e distância ajustáveis)
- [ ] 4.6 Áudio do streaming
- [ ] 4.7 Joystick do celular repassado ao PC como controle
- [ ] 4.8 Perfis de resolução (720p60 no mínimo, 1080p60 nos melhores)
- [ ] 4.9 Detecção de rede (cabo, 5 GHz, 2,4 GHz) com limites e avisos
- [ ] 4.10 Medir atraso do streaming (meta R: < 60 ms no cabo/5 GHz)

**Portão da fase 4:** jogar um jogo do PC na tela de cinema por 30 min no R, por cabo e por 5 GHz, sem travadas; atraso medido e registrado.

---

## Fase 5 — VR de verdade do PC (protótipo) e módulos opcionais

### 5.1 Protótipo do driver SteamVR
- [ ] 5.1.1 Driver OpenVR mínimo que se apresenta como headset
- [ ] 5.1.2 Canal UDP: celular manda a posição da cabeça ao driver
- [ ] 5.1.3 Imagem lado a lado no monitor virtual do Apollo, tela cheia no app
- [ ] 5.1.4 Reprojeção para esconder o atraso da rede
- [ ] 5.1.5 Medir atraso total e **decidir** se o caminho segue (registrar decisão)

### 5.2 Módulos opcionais (carregados só quando ligados)
- [ ] 5.2.1 6DoF via ARCore (se suportado), com alerta de consumo e escolha 3DoF/6DoF
- [ ] 5.2.2 Profundidade simulada na realidade mista (regra de memória 4 GB)
- [ ] 5.2.3 Mãos via MediaPipe (só em aparelhos que passarem no teste de desempenho)
- [ ] 5.2.4 Vulkan opcional no renderizador

**Portão da fase 5:** decisão documentada sobre o VR do PC com números medidos; módulos opcionais não aumentam memória nem tamanho do app base quando desligados.

---

## Antes de cada versão (sempre)
- [ ] Suíte inteira: unitários (Kotlin e C++), instrumentados, imagem de referência
- [ ] Lista de testes manuais em `docs/testes-manuais.md` no R (e no S quando aplicável)
- [ ] Metas de desempenho conferidas no R
- [ ] `docs/BUGS.md` sem bug "aberto" bloqueante
