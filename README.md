# Jogos para Galaxy Fit3

Quatro jogos independentes em português para a **Samsung Galaxy Fit3 (SM-R390)** com firmware **`R390XXU0AZA3`** e o Application Hub do [Fit3 Toolkit](https://github.com/yksen/fit3-toolkit). Cada botão de download abaixo entrega um `.f3x` pronto para instalar pelo Android.

| [Fusão 2048](jogos/2048/README.md) | [Jogo da Velha](jogos/jogo_velha/README.md) | [Inferno](jogos/doom/README.md) | [Katita](jogos/katita/README.md) |
| --- | --- | --- | --- |
| ![Tabuleiro de Fusão](jogos/2048/previa.png) | ![Partida de Jogo da Velha](jogos/jogo_velha/previa.png) | ![Fase de Inferno](jogos/doom/previa.png) | ![Rancho da Katita](jogos/katita/previa.png) |
| [Baixar 2048.f3x](https://github.com/pedrohdvdv/galaxy-fit3-apps/releases/latest/download/2048.f3x) | [Baixar jogo_velha.f3x](https://github.com/pedrohdvdv/galaxy-fit3-apps/releases/latest/download/jogo_velha.f3x) | [Baixar doom.f3x](https://github.com/pedrohdvdv/galaxy-fit3-apps/releases/latest/download/doom.f3x) | [Baixar katita.f3x](https://github.com/pedrohdvdv/galaxy-fit3-apps/releases/latest/download/katita.f3x) |

## O que tem em cada jogo

- **Fusão 2048** — deslize para juntar blocos iguais até chegar a 2048. O tabuleiro e o recorde ficam salvos.
- **Jogo da Velha** — jogue em dupla na mesma pulseira ou contra a CPU em três níveis de dificuldade.
- **Inferno — inspirado em DOOM** — nasceu da brincadeira “Será que roda DOOM na Galaxy Fit3?”. Explore a oficina, encontre a chave e alcance o portal. Baixe `doom.f3x` e procure **Inferno** no Hub. É uma demo de uma fase com código, mapa e arte próprios, não um port do DOOM original.
- **Katita** — cuide de uma calopsita cowboy em pixel art. Dê comida, banho e carinho, compre roupas e jogue Pega Milho, Voo no Deserto e Memória. O progresso é salvo com backup. Para contar o tempo com o jogo fechado, confira a data e a hora em **Menu → Ajustes → Mais → Relógio** antes de ativar a opção experimental. [Ver 12 telas da Katita](jogos/katita/telas.png).

As prévias são simulações de 256 × 402 com fonte local. Os quatro pacotes passaram por testes em emulação ARM com serviços simulados. Ainda falta validar estes jogos na pulseira física.

## Instalar pelo Android

Confira **Configurações → Sobre a pulseira → Informações do software**. Se a versão for diferente de `R390XXU0AZA3`, pare aqui: estes arquivos são específicos dessa versão.

### Já tenho o Application Hub

1. Abra o **Application Hub** uma vez na pulseira para criar a pasta de aplicativos. É preciso ter o carregador `.f3x` e a transferência Bluetooth habilitados.
2. No celular, baixe o jogo pela tabela acima ou em [Releases → Assets](https://github.com/pedrohdvdv/galaxy-fit3-apps/releases/latest). Escolha o `.f3x`, não o ZIP do código-fonte.
3. Conecte a pulseira no Fit3 Toolkit. Na aba **Apps**, toque em **Choose a .f3x file**, selecione o arquivo em **Downloads** e conclua a instalação.
4. Reabra o Hub e toque no jogo. Repita os passos 2 e 3 para os demais. Cada jogo ocupa uma vaga das 16 disponíveis.

Para atualizar, instale o pacote de mesmo nome. Para remover, mantenha pressionada a linha do jogo no Hub e escolha a opção de remoção.

### Minha pulseira ainda usa o sistema original

O sistema de fábrica não abre arquivos `.f3x` diretamente. Baixe o [APK do Fit3 Toolkit](https://github.com/yksen/fit3-toolkit/releases) e siga o [guia de configuração no Android](https://github.com/yksen/fit3-toolkit/blob/master/docs/howto.md#on-android) antes dos passos acima.

> **Atenção:** o Toolkit é experimental e independente da Samsung. A primeira configuração exige uma restauração de fábrica que apaga os dados da pulseira. Alterar o firmware pode inutilizá-la. Os patches Bluetooth padrão permitem conexões sem pareamento de dispositivos próximos. Consulte as [orientações do projeto](https://github.com/yksen/fit3-toolkit/blob/master/docs/howto.md#4-the-bluetooth-patches-and-closing-the-door-when-you-are-done) e guarde uma cópia do firmware original.

## Créditos

O [Fit3 Toolkit de yksen](https://github.com/yksen/fit3-toolkit) fornece o Application Hub, o instalador Android, a interface em C e as ferramentas de criação e validação do [formato `.f3x`](https://github.com/yksen/fit3-toolkit/blob/master/docs/f3x.md). Usamos a [revisão 27fab66](https://github.com/yksen/fit3-toolkit/tree/27fab6660734991079a0ac84cb1a134872bc8341), sob [Apache 2.0](LICENSE-fit3-toolkit). Esta coleção é independente e não inclui firmware da Samsung.

## Testar na pulseira

- **Fusão:** deslize nas quatro direções começando dentro da grade. A direita deve mover as peças uma vez e manter o jogo aberto. Junte peças, saia com **Sair** e confira tabuleiro e recorde ao reabrir.
- **Velha:** em **Modo**, selecione **2 jogadores**, complete uma linha e toque em **Jogar**. Experimente os três níveis da CPU. Deslize para a direita para voltar do menu ou sair da partida.
- **Inferno:** segure **PULSO** para eliminar o primeiro monstro. Gire e caminhe segurando os botões. **Mapa** pausa a partida. Deslize para a direita fora do mapa para sair.
- **Katita:** compre uma comida, alimente, equipe uma roupa, coloque para dormir, saia pelo gesto no Rancho e reabra. Confira inventário, moedas, roupa e sono. Veja detalhes e limitações do tempo no [guia](jogos/katita/README.md).

## Compilar e verificar no Windows

Neste diretório, `.\compilar.bat` reconstrói e valida os pacotes. `.\compilar.bat testar` também roda os testes e gera as prévias. O script usa `.arm\bin` e `.venv\Scripts` locais quando disponíveis, ou as ferramentas do `PATH`.

Para preparar outra máquina:

- Clone `https://github.com/yksen/fit3-toolkit.git` na pasta `fit3-toolkit` e use a revisão `27fab6660734991079a0ac84cb1a134872bc8341`.
- Use Arm GNU Toolchain **14.2.Rel1** (`arm-none-eabi-gcc`, `ld`, `nm`, `size`, `objcopy`) e Python **3.11** com `numpy`, `pillow` e `unicorn`. As prévias usam a fonte do Windows `segoeuib.ttf`.
- Os ícones já ficam em cada pasta de jogo; `python testes\icones.py` os redesenha.

O empacotador e o `--check` do Toolkit verificam o formato, firmware-alvo, limites, CRC e realocações. `testes/logica.c` exercita as regras em ARM, incluindo 14.641 linhas em quatro direções, estados do jogo da velha e partidas contra o nível difícil. `testes/pulseira.py` carrega os `.f3x` gerados, realoca o código e executa as funções ARM no Unicorn com chamadas de tela, eventos, arquivos, relógio e vibração simuladas.

O teste local não usa o firmware Samsung. A instalação Bluetooth, a entrega dos gestos pelo LVGL, as fontes e a vibração reais dependem de teste físico.
