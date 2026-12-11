# Cardboard SDK (cópia local)

- Origem: https://github.com/googlevr/cardboard — tag `v1.36.0`
- Licença: Apache 2.0 (`LICENSE`)
- Copiado só o necessário para Android: `sdk/` (sem Unity, iOS e projeto Xcode) e `proto/`.
  O `java_api/` (camada Java opcional) e os exemplos não foram copiados.
- Parte Java: módulo Gradle `:cardboard` (`build.gradle.kts` nesta pasta).
- Parte C++: compilada como biblioteca estática dentro da `libandrovr.so`
  (`core/src/main/cpp/CMakeLists.txt`), com OpenGL ES 2/3 e **sem Vulkan**.
- Alterações locais nos fontes devem ser listadas aqui (nenhuma até agora).
