# Testes manuais no óculos

O que só se vê com o óculos no rosto (alinhamento, nitidez, conforto, enjoo). Roda antes de
cada versão no Redmi Note 8 (referência) e, quando fizer sentido, no Galaxy S20 FE.
Cada bug com teste manual ganha um item aqui com âncora `bug-nnn`.

Formato de cada item:

```markdown
### TM-NNN (ou bug-nnn): título
- Aparelho / óculos:
- Passos:
- Esperado:
- Resultado da última execução (data, aparelho, ok/falhou):
```

## Testes gerais

### TM-001: rastreamento 3DoF acompanha a cabeça
- Aparelho / óculos: Redmi Note 8 (referência) e Galaxy S20 FE; qualquer óculos Cardboard
- Passos: abrir o app, pôr no óculos, olhar para os cubos; virar a cabeça devagar e depressa
  para os lados, para cima e para baixo, e inclinar de lado; ficar parado olhando um cubo por
  1 minuto
- Esperado: a cena fica parada no mundo enquanto a cabeça mexe (gira para o lado certo, sem
  atraso visível nem tremedeira); inclinar a cabeça inclina o horizonte na mesma medida;
  parado, a cena não escorrega sozinha (desvio do giroscópio) de forma perceptível em 1 minuto
- Resultado da última execução: ainda não executado

### TM-002: recentralizar segurando o botão do óculos
- Aparelho / óculos: Redmi Note 8 e Galaxy S20 FE; óculos com botão (ou o dedo na tela)
- Passos: virar a cabeça uns 90° para um lado; segurar o botão do óculos por 1 segundo;
  depois apertar o botão rapidamente
- Esperado: depois de 1 s segurando, os cubos passam a ficar na frente de onde se está
  olhando, e o texto de cima mostra "visão recentralizada" por 2 s; o toque rápido não
  recentraliza
- Resultado da última execução: ainda não executado

### TM-003: painel de diagnóstico e engrenagem das configurações
- Aparelho / óculos: Redmi Note 8 e Galaxy S20 FE; qualquer óculos Cardboard
- Passos: fora do óculos, tocar na engrenagem (embaixo, no meio), ligar "Painel de diagnóstico"
  e voltar; pôr no óculos e olhar para o alto; depois desligar o painel pelo mesmo caminho
- Esperado: a engrenagem fica na divisão entre os olhos e não atrapalha a cena; com o painel
  ligado, as três linhas (qps e tempo de quadro, temperatura e bateria, memória) aparecem no
  alto, dá para ler sem forçar e mudam a cada meio segundo; desligado, nada fica no alto, e o
  aviso "visão recentralizada" ainda aparece ao recentralizar
- Resultado da última execução: ainda não executado

### TM-004: atraso movimento → imagem com câmera lenta
- Aparelho / óculos: Redmi Note 8 (meta < 30 ms) e Galaxy S20 FE; sem óculos; outro celular
  que filme em câmera lenta (240 qps; cada quadro do vídeo = 4,2 ms)
- Passos: painel de diagnóstico desligado; abrir o app com a cena de teste; filmar em câmera
  lenta, de perto, a borda do celular e a tela ao mesmo tempo, enquanto se balança o celular
  para os lados (como um pêndulo, ~2 vezes por segundo); no vídeo, achar o quadro em que o
  celular para e inverte o movimento e o quadro em que a imagem dos cubos inverte; repetir em
  5 inversões
- Esperado: diferença média de no máximo 7 quadros do vídeo (30 ms). Como a pose é prevista,
  a imagem pode passar um pouco do ponto na inversão; anotar a diferença e se a imagem "passa
  do ponto"
- Referência da medição pelo app (`MedicaoQuadrosTest`, 2026-12-14): S20 ~31,5 ms do instante
  em que a pose é lida até o quadro aparecer na tela (sem contar o sensor e os pixels; era ~75 ms
  antes do BUG-009)
- Resultado da última execução: ainda não executado

### TM-005: joystick de verdade
- Aparelho / óculos: Redmi Note 8 e Galaxy S20 FE; controle completo Bluetooth ou USB (tipo
  Xbox/PlayStation/genérico), pareado no celular
- Passos: ligar o painel de diagnóstico (engrenagem → Configurações); abrir a tela VR; apertar
  cada botão (A, B, X, Y, L1, R1, L2, R2, apertar os dois analógicos, Start, Select, setas) e
  mexer os dois analógicos e os gatilhos; apertar B várias vezes; desligar o controle com um
  botão apertado
- Esperado: a linha "controle:" do painel mostra o nome do controle, cada botão enquanto está
  apertado e os analógicos indo de -1 a +1 (parados, 0,00); o B nunca fecha o app; ao desligar
  o controle, nenhum botão fica "preso" como apertado
- Sem controle, dá para simular botões pelo adb: `adb shell input gamepad keyevent KEYCODE_BUTTON_A`
- Resultado da última execução: ainda não executado

### TM-006: botões do controle e recentralizar dentro do óculos
- Aparelho / óculos: Galaxy S20 FE e Redmi Note 8; óculos VRBOX; controle PlayStation pareado
- Passos: (1) engrenagem → Configurações → seção "Controle": conferir os nomes PlayStation
  (✕ seleciona, ◯ volta, Options menu, segurar Options recentraliza); trocar para Xbox e voltar;
  apertar botões e mexer os analógicos e gatilhos olhando o "Teste do controle"; tocar em
  "Voltar" e apertar △, depois "Restaurar botões padrão"; sair com o ◯ e, de novo, com o gesto
  de voltar do celular (BUG-011). (2) Celular no óculos: virar ~90° para
  um lado, segurar Options 1 s
- Esperado: (1) o teste mostra cada botão com o nome certo e a ação dele; os analógicos vão de
  -1 a +1; a troca de botão fica salva e o padrão volta; o ◯ e o gesto de voltar levam de volta
  à tela VR. (2) os cubos voltam para a frente; um
  toque curto em Options não recentraliza
- Resultado da última execução: ainda não executado

### TM-007: correção da curvatura da lente
- Aparelho / óculos: Galaxy S20 FE e Redmi Note 8; óculos VRBOX
- Passos: engrenagem → Configurações → ligar "Correção da curvatura da lente"; voltar e pôr o
  celular no óculos; olhar as linhas do chão e as bordas dos cubos perto das bordas da visão;
  comparar com a correção desligada
- Esperado: ligada, as linhas retas ficam retas (sem o efeito "abaloado") ou bem mais retas que
  desligada; nada de imagem dupla nova. Com as medidas padrão (Cardboard V1) a correção pode
  ficar forte ou fraca demais para o VRBOX: o ajuste fino vem com a calibração (1.3.4)
- Resultado da última execução: ainda não executado
