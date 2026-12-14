# Jogo da Velha

[Pacote para o Fit3 Toolkit](../../compilados/jogo_velha.f3x) · [Instalação](../../README.md)

![Vitória simulada](previa.png) ![Menu de modos simulado](modos.png)

Toque em uma casa livre. X começa, O responde. Complete uma linha, coluna ou diagonal. As três casas vencedoras mudam de cor. O placar mostra vitórias de X, empates (`=`) e vitórias de O.

**Modo** abre a seleção. O modo ativo aparece em azul. Mudar de modo inicia outra partida.

- **2 jogadores:** alternem os toques na mesma pulseira.
- **CPU Facil:** o computador joga em uma casa livre aleatória.
- **CPU Medio:** tenta vencer, depois bloquear, depois escolhe ao acaso.
- **CPU Dificil:** escolhe a abertura e calcula as respostas com minimax.

**Nova → Sim** reinicia a rodada. **Jogar** inicia uma revanche depois da vitória ou do empate. Deslize para a direita para fechar o menu ou sair do jogo.

O modo e os placares separados são salvos em `/user/velha.sav`. Cada contador vai até 999. Ao reabrir o jogo, a grade começa vazia. A vibração respeita a configuração da pulseira.
