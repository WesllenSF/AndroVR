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
- **Redmi Note 8** (4 GB, Snapdragon 665/Adreno 610 com multiview, Android 10/MIUI 12,
  tela 2340 × 1080): referência. Metas de desempenho só valem medidas nele.
  MIUI: nas opções do desenvolvedor ficam ligados "Instalar via USB" e "Depuração USB
  (configurações de segurança)", e **desligada** a "Ativar otimização MIUI" (desligada em
  2026-12-12, decisão do usuário). Mesmo assim, **toda instalação pelo adb (nova ou
  atualização) abre uma janela de confirmação** que some em ~10 s; sem o toque em "Instalar"
  ela falha com `INSTALL_FAILED_USER_RESTRICTED` (sem root não há como evitar). Decisão do
  usuário (2026-12-12): a suíte roda no Redmi com ele tocando em "Instalar" (~4 vezes por
  execução: app, testes do app, testes do core e a reinstalação no fim) — **avisar antes de
  rodar** para ele estar com o celular na mão. A trava de abrir telas pelos testes é tratada
  pelo `ExecutorTestes` (BUG-007). Tempo de tela em 30 min. O cabo USB dele é instável: usar
  o adb pelo Wi-Fi.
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
- Data: 2026-12-21
- Fase: 0 quase toda (0.5.1 a 0.5.6 esperam o Redmi); fase 1 começada no S20 a pedido do usuário
  (2026-12-14). Concluídos 0.1 a 0.4, 0.5.7, 1.1.1 (não se aplica), 1.1.2, 1.1.3 e 1.2.1 a 1.2.4. BUG-001 a BUG-011 corrigidos.
- Próxima tarefa: 1.3.1 (mostrar o padrão de alinhamento no assistente; o modo já existe:
  `Renderizador.definirGrade(true)`).
- **Pendente da 1.2.4:** a suíte completa com aparelho não chegou a rodar inteira depois das últimas
  mudanças (commit feito a pedido do usuário, que precisou apagar o projeto da máquina). A parte do
  PC passou (112 C++ / 68 Kotlin) e os 5 testes do `ReferenciaPerfilTest` passaram no emulador.
  Rodar `scripts/testes.sh` com aparelho antes de seguir.
- 1.2.4: `nucleo/compositor_software.*` (`comporTela`: faz no processador o que a GPU faz na cópia
  para a tela, mesma malha, bilinear, máscara). Padrão de alinhamento dos olhos
  (`gerarPadraoAlinhamento`, decisão do usuário 2026-12-18: o objetivo da calibração é juntar as
  imagens dos dois olhos — ele sente o óculos "dessincronizado"/embaçado): grade e círculo branco
  iguais nos dois olhos; cruz e tracinhos (nônio) vermelhos só no esquerdo (cima/esquerda) e azuis
  só no direito (baixo/direita). `Renderizador.definirGrade` mostra o padrão no lugar da cena.
- Tarefa em andamento: 0.5.1 (medir qps) — S20 medido (60,3 qps, 0–0,1% atrasados); falta medir
  no Redmi. A medição é o `MedicaoQuadrosTest` (roda na suíte; números em
  `adb logcat -d -s AndroVR-Medicao`). `TelaVr` trava a tela em 60 Hz (`ModoTela`).
  Estatística longa dos quadros: `nucleo/estatistica_quadros.*`.
- 0.5.2 em andamento: atraso pose → tela medido pelo app (`nucleo/medidor_latencia.*`, carimbos
  do EGL em `contexto_egl.*`); a previsão da pose usa a mediana recente (10–100 ms; sem carimbos,
  50 ms). S20: 31,5 ms depois do BUG-009 (era 75 ms). Falta Redmi e o TM-004 (câmera lenta).
- 0.5.3 em andamento: APK 8,7 MB (depuração) / 3,3 MB (lançamento), e todo `assemble` falha acima
  de 40 MB (`conferirTamanhoApk*` no `app/build.gradle.kts`). Memória: `MemoriaAppTest`; S20 120 MB
  (app sozinho, `dumpsys meminfo`). Falta a memória no Redmi. Abertura até a tela: 0,58 s no S20.
- 0.5.4 em andamento: abertura até a cena medida por `scripts/medir-abertura.sh` (log
  "AndroVR-Abertura" gravado pela `MainActivity`; a suíte roda 3 aberturas no fim). S20: 370 ms.
  Falta o Redmi.
- 0.5.5 em andamento: ARCore instalado no S20 (1.58, pela Play Store); falta o Redmi.
- Óculos do usuário: VRBOX **sem botão**; controle = joystick completo (ainda não tem em mãos,
  testes com eventos injetados) e mãos pela câmera (fase 5). Dentro do óculos, recentralizar =
  segurar Options 1 s no joystick (1.1.3).
- 1.1.2: `EstadoControle` (puro) + `MainActivity.dispatchKeyEvent/dispatchGenericMotionEvent`.
- 1.1.3: `MapeamentoControle`/`InterpretadorControle` (puros, `AcaoControle`, `EstiloControle`);
  salvo em `Configuracoes`; seção "Controle" na `ConfiguracoesActivity` (teste ao vivo e troca de
  botão). Padrão PlayStation: ✕ seleciona, ◯ volta, Options menu, segurar Options 1 s
  recentraliza. Selecionar/voltar/menu só ganham uso na fase 2. TM-006.
- 1.2.1: `nucleo/perfil_calibracao.*` (`PerfilCalibracao`, C++ puro): padrão Cardboard V1
  (k1 0,441, k2 0,156, 40° por lado, lentes 60 mm, tela–lente 42 mm, IPD 64 mm); `limitado()`,
  `paraTexto()`/`deTexto()` (formato "androvr-perfil 1"). Ainda não é salvo no aparelho (1.4.1).
- 1.2.2: `nucleo/malha_distorcao.*` (puro; `desdistorcerRaio`, centro da lente simétrico no meio
  da altura). `RenderizadorEstereo::desenharCorrecao` troca o `glBlitFramebuffer` pela malha
  (tesoura por olho). Chave "Correção da curvatura da lente" (`Configuracoes.correcaoLente`,
  padrão desligada); tamanho físico da tela por `TelaVr.pixelsPorMm` (S20: 149,4 × 67,2 mm).
  `capturarOlhos` continua lendo a imagem antes da lente. TM-007.
- 1.2.3: `Renderizador.definirPerfil(texto)` aplica o perfil no próximo quadro. IPD entra na câmera;
  deslocamento por olho (mm) move a malha; máscara circular no shader (mesma conta de
  `visibilidadeMascara`, em highp), desligada por padrão (`mascara_ligada`). Valem com a curvatura
  ligada ou desligada; sem nada disso (`perfilMexeNaTela` falso) continua a cópia direta.
  `capturarTela()` lê a tela final (testes: `PerfilNaTelaTest`).
- BUG-011: evento só é do joystick com todos os bits de GAMEPAD/JOYSTICK (`EntradaControle`); o
  teclado do sistema (gesto de voltar) não é controle. Nas Configurações o botão de "Voltar" fecha.
- BUG-009: o laço desenha no ritmo da tela (`android/sinal_vsync.*`, Choreographer) e o
  `nucleo/controle_fila_quadros.*` pula uma atualização quando sobra quadro na fila.
- BUG-010: o compositor do Android às vezes leva uma atualização a mais para mostrar o quadro
  (S20 quente/fora do carregador: 48 ms até a tela em vez de 31,5), fora do controle do app. O
  controle da fila e o teste olham só até o compositor pegar o quadro (~16 ms no S20).
- 0.4.8: painel de diagnóstico (`PainelDiagnostico` puro + `LeitorDiagnostico`), desligado por
  padrão; liga em `ConfiguracoesActivity` (vertical), aberta pela engrenagem embaixo no meio da
  tela VR. Configurações salvas em `Configuracoes` (SharedPreferences "configuracoes"); é a base
  da tarefa 2.5.1. Teste manual TM-003 ainda não executado.
- 0.4.7: regra de memória em `core/.../RegraMemoria.kt` (`MemoriaAparelho`: RAM nominal
  arredondando para cima o que o Android informa; recurso exige até 4 GB). Para ligar um recurso
  pesado usar `AvisoMemoria.ligarRecurso` (avisa e deixa decidir se faltar RAM, inclusive abaixo
  de 3 GB). A RAM não entra no aviso de requisitos da abertura (decisão do usuário). S20 = 6 GB.
- 0.4.6: `RequisitosMinimos` (lógica pura + leitura do aparelho); faltando algo, `MainActivity`
  mostra aviso com "Fechar" / "Continuar mesmo assim" (a cena já é preparada por trás). Os testes
  trocam `MainActivity.lerRequisitos` por um aparelho fictício.
- 0.4.5: rastreamento 3DoF com o rastreador do Cardboard (`android/rastreador_cabeca.*`, pose em
  `nucleo/pose_cabeca.*`); recentralizar = toque de 1 s (`ToqueLongo`). Testes que medem imagem
  desligam o rastreamento. Testes manuais TM-001/TM-002 ainda não executados no óculos.
- Suíte completa (67 instrumentados) passou no S20 pelo Wi-Fi em 2026-12-17, com multiview.
- **Emulador no PC da rede** (2026-12-18): Windows 10 com GTX 1070, acessado por SSH com chave
  (endereço CGNAT e usuário: perguntar ao usuário, nunca gravar). AVD `AndroVR_API33` (Android 13
  x86_64, 2340 × 1080, 440 dpi), aberto pela tarefa agendada `AndroVR-Emulador` com `-gpu host`:
  precisa da sessão do usuário aberta (Área de Trabalho Remota conectada ou passada para o console
  com `tscon <id> /dest:console`; o usuário autorizou o console). Se a sessão desconecta, o
  emulador cai. adb por túnel: `ssh -N -L 15555:127.0.0.1:5555 ...` + `adb connect
  127.0.0.1:15555`; suíte com `ANDROID_SERIAL=127.0.0.1:15555`. Por causa dele o APK de depuração
  leva x86_64 (só a depuração; decisão do usuário). No emulador os testes de desempenho e de
  controle/toque ficam "pulados" (`@PularNoEmulador`, `Emulador.kt`); valem nos celulares.
- Cardboard integrado: campo de visão do Cardboard V1 de 40° por lado (S20 e Redmi).
- Grade de calibração (imagens de referência) aprovada pelo usuário em 2026-12-11; bate também
  no Redmi.
- 0.4.3: estéreo lado a lado no S20; disparidade do cubo a 1 m ~45 px.
- 0.4.4: multiview com detecção e alternativa (`nucleo/modo_estereo.*`); a Adreno 610 do Redmi
  tem multiview. Suíte completa (21 instrumentados) passou no Redmi; no S20 ainda não rodou com
  o multiview.
- Ícone do app (óculos VR em degradê, vetorial adaptativo) aprovado pelo usuário em 2026-12-12.
- 0.2.7 concluída: Redmi instala e roda por USB e Wi-Fi.
- BUG-006 a 008 (suíte no Redmi/MIUI): detecção de tela bloqueada no Android 10, tempo de tela
  durante os testes, trava do MIUI de abrir telas (`ExecutorTestes`) e módulo sem testes.
- O adb pelo Wi-Fi cai com frequência quando o S20 dorme; com o cabo USB ligado junto é mais estável.
- Se o adb cair no meio da suíte, ela não devolve "permanecer ativo" e o tempo de tela; antes de
  rodar de novo, conferir (`settings get global stay_on_while_plugged_in`, normal 0), senão a
  suíte toma os valores alterados como originais. O IP do S20 também pode mudar ao reconectar.
