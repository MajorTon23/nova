NOVA majorton23.37 for the Panasonic Lumix DMC-GX85 (firmware 1.3)
==================================================================
Unofficial fork of NOVA by frxncyyy. No warranty. Not affiliated with
Panasonic, frxncyyy or Elaina0510. Free of charge, not for sale (LICENSE).

English first. Português: na segunda metade deste arquivo.


1. BEFORE ANYTHING ELSE: THE CAMERA MUST BE PREPARED ONCE
---------------------------------------------------------
These files do nothing on a camera that was never prepared. Prepare it once
with the official NOVA Installer by frxncyyy:
  Guide:    https://github.com/frxncyyy/nova#getting-started
  Download: https://github.com/frxncyyy/nova/releases
This package does NOT prepare the camera and does not replace the installer.
Read the risks in that guide: preparing rewrites the camera's firmware.

2. WHAT IS IN THIS PACKAGE
--------------------------
CARD/    exactly what goes to the top level of the SD card (7 files)
EXTRAS/  optional examples: 3 recipes and a shutter sound
Copy the CONTENTS of CARD, not the CARD folder itself. GX80LDR.BIN must end up
next to the DCIM folder.

NOVA12.BIN and NOVA13.BIN are built from this fork, NOVALUTS.BIN too.
GX80LDR.BIN, NOVALANG.BIN, THEME2UI.BIN and THEMEDCW.BIN are identical to the
official NOVA 1.0.0 files.

3. BACKUP
---------
Copy everything on the card except DCIM to a folder on your computer. You need
it to go back (section 8).

4. INSTALL
----------
Always: eject the card with the computer's own "eject" before taking it out.
On a Mac, never drag a LUTS folder over the one on the card: "Replace" swaps the
whole folder and your LUTs are gone. This package has no LUTS folder.

A) Camera just prepared by the official installer (NOVA 1.0.0 on the card)
   1. Make the backup (section 3).
   2. Copy the 7 files of CARD to the top level of the card. Say yes to Replace.
   3. Eject the card and put it in the camera.
   4. Take the battery out for 10 seconds, put it back, switch on.
   Replaced: NOVA12.BIN, NOVA13.BIN, NOVALUTS.BIN. The other 4 are the same file.

B) You already use the official NOVA 1.0.0
   1. Make the backup (section 3).
   2. Copy the 7 files of CARD to the top level of the card. Say yes to Replace.
   3. Eject the card and put it in the camera.
   4. Take the battery out for 10 seconds, put it back, switch on.
   Replaced: NOVA12.BIN, NOVA13.BIN, NOVALUTS.BIN. The other 4 are the same file.
   New: nothing to copy. NOVA creates NOVA.SAV by itself.
   Untouched: LUTS, DCIM, NOVA.CFG and everything else. At the first start your
   settings are copied from NOVA.CFG to NOVA.SAV. NOVA.CFG stays as it was.

C) You use the Elaina0510 fork (v1.0.0-cn.20261221)
   1. Make the backup (section 3).
   2. Copy the 7 files of CARD to the top level of the card. Say yes to Replace.
   3. Eject the card and put it in the camera.
   4. Take the battery out for 10 seconds, put it back, switch on.
   Replaced, new and untouched: as in B.
   THERE ARE NO CHINESE MENUS in this fork: it does not read NOVAZH.BIN. If you
   need Chinese, stay with the Elaina0510 fork.
   No longer used, may be deleted: NOVAZH.BIN, NOVAZH2.BIN, NLT4601.IDX. Keep them
   in the backup, you need them to go back.

D) You already use an earlier release of this fork (majorton23.28 or .35)
   Same steps as in B. Only NOVA12.BIN and NOVA13.BIN changed. Your settings, LUTs
   and recipes stay.

5. FIRST START
--------------
- "NOVA ready" appears for a moment on the live view.
- Hold MENU/SET to open NOVA. In About, the row NOVA shows 1.0.0-cn.20261221 and
  the row Build shows majorton23.37 (full version
  1.0.0-cn.20261221+majorton23.37).
- The settings move to NOVA.SAV without a message. Close the menu, wait 10
  seconds with the camera on; then Tools > NOVA settings shows the last save (on a
  card without old settings: after you change something).
- NOVA does not show up?
  * Is GX80LDR.BIN at the top level of the card, next to DCIM?
  * Take the battery out for 10 seconds and switch on again.
  * Were you holding DISP.? That skips NOVA for one start.
  * Did an earlier start fail? NOVA then skips one start. Switch off and on.
  * Was this camera ever prepared with the official installer (section 1)?
  * Is the camera's firmware 1.3 (or 1.2)? MENU > Setup > Version Disp.

6. YOUR LUTS AS CATEGORIES (OPTIONAL)
-------------------------------------
Put .CUB files (names up to 8 characters) in LUTS, at the top level of the card.
Folders inside LUTS become categories: names up to 8 characters, A-Z 0-9 _,
24 folders at most. By hand, or with a script (Python 3) that sorts files by the
first letters of their names. Download both files to the same folder:
  https://github.com/MajorTon23/nova/blob/majorton23-merge/tools/organize_luts.py
  https://github.com/MajorTon23/nova/blob/majorton23-merge/tools/lut-folders.txt
Edit lut-folders.txt to match your names, then:
  python3 organize_luts.py /Volumes/LUMIX            shows the plan only
  python3 organize_luts.py /Volumes/LUMIX --apply    moves the files
(Windows: use the card's drive, for example E:\)

7. FILES ON THE CARD
--------------------
File or folder     In package?  What it does                     May I delete it?
GX80LDR.BIN        yes          starts NOVA                      yes: turns NOVA off
NOVA13.BIN         yes          NOVA for firmware 1.3            no
NOVA12.BIN         yes          NOVA for firmware 1.2, UNTESTED  yes, on 1.3
NOVALUTS.BIN       yes          built-in film tables             no
NOVALANG.BIN       yes          translations                     yes: English only
THEME2UI.BIN       yes          menu theme                       yes: no theme
THEMEDCW.BIN       yes          menu theme                       yes: no theme
NOVA.SAV           NOVA makes   your settings, two copies        resets settings (1)
NOVA.RUN           NOVA makes   start-up check                   yes, made again
NLT4A01.IDX        NOVA makes   index of the film tables         yes, made again
NOVACS01.BIN..10   NOVA makes   copy of the camera's settings    yes
NOVASND.BIN        NOVA makes   the camera's own shutter sound;  yes, made again (2)
                                only with SHUTTER.WAV on
SNAPCAL.CFG        NOVA makes   Snap focus calibration           yes, calibration lost
SNAPCAL.NEW        NOVA makes   temporary copy of the above      yes
UCAMSTAL.TXT       NOVA makes   webcam error report              yes
LUTS\ + folders    yours        your .CUB LUTs                   yours
NOVAREC\R1-R8.NVR  yours        recipes (Tools > Recipes)        yours
SHUTTER.WAV        yours        your shutter sound               yours
LUTnn.GX3          yours        LUTs in NOVA's older format      yours
LOOKnn.GXL         yours        your own looks                   yours
NOVA.CFG, .NEW     from before  old settings: read only while    keep it to go back
                                there is no usable NOVA.SAV
G9STAT, .BIN       developers   grain test marker and result     yes
DCIM\              camera       your photos and videos (3)       no
(1) With an old NOVA.CFG on the card, its settings are read again.
(2) It holds a sound of the camera's firmware: do not share this file.
(3) NOVA adds the film name to new JPEGs only if you turn on "Film name in JPEG".
    In some of the videos recorded with NOVA's own video modes it corrects a small
    playback marker, so that the camera can play them.

EXTRAS: copy the folder NOVAREC to the top level of the card for the example
recipes (if you already have a NOVAREC folder, copy only the files: they replace
R1, R2 and R3). Copy SHUTTER.WAV to the top level and turn it on in
Interface > Shutter sound.

8. GOING BACK
-------------
1. Did you sort LUTs into folders? Older versions list only the files directly in
   LUTS: move them back (organize_luts.py /Volumes/LUMIX --undo --apply).
2. Copy NOVA12.BIN, NOVA13.BIN and NOVALUTS.BIN from your backup, or from the
   official NOVA 1.0.0, to the card. Say yes to Replace.
   Going back to the Elaina0510 fork: also NOVAZH.BIN and NLT4601.IDX if deleted.
3. TAKE THE BATTERY OUT FOR ABOUT 10 SECONDS. NOVA stays in memory when the
   camera is only switched off.
The older version reads your old NOVA.CFG and ignores NOVA.SAV.
To skip NOVA once: hold DISP. while switching on.
Without the card, or without GX80LDR.BIN, the camera starts without NOVA.

9. TESTED AND NOT TESTED
------------------------
Tested on the camera: one Lumix GX85, firmware 1.3, coming from path C.
NOT tested on a camera: GX80, GX7 Mark II, firmware 1.2 (NOVA12.BIN), and paths A
and B (checked only on a simulated card).
NOT tested: Snap focus. It moves the lens's focus motor, needs a calibration for
each lens and is off by default.

10. CHECK THE FILES
-------------------
In this folder: shasum -a 256 -c SHA256SUMS.txt

11. PROBLEMS
------------
This fork:      https://github.com/MajorTon23/nova/issues
Original NOVA:  https://github.com/frxncyyy/nova/issues
Credits:        https://github.com/MajorTon23/nova/tree/majorton23-merge#this-fork-majorton23


==================================================================
PORTUGUÊS
==================================================================
Fork não oficial do NOVA, de frxncyyy. Sem garantia. Sem vínculo com a Panasonic,
frxncyyy ou Elaina0510. Gratuito, não pode ser vendido (LICENSE).

1. ANTES DE TUDO: A CÂMERA PRECISA SER PREPARADA UMA VEZ
--------------------------------------------------------
Estes arquivos não fazem nada numa câmera que nunca foi preparada. Prepare-a uma
vez com o instalador oficial do NOVA, de frxncyyy:
  Guia:     https://github.com/frxncyyy/nova#getting-started
  Download: https://github.com/frxncyyy/nova/releases
Este pacote NÃO prepara a câmera nem substitui o instalador.
Leia os riscos no guia: a preparação regrava o firmware da câmera.

2. O QUE VEM NO PACOTE
----------------------
CARD/    exatamente o que vai para a raiz do cartão SD (7 arquivos)
EXTRAS/  exemplos opcionais: 3 receitas e um som de obturador
Copie o CONTEÚDO de CARD, não a pasta CARD. O GX80LDR.BIN precisa ficar ao lado da
pasta DCIM.

NOVA12.BIN, NOVA13.BIN e NOVALUTS.BIN são gerados deste fork. GX80LDR.BIN,
NOVALANG.BIN, THEME2UI.BIN e THEMEDCW.BIN são idênticos aos do NOVA 1.0.0 oficial.

3. BACKUP
---------
Copie tudo o que está no cartão, menos DCIM, para uma pasta no computador. Você
precisa disso para voltar atrás (seção 8).

4. INSTALAR
-----------
Sempre: ejete o cartão pelo sistema antes de tirá-lo do computador.
No Mac, nunca arraste uma pasta LUTS por cima da do cartão: "Substituir" troca a
pasta inteira e seus LUTs somem. Este pacote não tem pasta LUTS.

A) Câmera recém-preparada pelo instalador oficial (NOVA 1.0.0 no cartão)
   1. Faça o backup (seção 3).
   2. Copie os 7 arquivos de CARD para a raiz do cartão. Aceite Substituir.
   3. Ejete o cartão e ponha na câmera.
   4. Tire a bateria por 10 segundos, ponha de volta e ligue.
   Substituídos: NOVA12.BIN, NOVA13.BIN, NOVALUTS.BIN. Os outros 4 são iguais.

B) Você já usa o NOVA 1.0.0 oficial
   1. Faça o backup (seção 3).
   2. Copie os 7 arquivos de CARD para a raiz do cartão. Aceite Substituir.
   3. Ejete o cartão e ponha na câmera.
   4. Tire a bateria por 10 segundos, ponha de volta e ligue.
   Substituídos: NOVA12.BIN, NOVA13.BIN, NOVALUTS.BIN. Os outros 4 são iguais.
   Novo: nada a copiar. O NOVA cria o NOVA.SAV sozinho.
   Intocados: LUTS, DCIM, NOVA.CFG e todo o resto. Na primeira ligada, suas
   configurações são copiadas do NOVA.CFG para o NOVA.SAV. O NOVA.CFG fica como era.

C) Você usa o fork da Elaina0510 (v1.0.0-cn.20261221)
   1. Faça o backup (seção 3).
   2. Copie os 7 arquivos de CARD para a raiz do cartão. Aceite Substituir.
   3. Ejete o cartão e ponha na câmera.
   4. Tire a bateria por 10 segundos, ponha de volta e ligue.
   Substituídos, novos e intocados: como em B.
   ESTE FORK NÃO TEM MENUS EM CHINÊS: ele não lê o NOVAZH.BIN. Se você precisa do
   chinês, continue no fork da Elaina0510.
   Sem uso, pode apagar: NOVAZH.BIN, NOVAZH2.BIN, NLT4601.IDX. Guarde-os no
   backup: são necessários para voltar.

D) Você já usa uma versão anterior deste fork (majorton23.28 ou .35)
   Mesmos passos de B. Só mudaram NOVA12.BIN e NOVA13.BIN. Suas configurações, LUTs
   e receitas ficam.

5. PRIMEIRA LIGADA
------------------
- "NOVA ready" aparece por um momento sobre a imagem.
- Segure MENU/SET para abrir o NOVA. Em About, a linha NOVA mostra
  1.0.0-cn.20261221 e a linha Build mostra majorton23.37 (versão completa
  1.0.0-cn.20261221+majorton23.37).
- As configurações passam para o NOVA.SAV sem aviso. Feche o menu e espere 10
  segundos com a câmera ligada; Tools > NOVA settings mostra o último salvamento
  (num cartão sem ajustes antigos: depois que você mudar algo).
- O NOVA não apareceu?
  * O GX80LDR.BIN está na raiz do cartão, ao lado de DCIM?
  * Tire a bateria por 10 segundos e ligue de novo.
  * Você estava segurando DISP.? Isso pula o NOVA uma vez.
  * Uma ligada anterior falhou? O NOVA pula uma ligada. Desligue e ligue.
  * Esta câmera já foi preparada pelo instalador oficial (seção 1)?
  * O firmware da câmera é o 1.3 (ou 1.2)? MENU > Setup > Version Disp.

6. SEUS LUTS EM CATEGORIAS (OPCIONAL)
-------------------------------------
Ponha os .CUB (nomes de até 8 caracteres) em LUTS, na raiz do cartão. As pastas
dentro de LUTS viram categorias: nomes de até 8 caracteres, A-Z 0-9 _, no máximo
24 pastas. À mão, ou com um script (Python 3) que separa pelas primeiras letras do
nome. Baixe os dois arquivos para a mesma pasta:
  https://github.com/MajorTon23/nova/blob/majorton23-merge/tools/organize_luts.py
  https://github.com/MajorTon23/nova/blob/majorton23-merge/tools/lut-folders.txt
Edite o lut-folders.txt para os seus nomes e rode:
  python3 organize_luts.py /Volumes/LUMIX            só mostra o plano
  python3 organize_luts.py /Volumes/LUMIX --apply    move os arquivos
(Windows: use a unidade do cartão, por exemplo E:\)

7. ARQUIVOS NO CARTÃO
---------------------
Arquivo ou pasta   No pacote?   O que faz                        Pode apagar?
GX80LDR.BIN        sim          inicia o NOVA                    sim: desliga o NOVA
NOVA13.BIN         sim          NOVA para o firmware 1.3         não
NOVA12.BIN         sim          NOVA para o 1.2, NÃO TESTADO     sim, no 1.3
NOVALUTS.BIN       sim          tabelas dos filmes embutidos     não
NOVALANG.BIN       sim          traduções                        sim: só inglês
THEME2UI.BIN       sim          tema dos menus                   sim: sem tema
THEMEDCW.BIN       sim          tema dos menus                   sim: sem tema
NOVA.SAV           NOVA cria    suas configurações, 2 cópias     zera os ajustes (1)
NOVA.RUN           NOVA cria    controle da partida              sim, é refeito
NLT4A01.IDX        NOVA cria    índice das tabelas dos filmes    sim, é refeito
NOVACS01.BIN..10   NOVA cria    cópia dos ajustes da câmera      sim
NOVASND.BIN        NOVA cria    som original do obturador;       sim, é refeito (2)
                                só com SHUTTER.WAV ligado
SNAPCAL.CFG        NOVA cria    calibração do Snap focus         sim, perde a calibração
SNAPCAL.NEW        NOVA cria    cópia temporária do anterior     sim
UCAMSTAL.TXT       NOVA cria    relatório de erro da webcam      sim
LUTS\ + pastas     seu          seus LUTs .CUB                   é seu
NOVAREC\R1-R8.NVR  seu          receitas (Tools > Recipes)       é seu
SHUTTER.WAV        seu          seu som de obturador             é seu
LUTnn.GX3          seu          LUTs no formato antigo do NOVA   é seu
LOOKnn.GXL         seu          seus próprios looks              é seu
NOVA.CFG, .NEW     de antes     ajustes antigos: lidos só        guarde para voltar
                                enquanto não há NOVA.SAV válido
G9STAT, .BIN       para devs    marcador e resultado do grão     sim
DCIM\              câmera       suas fotos e vídeos (3)          não
(1) Se houver um NOVA.CFG antigo no cartão, os ajustes dele são lidos de novo.
(2) Contém um som do firmware da câmera: não compartilhe este arquivo.
(3) O NOVA põe o nome do filme nos JPEGs novos só se você ligar "Film name in
    JPEG". Em alguns vídeos gravados nos modos próprios do NOVA, ele corrige um
    pequeno marcador de reprodução, para a câmera conseguir reproduzi-los.

EXTRAS: para as receitas de exemplo, copie a pasta NOVAREC para a raiz do cartão
(se você já tem uma pasta NOVAREC, copie só os arquivos: eles substituem R1, R2 e
R3). Copie o SHUTTER.WAV para a raiz e ligue-o em Interface > Shutter sound.

8. VOLTAR ATRÁS
---------------
1. Separou os LUTs em pastas? As versões antigas só listam os arquivos soltos em
   LUTS: mova-os de volta (organize_luts.py /Volumes/LUMIX --undo --apply).
2. Copie NOVA12.BIN, NOVA13.BIN e NOVALUTS.BIN do seu backup, ou do NOVA 1.0.0
   oficial, para o cartão. Aceite Substituir.
   Para voltar ao fork da Elaina0510: também NOVAZH.BIN e NLT4601.IDX, se apagou.
3. TIRE A BATERIA POR UNS 10 SEGUNDOS. O NOVA continua na memória quando a câmera
   é só desligada pelo botão.
A versão antiga lê o seu NOVA.CFG antigo e ignora o NOVA.SAV.
Para pular o NOVA uma vez: segure DISP. ao ligar.
Sem o cartão, ou sem o GX80LDR.BIN, a câmera liga sem o NOVA.

9. TESTADO E NÃO TESTADO
------------------------
Testado na câmera: uma Lumix GX85, firmware 1.3, vinda do caminho C.
NÃO testado em câmera: GX80, GX7 Mark II, firmware 1.2 (NOVA12.BIN) e os caminhos
A e B (conferidos só num cartão simulado).
NÃO testado: Snap focus. Ele move o motor de foco da lente, exige calibrar cada
lente e vem desligado.

10. CONFERIR OS ARQUIVOS
------------------------
Nesta pasta: shasum -a 256 -c SHA256SUMS.txt

11. PROBLEMAS
-------------
Deste fork:        https://github.com/MajorTon23/nova/issues
Do NOVA original:  https://github.com/frxncyyy/nova/issues
Créditos:          https://github.com/MajorTon23/nova/tree/majorton23-merge#this-fork-majorton23
