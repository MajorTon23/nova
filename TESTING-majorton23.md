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

- [ ] A câmera liga normalmente e suas configurações continuam lá.
- [ ] Carregue um filme e volte à Home com o foco no cartão do filme. A linha "100% · LUT Off" aparece inteira, dentro da moldura.
- [ ] Mude a intensidade (por exemplo, 50%). A linha e a barra acompanham.

### majorton23.2: Monochrome neutro

- [ ] Carregue Monochrome (prateleira LUMIX) e fotografe algo cinza ou branco. O JPEG não tem tom azulado.
- [ ] Repita com L.Monochrome.
- [ ] Volte para um filme colorido. A cor volta ao normal.

Risco: os dois looks agora dependem do `NOVALUTS.BIN` do cartão. Se faltar, aparece "Film LUT not found".

### majorton23.3: grão das fotos ao ligar

- [ ] Ligue o grão (High), espere alguns segundos com o menu fechado, desligue, tire a bateria por 10 segundos e ligue. Sem abrir o menu, tire uma foto: o JPEG tem grão.
- [ ] Repita desligando e ligando só pelo botão.
- [ ] Ponha o grão em Off, tire a bateria por 10 segundos, ligue e fotografe: sem grão.
- [ ] Tire umas 10 fotos seguidas, incluindo RAW+JPEG. Nada trava e os arquivos abrem.

Risco: é o build mais delicado, porque o grão passa a ser aplicado durante a inicialização. O código antigo evitava isso por não ter sido testado na câmera.
Um filme com grão próprio também o ativa ao ligar, mesmo sem você mexer em Grain.
Se travar ao ligar: ligue segurando DISP. e volte ao build .2.
