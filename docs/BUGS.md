# Bugs

Todo bug é registrado aqui **antes** de ser corrigido e ganha um teste de regressão. Um bug só
é marcado como corrigido quando o teste existe e passa. O teste nunca é apagado nem desligado.

## Modelo

```markdown
## BUG-NNN: resumo curto
- Data: AAAA-MM-DD
- Aparelho / Android: Redmi Note 8 (Android 11), óculos VRBOX
- Passos: ...
- Esperado: ...
- Obtido: ...
- Causa: ...
- Correção: commit xxxxxxx
- Teste de regressão: Classe.metodo (ou arquivo do teste C++)
- Teste manual: docs/testes-manuais.md#bug-nnn (se aplicável)
- Status: aberto | corrigido
```

---

## BUG-001: app fecha ao abrir depois da integração do Cardboard SDK
- Data: 2026-12-11
- Aparelho / Android: Galaxy S20 FE SM-G781B (Android 13), sem óculos
- Passos: instalar o APK da tarefa 0.2.6 e abrir o app
- Esperado: tela inicial com a versão do núcleo e o campo de visão do Cardboard
- Obtido: o app fecha na hora (SIGABRT). Log: `JNI GetFieldID called with pending exception
  java.lang.UnsupportedOperationException: Tried to obtain display from a Context not
  associated with one`, dentro de `Nucleo.testeCardboard`
- Causa: `Nucleo.iniciarCardboard` recebia `applicationContext`. O Cardboard usa esse contexto
  para ler a tela (tamanho e densidade); a partir do Android 11/12, só um contexto visual
  (Activity) tem tela associada, e o SDK não trata a exceção Java e aborta
- Correção: `iniciarCardboard` passa a exigir uma `Activity` (o compilador impede o erro) e a
  `MainActivity` passa `this`
- Teste de regressão: `app/src/androidTest/java/com/androvr/Bug001CardboardContextoTest.kt`
  (instrumentado; confirmado que falha com o bug e passa com a correção)
- Teste manual: não se aplica
- Status: corrigido

## BUG-002: CI falha com "./gradlew: Permission denied"
- Data: 2026-12-11
- Aparelho / Android: GitHub Actions (ubuntu-latest); não depende de aparelho
- Passos: dar push na main e ver o workflow CI (primeira execução, commit b9ae97c)
- Esperado: compilar o APK e rodar os testes do PC
- Obtido: a etapa "Compilar o APK" para com `./gradlew: Permission denied` (código 126)
- Causa: os commits feitos no Windows gravaram `gradlew` e `scripts/*.sh` no git com modo
  100644 (sem permissão de execução); o Linux do GitHub recusa rodar o arquivo
- Correção: `git update-index --chmod=+x` em `gradlew` e `scripts/*.sh`
- Teste de regressão: `scripts/verificar-repositorio.sh` (primeira etapa de `scripts/testes.sh`,
  roda também no CI); confirmado que falha com o bug e passa com a correção
- Teste manual: não se aplica
- Status: corrigido

## BUG-003: resumo da suíte mostrava "ok" para os testes C++ sem achar o resultado
- Data: 2026-12-11
- Aparelho / Android: GitHub Actions (ubuntu-latest); não depende de aparelho
- Passos: rodar `scripts/testes.sh --sem-aparelho` no CI (commit 847f6fe)
- Esperado: "ok  Unitários C++ (PC): 13 testes, 0 falhas"
- Obtido: "ok  Unitários C++ (PC): não compilou" — os testes tinham rodado e passado
- Causa: o resumo só reconhecia o formato do ctest do Windows ("0 tests failed out of 13");
  a versão do Linux escreve "100% tests passed out of 13". Além disso, sem achar o resultado
  a etapa ficava "ok" (só olhava o código de saída), o que esconderia testes que não rodaram
- Correção: `scripts/lib/resumo-ctest.sh` entende os dois formatos; sem resultado, a etapa
  falha ("testes não rodaram")
- Teste de regressão: `scripts/verificar-repositorio.sh` (confere o resumo com os dois formatos,
  com falhas e sem resultado); confirmado que falha com a lógica antiga e passa com a nova
- Teste manual: não se aplica
- Status: corrigido

## BUG-004: app fecha ao abrir ao esconder as barras do sistema antes do conteúdo
- Data: 2026-12-11
- Aparelho / Android: Galaxy S20 FE SM-G781B (Android 13); achado pelos testes instrumentados
  da tarefa 0.4.1, antes do commit
- Passos: abrir o app com a `MainActivity` chamando `TelaVr.aplicar(this)` no início do `onCreate`
- Esperado: app abre em tela cheia
- Obtido: `NullPointerException` em `PhoneWindow.getInsetsController` (DecorView nula) dentro de
  `TelaVr.aplicar`; o app fecha
- Causa: `window.insetsController` foi usado antes de a janela criar a DecorView (que só existe
  depois do `setContentView` ou de acessar `window.decorView`); no Android 13 isso dá NPE
- Correção: `TelaVr.aplicar` usa `window.decorView.windowInsetsController`, que cria a DecorView
  se ela ainda não existir; funciona antes ou depois do `setContentView`
- Teste de regressão: `app/src/androidTest/java/com/androvr/Bug004TelaVrSemConteudoTest.kt`
  (chama `TelaVr.aplicar` em `AtividadeTesteSemConteudo`, só no build debug); confirmado
  que falha com o bug (mesmo NullPointerException) e passa com a correção
- Teste manual: não se aplica
- Status: corrigido

## BUG-005: resumo da suíte contava só o primeiro grupo de testes de cada arquivo
- Data: 2026-12-11
- Aparelho / Android: PC (Git Bash); resultados dos testes do Galaxy S20 FE
- Passos: rodar `scripts/testes.sh` com 8 testes instrumentados (tarefa 0.4.1)
- Esperado: "Instrumentados (celular): 8 testes, 0 falhas"
- Obtido: "3 testes, 0 falhas" (todos os 8 tinham rodado e passado)
- Causa: `contar_junit` lia só o primeiro `<testsuite>` de cada XML, mas o Gradle grava várias
  classes de teste no mesmo XML; uma falha num grupo seguinte apareceria como "0 falhas"
- Correção: `scripts/lib/contar-junit.sh` soma todos os `<testsuite>` de todos os XMLs
- Teste de regressão: `scripts/verificar-repositorio.sh` (XML de exemplo com dois grupos, um
  deles com falha); confirmado que falha com a lógica antiga
- Teste manual: não se aplica
- Status: corrigido

## BUG-006: suíte não percebe a tela bloqueada no Android 10 e os testes travam
- Data: 2026-12-12
- Aparelho / Android: Redmi Note 8 (Android 10, MIUI 12), adb pelo Wi-Fi, sem carregar
- Passos: rodar `scripts/testes.sh` no Redmi pelo Wi-Fi; a tela apaga e bloqueia (senha)
  enquanto o Gradle compila
- Esperado: a suíte acorda a tela e, se ela continuar bloqueada, avisa "tela bloqueada"
- Obtido: a suíte acorda a tela, não percebe o bloqueio e começa os testes atrás da tela de
  bloqueio; ficaram 17 minutos parados sem rodar nenhum teste
- Causa: a detecção procurava `isKeyguardShowing=true` no `dumpsys window`, que o Android 10
  não escreve (lá o bloqueio aparece como `mIsShowing=true` em `dumpsys window policy`; o
  `showingAndNotOccluded` não serve, porque no MIUI fica `true` depois de desbloquear). Além disso, "permanecer ativo" só vale com o celular carregando:
  pelo Wi-Fi sem cabo a tela apaga no tempo normal (5 min no Redmi) mesmo durante os testes
- Correção: `scripts/lib/tela-bloqueada.sh` reconhece os dois formatos; durante a compilação e
  os testes a suíte também aumenta o tempo para a tela apagar (30 min) e devolve o valor
  original no fim
- Teste de regressão: `scripts/verificar-repositorio.sh` (amostras do `dumpsys` do Android 10 e
  do 13, bloqueado e desbloqueado); confirmado que falha com a lógica antiga
- Teste manual: não se aplica
- Status: corrigido

## BUG-007: no MIUI os testes instrumentados travam sem abrir o app
- Data: 2026-12-12
- Aparelho / Android: Redmi Note 8 (Android 10, MIUI 12)
- Passos: rodar `scripts/testes.sh` (ou `connectedDebugAndroidTest`) no Redmi desbloqueado
- Esperado: cada teste abre a `MainActivity` e termina em poucos segundos
- Obtido: o primeiro teste (`Bug001CardboardContextoTest`) fica parado indefinidamente; a tela
  do app nunca aparece. Log do sistema: `MIUILOG- Permission Denied Activity ... com.androvr`
- Causa: o MIUI tem uma permissão própria, "Exibir janelas pop-up ao executar em segundo plano"
  (operação interna `MIUIOP(10021)`), que vem negada. O teste abre a tela a partir de um
  processo sem janela visível e o MIUI descarta o pedido sem erro. A permissão é zerada a cada
  instalação (inclusive por cima, `install -r`), então não dá para liberá-la antes da suíte
- Correção: executor de testes próprio (`ExecutorTestes`), que libera a operação com
  `appops set com.androvr 10021 allow` (permissão de shell) antes de rodar os testes; fora do
  MIUI o comando não tem efeito
- Teste de regressão: `app/src/androidTest/java/com/androvr/Bug007MiuiSegundoPlanoTest.kt`
  (no MIUI, confere que a operação não está negada — com a "Otimização MIUI" desligada ela nem
  existe; em outros aparelhos é pulado). Confirmado que falha sem a correção (estado `ignore`)
- Teste manual: não se aplica
- Status: corrigido

## BUG-008: suíte dizia "OK" sem rodar os testes do core no celular
- Data: 2026-12-12
- Aparelho / Android: Redmi Note 8 (Android 10, MIUI 12), adb pelo Wi-Fi
- Passos: rodar `scripts/testes.sh` no Redmi
- Esperado: os testes instrumentados do `app` e do `core` rodam, ou a suíte falha
- Obtido: "SUÍTE OK" com 19 testes, todos do `app`; os 2 do `core`
  (`GradeCalibracaoReferenciaTest`) não rodaram. No log: `Failed to install APK
  core-debug-androidTest.apk ... INSTALL_FAILED_USER_RESTRICTED`
- Causa: no MIUI (com a "Otimização MIUI" ligada), toda instalação feita pelo adb
  (`adb install` ou `pm install`) pede confirmação na tela e é cancelada sem ela. O Gradle
  registra o erro mas termina com código 0, e a suíte só olhava o total de testes somado
- Correção: a suíte falha quando algum módulo não tem nenhum teste instrumentado no resultado
  (`scripts/lib/conferir-modulos.sh`). No Redmi, desligar "Ativar otimização MIUI" nas opções
  do desenvolvedor para as instalações passarem sem confirmação
- Teste de regressão: `scripts/verificar-repositorio.sh` (pastas de resultado de exemplo, uma
  delas vazia); confirmado que falha com a lógica antiga
- Teste manual: não se aplica
- Status: corrigido

## BUG-009: quadros enfileirados deixam o atraso pose → tela em ~75 ms
- Data: 2026-12-14
- Aparelho / Android: Galaxy S20 FE SM-G781B (Android 13), adb pelo Wi-Fi, sem óculos
- Passos: rodar `MedicaoQuadrosTest` (tarefa 0.5.2) e ler `adb logcat -d -s AndroVR-Medicao`
- Esperado: atraso entre ler a pose da cabeça e o quadro aparecer na tela perto de 2 períodos
  da tela (~33 ms a 60 Hz), a caminho da meta de 30 ms do movimento → imagem
- Obtido: ~75 ms (p99 78 ms) nos dois modos de estéreo, a 60 qps estáveis
- Causa: o laço de renderização desenha o próximo quadro assim que o anterior é entregue; só
  para quando a fila da superfície (3 buffers) enche. Cada quadro passa então 3 a 4 períodos
  da tela esperando na fila depois de a pose ser lida
- Correção: o laço desenha um quadro por atualização da tela, logo depois do aviso do
  Choreographer (`android/sinal_vsync.*`); atualizações que passam durante o desenho não contam.
  Mesmo assim um quadro pode sobrar na fila ao criar a superfície (o atraso ficava em ~48 ms,
  um período a mais, na 4ª abertura do app). O `ControleFilaQuadros` (`nucleo/`) compara a
  mediana do atraso medido com o menor patamar visto e pula uma atualização quando passa dele
  em mais de meio período; a primeira janela de cada superfície faz um pulo de sondagem.
  Resultado no S20: 31,5 ms (p99 32 ms), 60,3 qps
- Teste de regressão: `app/src/androidTest/java/com/androvr/Bug009FilaQuadrosTest.kt` (ao abrir,
  ao trocar o modo de estéreo e em 4 aberturas seguidas; máximo 45 ms). Confirmado que falha
  sem a correção (77,2 ms) e sem o controle da fila (48,3 ms na 4ª abertura). Lógica do
  controle em `core/src/test/cpp/controle_fila_quadros_test.cpp`
- Teste manual: docs/testes-manuais.md#tm-004 (câmera lenta)
- Status: corrigido

## BUG-010: atraso volta a 48 ms quando o compositor do Android leva um quadro a mais
- Data: 2026-12-14
- Aparelho / Android: Galaxy S20 FE SM-G781B (Android 13), adb pelo Wi-Fi, fora do carregador,
  estado térmico "morno"
- Passos: rodar a suíte (ou `Bug009FilaQuadrosTest`) depois de o celular aquecer
- Esperado: o teste do BUG-009 passa (sem fila de quadros) e o controle da fila não pula à toa
- Obtido: atraso pose → tela de ~48 ms em toda abertura e o teste falha (máximo 45 ms). Medindo
  cada etapa: a GPU termina em ~2 ms, o compositor (SurfaceFlinger) pega o quadro em ~17 ms (na
  atualização seguinte, sem fila), mas o quadro só aparece em ~48 ms: o compositor levou duas
  atualizações em vez de uma para mostrar. Mais cedo, no mesmo aparelho e código, eram ~31,5 ms
- Causa: o teste e o `ControleFilaQuadros` olham o momento em que o quadro aparece na tela, que
  inclui a parte do compositor, fora do controle do app e variável. Uma fila de quadros (o que
  o app controla) aparece no momento em que o compositor pega o quadro
- Correção: o app mede também quando o compositor pega o quadro
  (`EGL_COMPOSITION_LATCH_TIME_ANDROID`, `ContextoEgl::momentoCaptura`). O `ControleFilaQuadros`
  e o `Bug009FilaQuadrosTest` passam a usar esse atraso (S20: ~16,3 ms; máximo no teste 27 ms,
  1,6 período). A previsão da pose continua usando o atraso até a tela (é o que o olho vê)
- Teste de regressão: `Bug009FilaQuadrosTest` (falhava com 48 ms sem fila; continua falhando
  com a fila do BUG-009: confirmado desligando o desenho no ritmo da tela, 59 ms até o
  compositor)
- Teste manual: não se aplica
- Status: corrigido

## BUG-011: Configurações não fecham com o gesto de voltar nem com o ◯
- Data: 2026-12-14
- Aparelho / Android: Galaxy S20 FE SM-G781B (Android 13), achado pelo usuário
- Passos: tocar na engrenagem da tela VR; nas Configurações, fazer o gesto de voltar do celular
  ou apertar ◯ no controle
- Esperado: volta para a tela VR
- Obtido: fica nas Configurações; só sai pela tela de apps recentes. Na tela VR o gesto de
  voltar também deixou de fechar o app (desde a 1.1.2)
- Causa: `ehDoControle` tomava como controle qualquer aparelho cujas fontes tivessem *algum* bit
  em comum com GAMEPAD/JOYSTICK. O teclado virtual do sistema (de onde vem o gesto de voltar,
  fontes 0x101) tem o bit de "botão" (0x001) em comum com o GAMEPAD (0x401), então o voltar
  virava o ◯/B do controle e era consumido. E nas Configurações o ◯ só servia para o teste do
  controle e para escolher botão, nunca para voltar
- Correção: a fonte só conta como controle se tiver todos os bits do GAMEPAD ou do JOYSTICK
  (`EntradaControle.ehDoControle`, usada nas duas telas). Nas Configurações, o botão da ação
  "Voltar" (padrão ◯) fecha a tela quando nenhuma ação espera um botão novo
- Teste de regressão: `Bug011VoltarConfiguracoesTest`
- Teste manual: TM-006 (passo de sair das Configurações)
