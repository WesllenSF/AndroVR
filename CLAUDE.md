# AndroVR — instruções para o Claude

Leia este arquivo inteiro ao iniciar qualquer sessão neste projeto. Ele existe para que o
trabalho continue mesmo depois de a sessão reiniciar.

## Idioma
- **Sempre responder em português do Brasil**, inclusive resumos, relatórios, perguntas e
  mensagens de commit. Linguagem simples, sem jargão em inglês desnecessário.

## O projeto
App Android nativo que transforma um celular comum (Android 8+, 3 GB de RAM) num headset VR
estilo Meta Quest: sala VR, realidade mista pela câmera, YouTube, apps Android espelhados e
jogos do PC via Apollo. Uso pessoal; o GitHub serve só para versionar.

- Planejamento completo (fonte da verdade): `docs/PLANEJAMENTO.md`
- Passo a passo: `CHECKLIST.md`
- Bugs: `docs/BUGS.md` · testes manuais: `docs/testes-manuais.md`
- Nome do app: **AndroVR** · pacote (applicationId): `com.androvr`
- **APK instalável vai sempre para a pasta `APK/`** na raiz (`AndroVR-<versão>.apk`); os `.apk`
  ficam fora do git (só a pasta e o `LEIAME.md` são versionados).

Princípios: simples, intuitivo, leve para aparelhos fracos; tudo o que pesa (6DoF,
profundidade simulada, mãos, driver de PC) é módulo opcional, carregado só quando ligado.
**60 quadros por segundo estáveis no aparelho mínimo vêm antes de tudo.**

## Tecnologia
- Kotlin (interface, integrações Android) + C++ (núcleo: rastreamento, renderizador estéreo,
  calibração/distorção, compositor, cliente Apollo) via NDK/CMake, ponte JNI.
- OpenGL ES 3.0 (Vulkan opcional), Cardboard SDK, Camera2, MediaCodec, MediaProjection,
  moonlight-common-c (fork do Apollo).
- `minSdk 26` (Android 8.0). Giroscópio e GL ES 3.0 obrigatórios.
- Regra de memória: app base funciona com 3 GB; recurso pode exigir até 4 GB, nunca mais; em
  aparelho de 3 GB, avisar antes de ligar e deixar o usuário decidir.

## Aparelhos
- **Redmi Note 8** (4 GB, Snapdragon 665, Android 11/MIUI): referência. Metas de desempenho
  só valem medidas nele.
- **Galaxy S20 FE** (SM-G781B, Snapdragon 865/Adreno 650, 6 GB, Android 13): secundário,
  para desenvolver funcionalidades.

## Ambiente de desenvolvimento (Windows)
- Android SDK em `%LOCALAPPDATA%\Android\Sdk` (plataformas 34/36, build-tools até 36).
- Compilador C++ para o PC: LLVM-MinGW (Clang 23) em `%LOCALAPPDATA%\Programs\llvm-mingw`
  (fora do PATH; o `scripts/testes-cpp.sh` o encontra sozinho, junto com o CMake/Ninja do SDK).
  Na primeira execução de um `.exe` novo o antivírus do Windows pode demorar alguns segundos.
- Android Studio — usar o JDK dele (`jbr`, ver abaixo);
  o Java do sistema é o 25, que o Gradle não aceita.
- NDK `28.2.13676358` e CMake `3.31.6` instalados no SDK; `sdkmanager` em
  `Sdk\cmdline-tools\latest\bin`.
- A pasta `C:\Program Files\Android\Android Studio` está quebrada; a instalação que funciona é
  `C:\Program Files\Android\Android Studio1` (JDK 21 em `...\Android Studio1\jbr`).
- Repositório git próprio, branch `main`, remoto `origin` = github.com/WesllenSF/AndroVR.
  **Commit + `git push origin main` ao fim de cada tarefa estão autorizados** (não perguntar).
  Em 2026-12-11 o usuário recriou o histórico num único "first commit" ao publicar no GitHub;
  os commits anteriores (tarefas 0.1 a 0.3.4) não existem mais, o conteúdo está todo nele.

## Estrutura do código
- `app/`: app em Kotlin (interface, integrações Android).
- `core/`: biblioteca Android com o núcleo nativo.
  - `core/src/main/cpp/nucleo/`: **C++ puro, sem cabeçalhos do Android** (cálculos, calibração,
    distorção, protocolo) — compila também no PC para os testes unitários.
  - `core/src/main/cpp/android/`: ponte JNI, EGL/GL e o que depende do Android.
  - Gera `libandrovr.so` (ABIs `arm64-v8a` e `armeabi-v7a`, STL estática).
- `third_party/cardboard/`: cópia do Cardboard SDK v1.36.0 (ver `LEIAME.md` dela). Parte Java
  no módulo `:cardboard`; parte C++ compilada dentro da `libandrovr.so`. Alterações locais
  nos fontes dele devem ser anotadas no `LEIAME.md`.
- O Cardboard deve ser inicializado com uma **Activity**, nunca `applicationContext` (BUG-001).
- Renderização: `core/src/main/cpp/android/laco_renderizacao.*` — linha de execução própria com
  contexto EGL/GLES 3 (`contexto_egl.*`) que sobrevive a pausar/retomar; `Renderizador.kt` liga a
  `SurfaceView` (callbacks + retomar/pausar/encerrar no ciclo de vida). `desenharQuadro` é onde
  a cena é desenhada. Medidas (qps, pior quadro) via `ContadorQuadros` (portátil, testado no PC).
- Estéreo: `renderizador_estereo.*` desenha cada olho numa imagem fora da tela (2 olhos lado a
  lado) e copia para a tela com `glBlitFramebuffer` (a correção da lente vai substituir essa
  cópia). Matemática, câmera estéreo e cena de teste ficam no `nucleo/` (testados no PC).
  `Renderizador.capturarOlhos()` devolve a imagem dos olhos (testes e futura captura de tela).

## Compilar e instalar
- Gradle 9.9.4 (wrapper), AGP 9.5.3 com Kotlin embutido (não aplicar o plugin
  `org.jetbrains.kotlin.android`), versões em `gradle/libs.versions.toml`.
- Sempre com o JDK do Android Studio1. No Git Bash:
  `export JAVA_HOME="/c/Program Files/Android/Android Studio1/jbr" && ./gradlew assembleDebug`
  No PowerShell: `$env:JAVA_HOME="C:\Program Files\Android\Android Studio1\jbr"; .\gradlew assembleDebug`
- Todo `assemble*` copia o APK para `APK/AndroVR-<versão>-<tipo>.apk` (tarefa `copiarApk*`).
- Instalar: `adb install -r APK/AndroVR-<versão>-debug.apk`
- Testes unitários Kotlin (no PC): `./gradlew test` — ficam em `<módulo>/src/test/`.
  Lógica que não precisa do Android vai para classes puras (ex.: `TamanhoTela`) para ser testada aqui.
- Testes instrumentados (no celular): `./gradlew :app:connectedDebugAndroidTest` — `app/src/androidTest/`.
- Testes unitários C++ (no PC): `scripts/testes-cpp.sh` — arquivos `core/src/test/cpp/*_test.cpp`
  (GoogleTest 1.18.0, baixado pelo CMake com hash fixo). Testam só o `nucleo/` (C++ puro).
- CI: `.github/workflows/ci.yml` (GitHub Actions) compila o APK e roda
  `scripts/testes.sh --sem-aparelho` a cada push; ver com `gh run list` / `gh run view`.
  O APK de cada execução fica como artefato "AndroVR-debug-apk" por 14 dias.
- Arquivos novos em `scripts/` precisam de `git update-index --chmod=+x` (BUG-002; a
  verificação da suíte acusa).
- Testes de imagem de referência (PC e celular): ver `docs/testes-imagem-referencia.md`.
  **Referência nova ou alterada só entra depois de o usuário aprovar a imagem.**
- **Suíte inteira: `scripts/testes.sh`** (Kotlin no PC, C++ no PC, instrumentados no celular,
  com resumo no fim). Sem celular: `scripts/testes.sh --sem-aparelho`. Com mais de um aparelho:
  `ANDROID_SERIAL=<IP>:5555 scripts/testes.sh`. Rodar ao fim de **toda** tarefa, antes do commit.
  Os testes no celular exigem a **tela desbloqueada** (o S20 tem senha): a suíte acorda a tela
  e avisa "tela bloqueada" se não conseguir; pedir ao usuário para desbloquear.
  Durante os testes a suíte liga "permanecer ativo" e devolve o valor original no fim; depois
  reinstala o app (o Gradle desinstala). **Nunca capturar a tela do celular sem antes conferir
  que o app está em foco** (a captura pode mostrar dados pessoais); apagar capturas após ver.
- **Depuração pelo Wi-Fi (pedido do usuário):** manter o S20 conectado pelo Wi-Fi
  (`adb tcpip 5555` com o cabo + `adb connect <IP-do-celular>:5555`). Não registrar o IP em
  arquivos do projeto; descobrir com `adb shell ip -f inet addr show wlan0`. Com USB e Wi-Fi
  ao mesmo tempo, escolher o aparelho com `adb -s <IP>:5555` ou `ANDROID_SERIAL`. O modo Wi-Fi
  se perde quando o celular reinicia: aí é preciso o cabo de novo para repetir o `tcpip`.

## Fases (roadmap)
Ordem confirmada pelo usuário em 2026-12-11, detalhada no `CHECKLIST.md`:

0. Fundação e medição · 1. Calibração · 2. Sistema VR (sala, controles, realidade mista) ·
3. Mídia e apps Android · 4. PC via Apollo (tela de cinema) · 5. VR do PC (protótipo) e
módulos opcionais.

## Como trabalhar
1. Seguir o `CHECKLIST.md` **uma tarefa por vez**, na ordem.
2. **Perguntar ao usuário antes de decidir** qualquer dúvida ou ambiguidade (nomes, bibliotecas,
   comportamento). Não inventar requisito.
3. Ao concluir uma tarefa: rodar `scripts/testes.sh`, marcar `[x]` no `CHECKLIST.md`,
   atualizar a seção "Estado atual" abaixo, fazer o commit (mensagem em português,
   descrevendo o que foi feito) e o push.
4. Uma fase só termina quando passa no seu portão e na suíte de regressão.
5. Tudo que for gerado como teste (imagens, vídeos, APKs de bancada, amostras) e não for
   aprovado pelo usuário deve ser excluído, avisando o que foi apagado.

## Bugs e testes de regressão
- Todo bug vira `BUG-NNN` em `docs/BUGS.md` **antes** de corrigir (modelo no próprio arquivo),
  dizendo o aparelho onde apareceu.
- Escrever o teste que reproduz o bug e confirmar que ele **falha**; depois corrigir.
- O commit da correção cita o ID (`BUG-012`). Teste de regressão nunca é apagado nem desligado.
- O que só se vê com o óculos no rosto vai em `docs/testes-manuais.md`.

## Dados sensíveis
Valem as regras globais do usuário: nunca registrar senhas, tokens, IPs públicos, dados de
clientes etc. em código, testes, docs ou commits. Em exemplos de rede usar `192.0.2.x`,
`198.51.100.x` ou `203.0.113.x`. PIN de pareamento do Apollo nunca vai para log nem commit.

## Estado atual
- Data: 2026-12-11
- Fase: 0. Concluídos 0.1, 0.2.1 a 0.2.6, 0.3 (todo), 0.4.1 a 0.4.3 e 0.5.7. BUG-001 a BUG-005 corrigidos.
- Cardboard integrado: o app calcula o campo de visão do Cardboard V1 no S20 (40° por lado).
- BUG-001 corrigido (contexto do Cardboard).
- Grade de calibração (imagens de referência) aprovada pelo usuário em 2026-12-11.
- 0.4.3 concluída: estéreo lado a lado no S20; disparidade do cubo a 1 m ~45 px.
- Próxima tarefa: 0.4.4 (multiview quando o aparelho suportar, com detecção e alternativa).
- Pendente: 0.2.7 no Redmi (o S20 já funciona por USB e Wi-Fi) quando ele for conectado.
