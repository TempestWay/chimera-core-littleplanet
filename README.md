# Little Planet para Chimera

Core experimental do [Little Planet 1.1](https://github.com/carl0srmz/littleplanet) de Carlos Ramírez para o [Chimera](https://github.com/ToolAssisted-run/chimera) x86-64.

Não ofereço suporte nem me responsabilizo pelo uso do código.

## Como usar

1. Copie `littleplanet.chimeraCore` para a pasta `cores` do Chimera e crie um projeto com Little Planet.
2. Em **Sonic CD**, escolha `Sonic the Hedgehog CD (Japan).cue`. Mantenha os arquivos BIN na mesma pasta, com os nomes indicados pelo CUE. O Chimera adiciona as faixas ao projeto.
3. Para a abertura remasterizada de [@LuanUP](https://www.youtube.com/@LuanUP), selecione o `intro.mkv` do pacote portátil do Little Planet no campo opcional e mantenha **Intro** em **Remastered**. Sem o MKV ou com **Original**, o core usa a abertura do disco. A versão remasterizada usa VP9 de 8 bits a 60 fps e Opus estéreo a 48 kHz. A saída de vídeo da abertura é 1280 × 720.

O pacote não contém disco, faixas nem vídeo. O core inicia diretamente e usa os interpretadores 68000 do Little Planet. O código do jogo vem do disco selecionado.

## Opções

- **Vídeo** — Sharp, Smooth, Scale4x e CRT. O filtro CRT oferece Grille, Shadow e Slot, intensidade das linhas, brilho e curvatura. O processamento é feito por software e pode diferir dos shaders do aplicativo.
- **Proporção** — 4:3, 16:9 com laterais desfocadas ou True16:9. Para telas que permanecem em 4:3, escolha barras pretas ou desfoque. A escala inteira controla a altura do quadro entregue ao Chimera.
- **Som** — Accurate ou Clean e volume de 0 a 100%.
- **Controles** — três ou seis botões. Use as setas, Z/X/C para A/B/C, A/S/D para X/Y/Z, Enter para Start e Q para Mode. Remapeie as teclas no Chimera.
- **Avanço rápido** — segure Tab para avançar de 2 a 8 quadros por passo, sem som. Para editar cada quadro individualmente, use o avanço do Chimera. Show FPS exibe a taxa nominal da emulação.
- **Janela** — tela cheia e sincronização vertical dependem do Chimera e do sistema de vídeo. A interface miniBox não oferece ao core controle da janela principal.

## Compilação

O workflow em `.github/workflows/core.yml` prepara o miniBox, compila os decodificadores do FFmpeg 7.1.2 e executa `bash build.sh` no Ubuntu 24.04. Baixe o artefato **littleplanet-x86_64** na aba Actions. As versões das dependências estão no workflow e em `codecs.sh`. O pacote inclui as licenças em `LICENSES.md`.
