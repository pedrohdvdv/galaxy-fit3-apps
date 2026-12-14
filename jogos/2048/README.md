# Fusão 2048

[Pacote para o Fit3 Toolkit](../../compilados/2048.f3x) · [Instalação](../../README.md)

![Prévia simulada](previa.png)

Deslize **dentro da grade** para mover as peças. Duas iguais formam uma com o dobro do valor. Cada peça participa de uma fusão por jogada. Você ganha ao formar 2048 e perde se não restarem movimentos.

- **Novo → Sim** reinicia a partida e conserva o recorde. Ao fim do jogo, basta tocar em **Novo**.
- **Sair** volta pelo gerenciador de janelas da pulseira. O gesto à direita é uma jogada.
- A vibração de fusão respeita a configuração da pulseira.
- O jogo salva a grade, os pontos e o recorde em `/user/fusao.sav` após cerca de três segundos sem alterações ou ao fechar. Se o registro estiver incompleto ou falhar na verificação de integridade, começa uma partida nova.
