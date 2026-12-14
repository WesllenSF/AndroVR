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
