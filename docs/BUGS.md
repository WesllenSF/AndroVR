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
