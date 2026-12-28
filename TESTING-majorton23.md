# Testes na câmera: NOVA majorton23 (GX85, firmware 1.3)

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

- [ ] Primeira ligada: a câmera liga normalmente, sem aviso de configuração, e tudo continua como estava (filme, Grain, favoritos, recentes, tecla que abre o NOVA).
- [ ] Espere 10 segundos na tela de fotografar, desligue e veja o cartão no computador: existe `NOVA.SAV` com 12.288 bytes, e o `NOVA.CFG` continua lá.
- [ ] Mude o filme e o Grain, feche o menu, espere 10 segundos, desligue, tire a bateria por 10 segundos e ligue. As mudanças foram mantidas.
- [ ] Repita umas 3 vezes com mudanças diferentes, para usar as duas cópias.
- [ ] Tools > NOVA settings mostra "Saved" ou "Up to date".
- [ ] Fotografe umas 10 vezes em RAW+JPEG logo depois de mudar algo. Nada trava.

Avisos possíveis ao ligar: "Settings: backup copy used", "Settings: old NOVA.CFG used" ou "Settings damaged: defaults used". Nenhum deve aparecer em uso normal. Se aparecer, guarde uma cópia do `NOVA.SAV`.

Risco: é a primeira vez que o NOVA grava as configurações por cima de um arquivo existente nesta câmera. O PC simula a lógica e os cortes de energia, não o sistema de arquivos da Panasonic.
Voltar ao .3: ele lê o `NOVA.CFG`, com as configurações de antes do .4. Ao retornar ao .4, vale o `NOVA.SAV`.

### majorton23.5: atalhos para filmes e LUTs

- [ ] Interface mostra "Open Film with" e "Open LUT with", os dois em Off. A tecla que abre o NOVA continua a mesma.
- [ ] Escolha uma tecla livre para Film. Feche o menu e segure a tecla: abre direto na prateleira de filmes. Fn2 volta para a Home.
- [ ] Escolha a outra tecla livre para LUT e segure: abre Live LUT.
- [ ] Um toque curto em cada uma das três teclas ainda faz a função normal da câmera.
- [ ] Tente escolher para Film a tecla do NOVA: aparece "Key already used by: Open NOVA with".
- [ ] Desligue, tire a bateria por 10 segundos e ligue: os atalhos continuam.

Observação: segurar DISP. enquanto a câmera liga continua pulando o NOVA. O atalho só vale depois que ele iniciou.

### Não executado no computador

O emulador do repositório precisa de dumps de memória que não temos. `test/boot/emu_boot.py` e `emu_cfgrt.py` ainda esperam a gravação em `NOVA.CFG` e precisariam ser adaptados. No lugar: `host/test_sav.sh` e `host/test_keys.sh`.
