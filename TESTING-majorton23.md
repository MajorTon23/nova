# Testes na câmera: NOVA majorton23 (GX85, firmware 1.3)

## Situação em 30/12/2026

Aprovado na GX85 com firmware 1.3 até o .38, exceto o Snap focus, que não foi testado. Do .6 ao .21, a aprovação veio de uma bateria geral única. Por isso, os itens dessas versões abaixo seguem sem marca individual. A lista de LUTs foi testada com 98 arquivos, não com 255.

## Antes do primeiro teste

1. Copie todo o cartão, menos `DCIM`, para `~/nova-backup/elaina-<data>/`.
2. Troque só `NOVA13.BIN` (e `NOVA12.BIN`). Não troque `GX80LDR.BIN` nem a pasta `LUTS`.
3. Depois de cada troca, tire a bateria por 10 segundos. Desligar pelo botão não basta.

Para voltar: copie de volta os arquivos do backup, tire a bateria por 10 segundos e ligue.
Para pular o NOVA uma vez: segure DISP. ao ligar.

## Etapa 1

Teste um build de cada vez, na ordem. Cada um inclui o anterior.
Em todos: About deve mostrar `1.0.0-cn.20261221` e, na linha Build, `majorton23.N`.

### majorton23.1: linha de intensidade do filme

- [x] A câmera liga normalmente e suas configurações continuam lá.
- [x] Carregue um filme e volte à Home com o foco no cartão do filme. A linha "100% · LUT Off" aparece inteira, dentro da moldura.
- [x] Mude a intensidade (por exemplo, 50%). A linha e a barra acompanham.

### majorton23.2: Monochrome neutro

- [x] Carregue Monochrome (prateleira LUMIX) e fotografe algo cinza ou branco. O JPEG não tem tom azulado.
- [x] Repita com L.Monochrome.
- [x] Volte para um filme colorido. A cor volta ao normal.

Risco: os dois looks agora dependem do `NOVALUTS.BIN` do cartão. Se faltar, aparece "Film LUT not found".

### majorton23.3: grão das fotos ao ligar

- [x] Ligue o grão (High), espere alguns segundos com o menu fechado, desligue, tire a bateria por 10 segundos e ligue. Sem abrir o menu, tire uma foto: o JPEG tem grão.
- [x] Repita desligando e ligando só pelo botão.
- [x] Ponha o grão em Off, tire a bateria por 10 segundos, ligue e fotografe: sem grão.
- [x] Tire umas 10 fotos seguidas, incluindo RAW+JPEG. Nada trava e os arquivos abrem.

Risco: é o build mais delicado, porque o grão passa a ser aplicado durante a inicialização. O código antigo evitava isso por não ter sido testado na câmera.
Um filme com grão próprio também o ativa ao ligar, mesmo sem você mexer em Grain.
Se travar ao ligar: ligue segurando DISP. e volte ao build .2.

### Resultado da Etapa 1 (27/12/2026): aprovada

- .1: aprovado pelo testador.
- .2: `P1000520` (Monochrome) e `P1000521` (L.Monochrome) com Cb/Cr exatamente 0 em todos os pixels; `P1000522` (Portra 400) com cor normal.
- .3: `P1000523` e `P1000524` com grão (ruído 16,6 nos meios-tons), `P1000525` sem grão (0,7). 203 fotos RAW+JPEG no dia, todos os JPEGs decodificam por inteiro.
- Observação em aberto: na primeira ligada com o .3 a tela apagou e voltou, uma única vez. Causa não determinada. Se repetir, anotar se foi antes ou depois do logo e se a bateria tinha sido retirada.

## Etapa 2

Antes: copie o `NOVA.CFG` atual do cartão para o backup. Ele não é apagado nem alterado, é só garantia.

### majorton23.4: configurações em NOVA.SAV

- [x] Primeira ligada: a câmera liga normalmente, sem aviso de configuração, e tudo continua como estava (filme, Grain, favoritos, recentes, tecla que abre o NOVA).
- [x] Espere 10 segundos na tela de fotografar, desligue e veja o cartão no computador: existe `NOVA.SAV` com 12.288 bytes, e o `NOVA.CFG` continua lá.
- [x] Mude o filme e o Grain, feche o menu, espere 10 segundos, desligue, tire a bateria por 10 segundos e ligue. As mudanças foram mantidas.
- [x] Repita umas 3 vezes com mudanças diferentes, para usar as duas cópias.
- [x] Tools > NOVA settings mostra "Saved" ou "Up to date".
- [x] Fotografe umas 10 vezes em RAW+JPEG logo depois de mudar algo. Nada trava.

Avisos possíveis ao ligar: "Settings: backup copy used", "Settings: old NOVA.CFG used" ou "Settings damaged: defaults used". Nenhum deve aparecer em uso normal. Se aparecer, guarde uma cópia do `NOVA.SAV`.

Risco: é a primeira vez que o NOVA grava as configurações por cima de um arquivo existente nesta câmera. O PC simula a lógica e os cortes de energia, não o sistema de arquivos da Panasonic.
Voltar ao .3: ele lê o `NOVA.CFG`, com as configurações de antes do .4. Ao retornar ao .4, vale o `NOVA.SAV`.

### majorton23.5: atalhos para filmes e LUTs

- [x] Interface mostra "Open Film with" e "Open LUT with", os dois em Off. A tecla que abre o NOVA continua a mesma.
- [x] Escolha uma tecla livre para Film. Feche o menu e segure a tecla: abre direto na prateleira de filmes. Fn2 volta para a Home.
- [x] Escolha a outra tecla livre para LUT e segure: abre Live LUT.
- [x] Um toque curto em cada uma das três teclas ainda faz a função normal da câmera.
- [x] Tente escolher para Film a tecla do NOVA: aparece "Key already used by: Open NOVA with".
- [x] Desligue, tire a bateria por 10 segundos e ligue: os atalhos continuam.

Observação: segurar DISP. enquanto a câmera liga continua pulando o NOVA. O atalho só vale depois que ele iniciou.

### Não executado no computador

O emulador do repositório precisa de dumps de memória que não temos. `test/boot/emu_boot.py` e `emu_cfgrt.py` ainda esperam a gravação em `NOVA.CFG` e precisariam ser adaptados. No lugar: `host/test_sav.sh` e `host/test_keys.sh`.

### Resultado da Etapa 2 (27/12/2026): aprovada

- .4: aprovado pelo testador. No cartão, as duas cópias do `NOVA.SAV` estavam íntegras (gravações 2 e 3), as 116 configurações vieram do `NOVA.CFG`, e as 10 fotos RAW+JPEG (`P1000726` a `P1000735`) estavam sem corrupção.
- .5: aprovado pelo testador. Depois do teste, a leitura do código revelou um defeito: após cerca de 9 usos fechando com X ou meio disparo, o atalho abria a tela errada. Corrigido no .6.
- Ocorrência ao iniciar o teste do .4: ver P1 em "Pendências para o final".

## Etapa 3

### majorton23.6: onde o NOVA abre

- [ ] Interface mostra "NOVA opens at" em "Last screen". Assim, tudo funciona como antes.
- [ ] Mude para "Home". Abra os filmes pelo atalho, feche com meio disparo e segure a tecla do NOVA: abre na tela inicial.
- [ ] Repita vindo do Live LUT e de uma página qualquer.
- [ ] Use o atalho de filmes 10 vezes, fechando sempre com meio disparo. Depois use o de LUT: abre Live LUT, e Fn2 volta para a tela inicial.
- [ ] Desligue, tire a bateria por 10 segundos e ligue: a escolha foi mantida.

## Etapas 3 a 5 e correção da partida

Compilados em 28/12/2026 sem teste na câmera entre um e outro. Teste na ordem. Se um falhar, pare nele e volte ao anterior: o problema está no que aquele build acrescentou.

### majorton23.7: receitas

Antes: copie a pasta `NOVAREC` de teste (R1, R2, R3 e a R8 quebrada de propósito) para a raiz do cartão.

- [ ] Carregue um filme qualquer e anote qual é. Abra Tools > Recipes: aparecem R1 Warm Portrait, R2 Punchy Slide e R3 Soft BW. R8 aparece como inválida.
- [ ] Passe por R1, R2 e R3: a imagem ao vivo muda a cada uma. R8 não muda nada.
- [ ] Aperte DISP. (prévia ao vivo) e depois PLAY: alterna entre a receita e o look de antes.
- [ ] Saia com Fn2 sem confirmar: volta exatamente o filme anotado. Repita saindo com meio disparo.
- [ ] Escolha R1 com SET, feche e tire uma foto: o look é o da R1.
- [ ] Atribua a função Fn "Recipe picker" a uma tecla e use: abre a mesma lista.
- [ ] Sem a pasta NOVAREC no cartão, a tela avisa que não há receitas e nada trava.

### majorton23.8: nome do filme no JPEG

- [ ] Tools mostra "Film name in JPEG" **desligado**. Tire 2 fotos assim.
- [ ] Ligue. Com um filme carregado, tire 3 fotos em RAW+JPEG e espere 10 segundos sem mexer.
- [ ] Faça uma rajada de 10 fotos e espere 30 segundos.
- [ ] Tire uma foto e desligue a câmera na hora (menos de 4 segundos). A foto deve abrir normal; só fica sem o nome.
- [ ] Todas as fotos abrem na câmera e no computador. Os RAW abrem no seu editor.
- [ ] Deixe o cartão no Mac para eu conferir os arquivos.

### majorton23.9: filme salvo pelo nome

- [ ] Ao ligar, o filme, os favoritos e os recentes são os mesmos do .8.
- [ ] Troque de filme, tire a bateria por 10 segundos e ligue: o filme voltou.
- [ ] Marque e desmarque um favorito: a prateleira Favorites acompanha.

### majorton23.10: looks Leica e Fuji

**Este pacote troca também o `NOVALUTS.BIN`.** Guarde o antigo.

- [ ] Antes de copiar o `NOVALUTS.BIN` novo: tente carregar Leica Vivid. A câmera recusa com "Film LUT not found" e o filme em uso continua.
- [ ] Copie o `NOVALUTS.BIN` novo. Leica Vivid e Natural (Colour), Monochrome e Monochrome HC (B&W) carregam e mudam a imagem.
- [ ] PRO Neg. Std e PRO Neg. Hi, da Fujifilm, estão em Colour e carregam.
- [ ] Os dois monocromáticos não têm tom de cor na tela nem na foto.
- [ ] Seu filme salvo, seus favoritos e recentes não mudaram. Seus LUTs do cartão continuam na lista.

### majorton23.11: reprodução em alta qualidade

- [ ] Com "High quality playback" **desligado**, a reprodução é igual à de antes.
- [ ] Ligue. Reveja 10 fotos novas em tela cheia: abrem, mais nítidas e talvez um pouco mais devagar.
- [ ] Dê zoom, passe rápido por 30 fotos, abra a grade de miniaturas e um vídeo: nada trava.
- [ ] Reveja fotos antigas e, se tiver, uma de outra câmera ou editada no computador.
- [ ] Desligue a opção: volta ao normal sem reiniciar.

### majorton23.12: som do obturador

Antes: copie o `SHUTTER.WAV` de teste para a raiz do cartão.

- [ ] Com a opção **desligada**, o som da câmera é o de sempre, mesmo com o arquivo no cartão.
- [ ] Ligue SHUTTER.WAV, feche o menu e espere 10 segundos: "Current sound" mostra SHUTTER.WAV. O arquivo `NOVASND.BIN` aparece no cartão.
- [ ] Foto com obturador eletrônico e som ligado na câmera: toca o som novo.
- [ ] Foto com obturador mecânico: toca o som novo. "Mechanical shutter" em Off não toca, e Low e High mudam o volume.
- [ ] Faça uma rajada e um vídeo: sem travar e sem som no meio do vídeo.
- [ ] Desligue a opção: volta o som original.

Não publique o `NOVASND.BIN`: ele contém o som original da Panasonic.

### majorton23.13: NOVA sobe ao ligar

- [ ] Ligue, espere o NOVA aparecer e desligue em menos de 2 segundos. Ligue de novo: o NOVA sobe (antes, pulava).
- [ ] Ligue e comece um vídeo logo que der. Pare depois de 10 segundos, desligue e ligue: o NOVA sobe.
- [ ] Ligue e desligue 10 vezes, com cerca de 10 segundos ligada em cada uma: o NOVA sobe nas 10.
- [ ] Segurar DISP. ao ligar ainda pula o NOVA uma vez.
- [ ] Se falhar alguma vez: **não religue**. Desligue, copie o `NOVA.RUN` do cartão e anote o que fez antes.

### majorton23.14: revisão de segurança

- [ ] Menu em português (ou no idioma da câmera) aparece igual ao de antes, sem texto cortado de forma estranha.
- [ ] Seus LUTs do cartão, o filme salvo, os favoritos e os recentes continuam iguais.
- [ ] Mude um ajuste no menu da câmera (por exemplo, o Photo Style), desligue e ligue: o ajuste fica como você deixou.
- [ ] Com "Film name in JPEG" ligado, tire 5 fotos e espere 10 segundos. Abra as fotos na câmera e no computador.
- [ ] Com SHUTTER.WAV ligado, o som continua tocando.
- [ ] Se você usa "Camera menu theme": o menu da câmera continua com o tema.
- [ ] Grave um vídeo curto na qualidade que você usa e reveja na câmera.

O que mudou: o NOVA não carrega mais o `NOVACS01.BIN` na câmera ao ligar. Detalhes em `docs/majorton23/security-review.md`.

### majorton23.15: até 255 LUTs no cartão

Antes: deixe seus 97 LUTs onde estão, soltos em `LUTS`. Copie `pacotes/luts-teste/versao1/ZTROCA.CUB` e `pacotes/luts-teste/ZQUEBRA.CUB` para `LUTS`.

- [ ] Ainda no build anterior, ligue 3 vezes e anote os segundos até o NOVA ficar pronto. Repita neste build: o tempo é parecido.
- [ ] Live LUT > On the card mostra 99 (os 97 mais os 2 de teste), em ordem alfabética. Antes apareciam só 11.
- [ ] Desça até o fim da lista e volte: não trava e nenhum nome aparece trocado.
- [ ] Carregue um LUT do começo, um do meio e um do fim: a imagem muda nos três. Na primeira vez pode levar alguns segundos.
- [ ] Carregue de novo um dos três: agora entra mais rápido.
- [ ] Seu LUT salvo, seus favoritos e suas receitas continuam certos.
- [ ] Marque como favorito um LUT do fim da lista, tire a bateria por 10 segundos e ligue: continua lá.
- [ ] ZQUEBRA: tente carregar. Aparece como "NOT USABLE" e os outros continuam funcionando.
- [ ] Carregue ZTROCA (imagem avermelhada) e desligue. No computador, substitua pelo de `versao2`. Ligue: a imagem fica azulada.
- [ ] Com um LUT do cartão ativo, tire 5 fotos e grave 10 segundos de vídeo: abrem normais.
- [ ] Fotografe logo depois de ligar, enquanto o NOVA prepara os LUTs: a câmera responde como sempre.

### majorton23.16: pastas viram categorias

Primeiro, sem mudar nada no cartão:

- [ ] Os 97 LUTs soltos aparecem em On the card, como no .15.

Depois, organize o cartão no computador, a partir da pasta `majorton23`:

```
python3 tools/organize_luts.py /Volumes/LUMIX            (só mostra o que faria)
python3 tools/organize_luts.py /Volumes/LUMIX --apply    (move)
```

Os nomes das pastas são sugestões minhas. Para trocar, edite `tools/lut-folders.txt` antes (até 8 letras ou números).

- [ ] O Live LUT mostra uma categoria por pasta: FILMCOR, FILMPB, FOTOCOR, FOTOPB, FUJI, JAPCOR, JAPPB, LEICA e LEICALUX.
- [ ] Os números ao lado das categorias, somados aos de On the card, dão o total de LUTs do cartão.
- [ ] Abra três categorias e carregue um LUT de cada: a imagem muda.
- [ ] O LUT salvo, os favoritos e as receitas de antes da organização continuam funcionando, sem marcar de novo.
- [ ] Copie um mesmo LUT para duas pastas: aparecem os dois, cada um com o nome da sua pasta. Marque só um como favorito: o outro não fica marcado.
- [ ] Tire a bateria por 10 segundos e ligue: o LUT ativo e os favoritos voltaram.

### majorton23.17: prévia dos LUTs do cartão no menu

- [ ] Interface > "LUT previews in the menu" vem **desligado**. Assim, um LUT ainda não lido mostra "PREVIEW NOT READY YET" e tudo age como no .16.
- [ ] Ligue. Pare num LUT ainda não lido: aparece "PREPARING…" com a porcentagem subindo, e depois as cores do LUT. Anote os segundos (minha estimativa, sem medida na câmera, é de uns 4).
- [ ] Desça rápido por 20 LUTs: a lista não engasga.
- [ ] Durante o "PREPARING…", aperte uma seta: a câmera responde na hora.
- [ ] Durante o "PREPARING…", feche com meio disparo e tire uma foto: normal.
- [ ] Durante o "PREPARING…", feche o menu e comece um vídeo de 10 segundos: normal.
- [ ] Desligue a opção e use o menu por um minuto: igual ao .16.

### majorton23.18: correções trazidas de outros forks

Antes: copie `pacotes/luts-teste/ZDOMAIN.CUB` para `LUTS`.

- [ ] Mude um ajuste, feche o menu, espere 10 segundos e tire a bateria. Ao ligar, o ajuste está salvo.
- [ ] ZDOMAIN: ao tentar carregar, é marcado como "NOT USABLE". Seus LUTs continuam carregando.
- [ ] Troque de filme e de LUT 20 vezes seguidas com a imagem ao vivo na tela: sem cores estranhas nem travamento.
- [ ] Numa lista longa, com as dicas de teclas no rodapé, desça até o último item: ele aparece inteiro.
- [ ] Se você usa "Save / restore camera settings": restaure e espere 10 segundos. Os ajustes da câmera e os do NOVA ficam certos. Se não usa, pule.

A nova tentativa de salvar a cada 30 segundos, quando o cartão recusa a gravação, foi testada só no computador.

### majorton23.19: hora do salvamento e "Apply at start-up"

- [ ] Confira o relógio da câmera. Mude um ajuste, feche o menu, espere 10 segundos e abra Tools: "NOVA settings" mostra "Saved" com a data e a hora certas.
- [ ] O texto cabe na linha e no painel ao lado, também no idioma que você usa.
- [ ] Tire a bateria por 10 segundos e ligue: mostra "Up to date" com a mesma hora.
- [ ] Interface: "Apply at start-up" está logo abaixo de "NOVA Fn", com o mesmo valor de antes, e saiu de dentro da página NOVA Fn.
- [ ] Com uma função no botão Fn e "Apply at start-up" ligado, tire a bateria por 10 segundos e ligue: o botão já funciona sem abrir o menu.
- [ ] Desligue "Apply at start-up", tire a bateria por 10 segundos e ligue: a função do Fn não é instalada sozinha.
- [ ] Volta de versão: coloque o .14 e ligue. Filme e ajustes estão lá; os LUTs em pastas não aparecem, é esperado. Volte ao .19: tudo de volta, e só o LUT ativo pode ter que ser escolhido de novo.

### majorton23.20: remover receita

Relato do testador (28/12/2026): uma receita aplicada não tinha como ser retirada. Premissa do projeto: tudo que se liga também se desliga.

- [ ] Uma receita aplicada no .19 aparece como "APPLIED", e SET a remove: sem filme e sem ajustes.
- [ ] Com um filme carregado, aplique uma receita e remova: volta o filme, com os ajustes de antes.
- [ ] Uma receita por cima de outra: remover volta ao look de antes da primeira.
- [ ] Aplique, tire a bateria por 10 segundos, ligue e remova: volta o look de antes.
- [ ] Mude um ajuste com a receita em uso: aparece "CHANGED", e AF em qualquer linha a remove.
- [ ] Unload na Home avisa que o resto da receita continua ligado.

### majorton23.21: "NOVA ready" em toda ligada

Relato do testador (28/12/2026): ligando só pela chave, a mensagem nem sempre aparecia. Ela esperava a câmera redesenhar a tela e desistia em 3 segundos. Teste no computador: `developer/test/ready/run.sh`.

- [ ] Ligue e desligue 10 vezes só pela chave: "NOVA ready" aparece nas 10, por uns 3 segundos.
- [ ] Tire a bateria por 10 segundos e ligue, 3 vezes: aparece nas 3.
- [ ] Ligue em reprodução e aperte o disparador até a metade em menos de 15 segundos: a mensagem aparece na tela de fotografar.
- [ ] Interface > "Start-up indicator" em Off: a mensagem não aparece. Volte para "LED + Screen".

### majorton23.22: limpar os ajustes do look

Relato do testador (28/12/2026): depois de receitas aplicadas no .19 e de trocar de filme, sobraram Contrast +10, Strength 70% e Grain Off (valores da R2), sem nenhuma receita para remover. No .21, aplicar e remover a R2 com o Portra 400 devolveu tudo como antes: aprovado na câmera.

- [x] Fine-tune > "Reset look adjustments" mostra "None" sem ajustes e "Changed" com algum.
- [x] Com Strength 70%, Contrast +10, Grain Off, WB warmth +3 e um ajuste no HSL, use a opção: tudo volta ao neutro, e o filme e o LUT continuam.
- [x] "Cancel" não muda nada.
- [x] Com uma receita em uso, use a opção e depois remova a receita: volta o filme de antes, sem ajustes.
- [x] Tire a bateria por 10 segundos e ligue: continua limpo.

### majorton23.23: categorias de filme no Try live

- [x] Em Film, aperte DISP. (Try live): a faixa mostra a categoria, com ▲▼ ao lado, e o filme.
- [x] ▲ e ▼ trocam a categoria sem sair do Try live, e a imagem muda para o filme dela.
- [x] ◀ ▶ e o disco continuam trocando o filme dentro da categoria.
- [x] Se Favorites ou Recent estiver vazia, ela é pulada. Com pelo menos um favorito, Favorites aparece.
- [x] Deslizar o dedo para cima ou para baixo na tela também troca a categoria.
- [x] DISP. ou Fn2: volta o filme que estava antes, e a lista fica na categoria em que você parou.
- [x] SET: o filme da tela fica carregado.
- [x] Troque de categoria várias vezes seguidas, rápido: a câmera não trava nem mostra a imagem com cor errada.

### majorton23.24: destaque nas listas longas

Relato do testador (28/12/2026): em Interface, ▲ logo ao entrar ia para a última opção e o destaque sumia.

- [x] Interface: logo ao entrar, aperte ▲. Vai para a última opção, com o destaque nela e a explicação no painel da direita.
- [x] Continue subindo até a primeira opção: o destaque acompanha o caminho todo.
- [x] Na última opção, aperte ▼: volta para a primeira, com o destaque. Repita a volta completa três vezes.
- [x] Segure ou aperte ▲▼ rápido, passando pelo começo e pelo fim da lista: ao parar, o destaque está na opção certa.
- [x] Live LUT, em uma categoria com muitos LUTs: o mesmo, com ▲ logo ao entrar.
- [x] O mesmo em Colour & FX, Video, Exposure & Focus, Tools, Fine-tune e About.
- [x] Se usar o menu clássico (Menu style): a barra acompanha a opção ao dar a volta na lista.

### majorton23.25: data do salvamento inteira

Relato do testador (29/12/2026): o salvamento e a data funcionam, também depois de tirar a bateria, mas "Up to date" com a data não cabia na linha nem no painel. O testador aprovou tudo o que vem antes da sessão 4 da bateria geral.

- [x] Tools, em "NOVA settings": mude um ajuste, feche o menu, espere 10 segundos e abra Tools. Aparece "Saved" e, na linha de baixo, a data com a hora, inteiras.
- [x] O painel ao lado mostra o mesmo, em duas linhas, com a explicação logo abaixo.
- [x] Tire a bateria por 10 segundos e ligue: "Up to date" em cima e a mesma data e hora embaixo, nos dois lugares.
- [x] Mude um ajuste e volte a Tools sem fechar o menu: "Saving after the menu closes" aparece inteiro.
- [x] About: em "NOVA", o painel ao lado mostra a versão inteira (1.0.0-cn.20261221).

### majorton23.26: NOVA Fn com o botão segurado

Relato do testador (29/12/2026): em Fn3 e Fn4, a função do NOVA entrava em conflito com a função original do botão. Sugestão do testador: acionar segurando, como em MENU, DISP. e Fn1. O restante da bateria geral foi aprovado. No cartão: 66 JPEG e 5 vídeos sem erro, e `NOVA.SAV` com as duas cópias íntegras.

- [ ] Interface > NOVA Fn: "Fn1 to Fn4 run it on" mostra "Hold".
- [ ] NOVA Fn A: botão Fn3, função "Recipe picker" (é o que já está salvo no seu cartão). Feche o menu e **segure** Fn3 por meio segundo: abre a lista de receitas.
- [ ] Aperte Fn3 rápido: faz só a função original da câmera, sem abrir o NOVA.
- [ ] Troque o botão para Fn4 e repita os dois: segurar abre as receitas; o toque rápido faz a função original (LVF/monitor).
- [ ] Na reprodução de fotos e nos menus da câmera, Fn3 e Fn4 funcionam como sempre.
- [ ] "Apply at start-up" ligado, bateria fora por 10 segundos: segurar funciona sem abrir o menu antes.
- [ ] "Apply at start-up" desligado, bateria fora: segurar não chama o NOVA, e o botão é só da câmera.
- [ ] Ponha o botão em Off: o Fn volta a ser só da câmera. Depois, deixe tudo como prefere.
- [ ] Fn de toque: na câmera, deixe as abas Fn de toque visíveis. Em NOVA Fn B escolha "Touch Fn5" e "Recipe picker". Toque no ícone Fn5 na tela: abre as receitas? Anote também como o ícone aparece: ____
- [ ] Se o de toque funcionar, ponha em Off: o Fn5 volta à função original.

### majorton23.27: a tela aberta pelo Fn não fecha mais sozinha

Relato do testador (29/12/2026, .26): segurar aciona o NOVA e o toque rápido faz a função original, mas a lista de receitas piscava e sumia.

- [x] NOVA Fn A em Fn4 com "Recipe picker" (é o que está salvo no seu cartão). **Segure** Fn4 por meio segundo e solte: a lista de receitas abre e **continua na tela**.
- [x] Na lista aberta assim: ▲▼ mudam de receita, SET aplica, e Fn2 fecha e volta à imagem da câmera.
- [x] O mesmo com Fn3: segurar abre e a lista fica; o toque rápido faz a função original.
- [x] Troque a função para "Open NOVA" e segure: o menu do NOVA abre e fica na tela. Repita 5 vezes, abrindo e fechando.
- [x] Continue segurando o botão por 3 segundos depois que a tela abrir: ela não pisca nem fecha.
- [x] Na reprodução de fotos e nos menus da câmera, Fn3 e Fn4 funcionam como sempre.
- [x] "Apply at start-up" ligado, bateria fora por 10 segundos: segurar funciona sem abrir o menu antes.
- [x] "Apply at start-up" desligado, bateria fora: segurar não chama o NOVA, e o botão é só da câmera.
- [x] Ponha o botão em Off: o Fn volta a ser só da câmera. Depois, deixe tudo como prefere.
- [x] Fn de toque: na câmera, deixe as abas Fn de toque visíveis. Em NOVA Fn B escolha "Touch Fn5" e "Recipe picker". Toque no ícone Fn5 na tela: a lista abre e fica? Anote também como o ícone aparece: ____
- [x] Se o de toque funcionar, ponha em Off: o Fn5 volta à função original.

### majorton23.28: Night mode pelo botão Fn

Relato do testador (30/12/2026, .27): todos os itens do Fn aprovados, menos o Night mode, que não mudava nada. O atalho só funcionava depois de a opção ter sido ligada uma vez pelo menu.

- [x] NOVA Fn A em Fn4 com "Night mode". Feche o menu e **segure** Fn4: a tela fica vermelha e aparece o aviso "Night mode: monitor + LVF".
- [x] Segure de novo: a cor volta ao normal, com o aviso "Night mode off".
- [x] Ligue pelo Fn e abra Interface > Night mode: "Monitor in red" e "LVF in red" estão ligados. Desligue os dois ali: a cor volta ao normal.
- [x] Só pelo menu, sem o Fn: ligue "Monitor in red". A tela fica vermelha? Se não ficar, o problema é a opção, e não o atalho. Resultado: ____
- [x] Com o Night mode ligado, olhe pelo visor (LVF): também fica vermelho. Ao afastar o olho, a tela continua vermelha.
- [x] Tire uma foto com ele ligado e veja no computador: a foto sai com as cores normais. Só a tela fica vermelha.
- [x] Desligue, espere 10 segundos com o menu fechado, tire a bateria e ligue: a tela está com as cores normais.

### majorton23.29: botões das subpáginas do menu estilo câmera (de DylanEhv, PR frxncyyy/nova#67)

No menu estilo câmera, SET em um item de liga/desliga ou de escolha dentro de uma subpágina não abria nada.

- [x] Em Interface > Menu style escolha "Lumix S9". Abra o menu com um toque curto em MENU.
- [x] Aba NOVA (estrela) > Interface > página 2 > **Night mode**. SET em "Monitor in red" abre a janela ON / OFF. Escolha ON: a tela fica vermelha e a linha mostra ON.
- [x] O mesmo em "LVF in red" e em "Brightness to red". Na janela aberta, Fn2 sai sem mudar o valor.
- [x] Pelo toque: tocar na linha também abre a janela, e tocar no valor escolhe.
- [x] Aba NOVA > Exposure & Focus > página 2 > **AF point scope**. SET em "Display" abre três opções. Escolha outra: a linha mostra a nova.
- [x] Deixe "Monitor in red" em ON, feche o menu, espere 10 segundos, desligue e ligue. A linha continua em ON. A tela só volta vermelha sozinha se "Apply at start-up" estiver ligado: é o comportamento de antes.
- [x] Desligue "Monitor in red" e "LVF in red" ali mesmo: a cor volta ao normal.
- [x] Volte "Display" e "Menu style" para o que você usa.

### majorton23.30: bateria em % (de mockery903, NOVA G80, commit 4192fb0)

Estimativa pela tensão da bateria, só leitura. Endereço confirmado no firmware 1.2 e 1.3: a tarefa da bateria grava a tensão em `0x40a00` (1.3: `0x2a34d8` e `0x2a359c`). Faixas das barras da GX85, na tabela `0x5250e`: 7,56 / 7,12 / 6,66 V (na G80 são 7,50 / 7,07 / 6,56 V).

- [x] Depois de instalar, sem mexer em nada: nenhuma cápsula de bateria aparece (vem em Off).
- [x] Interface > **Battery % (estimate)** em "Always". Feche o menu: aparece "BATT" com a %, à esquerda, embaixo da cápsula do filme.
- [x] Compare com as barras da câmera. 3 barras: 65% ou mais. 2 barras: de 35% a 65%. 1 barra: de 0% a 35%. Anote o que viu: 3 barras ____, 2 barras ____, 1 barra ____
- [x] Grave 1 minuto. O número pode cair um pouco e voltar depois. Não deve ficar pulando. Antes ____, durante ____, depois ____
- [x] Mude para "When low". Com mais de 40% ela some. Em 30% ou menos ela aparece.
- [x] Se tiver um adaptador de tomada para a câmera: com ele ligado, a cápsula some. Se mostrar 100%, anote.
- [x] Desligue, tire a bateria por 10 segundos e ligue: a opção continua como você deixou.
- [x] Ponha em Off: a cápsula some.
- [x] A cápsula do filme e as guias de enquadramento continuam como antes.

### majorton23.31: moldura vermelha de gravação (de DylanEhv, PR frxncyyy/nova#68)

No visor a moldura ficava pequena, e os ícones da câmera na borda escondiam pedaços dela. Agora ela tem o tamanho da tela em uso e passa por baixo dos ícones.

- [x] Interface > **Red frame while recording** em ON. Grave alguns segundos olhando o monitor: moldura vermelha na borda toda, com os ícones da câmera por cima.
- [x] Pare de gravar: a moldura some inteira, sem sobrar risco vermelho.
- [x] Grave olhando pelo visor: a moldura cobre a imagem toda, até as bordas.
- [x] Durante uma gravação, troque entre monitor e visor umas 5 vezes: a moldura muda de tamanho, sem sobrar pedaço da outra.
- [x] Com "Frame guide", "Safe area", a cápsula do filme e a da bateria ligados, grave: tudo continua no lugar.
- [x] Veja o vídeo no computador: a moldura não aparece nele, e a gravação não teve falhas.
- [x] Sem gravar, nenhuma moldura. Com a opção em OFF, gravar não mostra moldura.

### majorton23.34: cápsulas fixas à esquerda, abaixo do modo da câmera

No .31 a grade da câmera escondia a cápsula do filme. No .32 as cápsulas procuravam outro lugar, e com o indicador de nível a da bateria não parava quieta. No .33 ficaram fixas à esquerda, no meio da altura. Agora ficam no canto de cima: a do filme logo abaixo do indicador de modo (P, A, S, M) e a da bateria embaixo dela. Linhas e ícones da câmera passam por cima delas.

- [x] Filme ou LUT escolhido, bateria em "Always", grade e indicador de nível ligados. Feche o menu: as duas cápsulas aparecem à esquerda, uma embaixo da outra. A do filme começa abaixo do indicador de modo (o "A"), sem encostar nele.
- [x] "Frame guide" em 2.39:1: em 3:2 e 16:9 a linha de cima passa entre as duas cápsulas. Em 4:3 ela chega até a da bateria e continua depois dela.
- [x] Escolha um filme de nome comprido: veja se algum ícone da segunda linha da câmera fica em cima do nome. Se ficar, fotografe.
- [x] Incline a câmera para todos os lados por uns 20 segundos: as cápsulas não saem do lugar, não piscam e não somem. O nível e a grade continuam inteiros, sem rastro.
- [x] Meio disparo, 3 vezes: continuam no lugar.
- [x] Troque o tipo de grade: continuam no lugar.
- [x] Mude entre foto e vídeo, e aperte DISP até voltar à primeira tela: mesmo lugar em todas as telas com imagem ao vivo.
- [x] Olhe pelo visor: também à esquerda, abaixo do modo.
- [x] Obturador eletrônico ligado: desligue e ligue a câmera. "NOVA ready" desce para baixo do ícone e fica uns 3 segundos.
- [x] Obturador mecânico: desligue e ligue. "NOVA ready" aparece no lugar de sempre.
- [x] "Frame guide" em 2.39:1, "Safe area" em 90% e "Red frame while recording" em ON, grave 10 segundos: a moldura aparece, e guias e cápsulas continuam inteiras. Ao parar, só a moldura some.
- [x] "Frame guide" em 1:1 e "Outside the frame" em 40%: a área escura passa por trás das cápsulas. Ponha a bateria em Off e feche o menu: não fica buraco no escuro.

### majorton23.35: bateria embaixo do ícone da bateria

- [x] Bateria em "Always": a cápsula aparece à direita, embaixo do ícone de bateria da câmera, abaixo da linha do ponto de foco, do Wi-Fi e do estabilizador.
- [x] Meio disparo, 5 vezes, com foco bom e com foco ruim: o ponto verde aparece inteiro acima dela, e ela não sai do lugar.
- [x] Abra o menu touch do lado direito (o do Fn): ela passa para a esquerda, embaixo da cápsula do filme. Fica lá enquanto o menu estiver aberto.
- [x] Feche o menu touch: em cerca de meio segundo ela volta para baixo da bateria. Repita 5 vezes, sem sobrar pedaço em nenhum dos dois lugares.
- [x] Abra cada uma das abas do menu touch. Se alguma cobrir a cápsula sem que ela mude de lado, fotografe.
- [x] Incline a câmera com o nível ligado e troque os tipos de grade: ela não muda de lugar.
- [x] Olhe pelo visor: embaixo do ícone de bateria do visor.
- [x] Grave 10 segundos com a moldura vermelha ligada: cápsula inteira, e a moldura também.
- [x] Bateria em Off: some dos dois lugares.

### majorton23.36: desligar sem o NOVA no caminho (issue frxncyyy/nova#13)

Relato de outras câmeras: depois de desligar, a câmera não liga pela chave até tirar a bateria, e a bateria cai muito. O NOVA não percebia o desligamento e podia começar a gravar no cartão nessa hora. Agora ele para. Se isso corrige o travamento, só essas câmeras podem dizer.

- [x] Ligue, espere o "NOVA ready", desligue e ligue de novo. Repita 10 vezes, com esperas diferentes. Ela sempre liga pela chave, com o NOVA.
- [x] Mude uma opção do NOVA, feche o menu, espere 3 segundos, desligue e ligue: a opção continua.
- [x] Desligue com o menu do NOVA aberto: a tela apaga normalmente. Ligue: o NOVA abre e funciona.
- [x] Desligue e ligue a chave bem rápido, 5 vezes: a câmera continua funcionando, e o menu do NOVA abre.
- [x] Mude um ajuste da câmera (ISO, por exemplo), espere 30 segundos e desligue. Ligue: normal.
- [x] Sleep Mode em 1 minuto: deixe dormir, acorde com meio disparo. O NOVA funciona.
- [x] Grave um vídeo curto, tire uma foto e desligue logo em seguida: os dois arquivos estão bons.
- [x] Deixe desligada por 15 minutos e ligue pela chave. Uma noite desligada, com o .37: bateria em 100% antes e 100% depois.
- [x] Copie o `NOVA.RUN` do cartão. A última linha termina com "off=" e "busy=".

### majorton23.37: ligar e desligar rápido

No .36, em algumas sequências rápidas de ligar e desligar, o NOVA não subiu. Causa provável: a proteção contra travamento, que pula uma partida depois de duas interrompidas nos primeiros 3 segundos. Agora uma partida cortada pela chave não conta.

- [x] Ligue e desligue cerca de 2 segundos depois, 6 vezes seguidas. Na última, deixe ligada: o NOVA sobe.
- [x] Repita, variando o tempo entre 1 e 5 segundos. O NOVA sobe sempre que a câmera fica ligada.
- [x] Ligue, espere o "NOVA ready", mude uma opção, espere 3 segundos, desligue e ligue: a opção continua.

### majorton23.38: menu no estilo da S9 mais fiel

As linhas das colunas passavam por dentro dos botões de baixo, e o contorno da categoria cortava os ícones vizinhos. Comparado com as imagens do manual da S9.

- [x] Abra o menu no estilo S9 e passe pelas 7 categorias: o contorno não encosta nos ícones de cima e de baixo.
- [x] Nas três colunas (categorias, subcategorias e lista), as linhas param acima dos botões de baixo.
- [x] Toque em cada uma das 7 categorias e em algumas subcategorias: abre a que você tocou.
- [x] Com o cursor nas categorias, a lista tem uma moldura cinza-escura, e o item marcado aparece todo em amarelo, com o valor.
- [x] Em Interface, desligue "S9 menu guide line": os botões de baixo somem, fica só o de voltar, e as linhas vão até o fim da tela. Ligue de novo.

### majorton23.40: "NOVA ready" curto e bateria sempre abaixo do filme

Traz também o que era do .39, que não foi publicado. Relato de atescapevelocity no commit 929bb57: no vídeo manual, antes de gravar, o botão grande de modo cobria a cápsula do filme; no open gate, a linha do quadro 4:3 cortava a da bateria.

Pedidos do testador no .39: "NOVA ready" demorava muito para sumir (o NOVA convertia LUTs do cartão nessa hora, e só depois apagava a mensagem), e a bateria trocava de lado. Agora a conversão espera a mensagem sair, e a bateria fica sempre logo abaixo do filme.

- [ ] Ligue a câmera 5 vezes, com um LUT do cartão escolhido: "NOVA ready" fica uns 2 segundos e some sozinho.
- [ ] Filme escolhido e bateria em "Always", menu fechado, em foto (P, A, S, M): a bateria fica logo abaixo da cápsula do filme.
- [ ] Abra e feche o painel de toque da direita 5 vezes: as duas cápsulas não saem do lugar.
- [ ] Disco no vídeo manual (câmera com P, A, S ou M): as duas descem juntas, para baixo do botão grande de modo. Nenhum ícone da câmera cobre a bateria.
- [ ] Grave 10 segundos: as cápsulas não mudam de lugar ao começar. Ao parar, tudo inteiro, sem rastro.
- [ ] Open gate 4:3 ligado: a linha vertical da esquerda não passa por cima de nenhuma das duas. Desligue: elas voltam para o canto.
- [ ] Com grade, "Frame guide" e "Safe area" ligados, em foto e no vídeo manual: as cápsulas não mudam de lugar sozinhas.
- [ ] Repita foto, vídeo manual e open gate olhando pelo visor.
- [ ] Tire o filme: a bateria continua no mesmo lugar. Desligue a bateria em %: não sobra nada na tela.

### Snap focus (de Justyou-offical, no fork da Elaina): não testado nesta câmera

O testador não tem como calibrar a lente e não vai usar por enquanto. O recurso move o motor de foco e vem desligado.

- [ ] **Calibrar 2 m.** Em MF, com o objeto em foco, use "Calibrate current slot". Aparece "Saved 2.0m = " e um número, e o quadro 2.0m do painel ao lado mostra esse número. Número: ____
- [ ] **Calibrar 5 m.** Repita com outro objeto, a 5 metros, e "Snap distance" em 5.0m. O número é diferente do de 2 m. Número: ____
- [ ] Volte a câmera para AFS. NOVA Fn A em Fn4 com "Snap focus toggle" e "Snap distance" em 2.0m. Segure Fn4: aparece "Snap ON: 2.0m", a câmera passa para MF e o foco vai para 2 metros.
- [ ] Fotografe o objeto a 2 metros sem focar: ele sai nítido.
- [ ] Segure Fn4 de novo: aparece "Snap OFF" e a câmera volta para AFS, focando como sempre.
- [ ] Troque a função para "Snap focus next". Segure: o Snap liga. Segure mais vezes: a distância avança (2 m, 3 m, 5 m, INF, 1 m, 1.5 m). As não calibradas mostram "(uncal)" e o foco não se move. É o esperado.
- [ ] Em 5.0m, o foco vai para o objeto a 5 metros.
- [ ] **Desfazer tudo:** em Exposure & Focus > Snap focus, desligue "Snap focus". A câmera volta ao AFS. "Clear lens calibration" apaga as calibrações da lente que está na câmera.

## Pendências para o final

### P1: às vezes o NOVA não sobe ao ligar

Relato do testador (27/12/2026): ao iniciar o teste do .4, o NOVA não subiu direto. O mesmo já acontecia no NOVA original e no da Elaina, portanto não nasceu neste fork. Duas causas encontradas no código e corrigidas no majorton23.13, a confirmar na câmera:

- Desligar de 2 a 5 segundos depois de o NOVA subir contava como travamento, e a ligada seguinte vinha sem NOVA. Agora são precisas duas seguidas.
- A marca "ready" era dada como gravada mesmo quando a gravação falhava, por exemplo com um vídeo iniciado logo ao ligar. Agora o NOVA tenta até conseguir.

O `NOVA.RUN` passou a guardar os tempos da partida, para o caso de haver outra causa.

Hipóteses levantadas antes da correção (`developer/src/fw.c`, `nova_task`):

1. **Proteção contra travamento.** Ao subir, o NOVA grava "starting" em `NOVA.RUN` e só troca para "ready" de 2 a 5 segundos depois. Se a câmera for desligada nesse intervalo, a próxima ligada pula o NOVA de propósito. Sinal: a ligada seguinte mostra "NOVA skipped the last start: the one before did not finish".
2. **Espera pela tela de fotografar.** O NOVA só sobe com a câmera em live view. Se ela ligar em reprodução ou em um menu, ele espera.
3. **DISP. pressionado ao ligar.** Pula o NOVA uma vez, de propósito.
4. **O carregador não leu o arquivo do cartão.** Fica antes do código do NOVA. Sem evidência a favor ou contra.

Se acontecer de novo, antes de religar:

- [ ] Anotar: bateria retirada ou só o botão? Cartão recém-trocado? Quanto tempo a câmera ficou ligada na vez anterior? Modo e tela em que ligou?
- [ ] Desligar e copiar o `NOVA.RUN` do cartão. "skipped" confirma a hipótese 1. "ready" ou "starting" a descarta para aquela ligada. A próxima ligada normal apaga essa pista.
- [ ] Na ligada seguinte, ver se o aviso "NOVA skipped the last start" aparece.
