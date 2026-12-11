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
