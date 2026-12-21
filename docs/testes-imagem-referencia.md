# Testes de imagem de referência

Comparam a imagem gerada (por olho, com um perfil conhecido) com uma imagem salva e aprovada.
Pegam mudanças visuais que um teste numérico não pega (cruz deslocada, borda cortada, distorção
errada).

## Onde ficam
- Referências aprovadas: `core/src/test/referencias/<nome>.png` (versionadas no git).
- Comparador: `core/src/main/cpp/nucleo/imagem.h` (`comparar`, com tolerância por canal e
  por quantidade de pixels).
- PC: `core/src/test/cpp/referencia.h` → `confereReferencia(nome, imagem, tolerancia)`.
- Celular: `core/src/androidTest/.../ReferenciaImagem.kt` → `ReferenciaImagem.confere(...)`.
  As mesmas PNGs entram como assets do teste.

## Quando falha
- PC: grava `build/testes-cpp/referencias-falhas/<nome>.obtida.png` e
  `<nome>.diferencas.png` (imagem obtida escurecida, pixels diferentes em vermelho).
- Celular: grava `<nome>.obtida.png` em
  `/sdcard/Android/data/com.androvr.core.test/files/referencias-falhas/`
  (`adb pull` para ver).

## Criar ou atualizar uma referência
1. Rodar `scripts/testes-cpp.sh`: sem referência, o teste falha e grava a imagem obtida.
2. **Conferir a imagem obtida visualmente e pedir aprovação ao usuário.**
3. Aprovada: `ATUALIZAR_REFERENCIAS=1 build/testes-cpp/testes_nucleo.exe --gtest_filter='*Referencia*'`
   e rodar a suíte de novo. Não aprovada: apagar as imagens obtidas.
4. Mudança de referência vai no commit com a explicação do porquê.

## Tolerância
- Imagens geradas só com contas inteiras (como a grade de calibração): tolerância zero, e o
  celular tem que dar exatamente a mesma imagem que o PC.
- Imagens desenhadas pela GPU (a partir da tarefa 0.4.3): usar tolerância pequena por canal,
  porque cada GPU arredonda de um jeito.

## Referências atuais
| Nome | O que é | Aprovada |
| --- | --- | --- |
| `grade_calibracao_640x360` | Grade de calibração, tamanho pequeno | 2026-12-11 |
| `grade_calibracao_1170x1080` | Grade de calibração, um olho do Redmi Note 8 | 2026-12-11 |
| `padrao_alinhamento_2340x1080` | Padrão de alinhamento dos dois olhos (cruz e tracinhos vermelhos no esquerdo, azuis no direito) | 2026-12-18 |
| `tela_alinhamento_perfil_padrao_2340x1080` | Padrão pela lente, perfil Cardboard V1, tela do Redmi (409 ppi) | 2026-12-18 |
| `tela_alinhamento_perfil_ajustado_2340x1080` | Padrão pela lente, perfil com deslocamento, lentes a 63 mm e máscara | 2026-12-18 |

## Tela final no celular (tarefa 1.2.4)
A tela depende do tamanho e da densidade de cada aparelho, então no celular não há PNG guardado:
`ReferenciaPerfilTest` (app) mostra o padrão de alinhamento, captura a tela que a GPU desenhou e
compara com `Nucleo.comporTela` (o mesmo compositor por software que gera as referências do PC),
com a tela do próprio aparelho. Tolerância: 24 por canal em até 0,1% dos pixels (no emulador com
GTX 1070 a diferença máxima foi 2). Na falha grava `<nome>.gpu.png` e `<nome>.software.png` em
`/sdcard/Android/data/com.androvr.test/files/referencias-falhas/`.
