# Inferno · Oficina abandonada

**Inferno é um FPS inspirado em DOOM.** O projeto nasceu da brincadeira “Será que roda DOOM na Galaxy Fit3?”. Por isso, o arquivo se chama [doom.f3x](../../compilados/doom.f3x) e aparece como **Inferno** no Application Hub. É uma demo independente de uma fase, com código, cenário e arte próprios. Não executa o DOOM original e não usa WAD.

| Início | Mapa |
| --- | --- |
| ![Vista inicial simulada](previa.png) | ![Mapa simulado](mapa.png) |

## Demonstração rápida

1. [Instale pelo Fit3 Toolkit](../../README.md#instalar-pelo-android). Ao abrir, a primeira cena espera o seu toque.
2. Segure **PULSO** por meio segundo para acertar o monstro à frente. Os pulsos são ilimitados.
3. Segure **Dir** e solte na primeira pausa do giro, quando estiver de frente para o corredor. Segure **Frente** para andar. **Esq** gira no outro sentido; **Re** recua.
4. **Mapa** pausa a ação: azul indica sua posição, branco indica a direção, vermelho indica monstros, amarelo é a chave, laranja é a porta e verde é o portal. **Voltar** retoma.
5. Encoste na chave, depois na porta e siga até o portal. Procure a marca roxa para descobrir uma sala secreta. Ao vencer ou perder, **Novo** reinicia. Deslize para a direita fora do mapa para sair.

## Implementação

`motor.h` controla o mundo em ponto fixo. `cena.h` traça um raio por coluna e recorta os sprites conforme a profundidade. A imagem lógica de 128 × 96 usa 16 cores e é ampliada para 256 × 192. Se o primeiro pedido de memória falhar, a demo tenta uma imagem compacta em escala 1:1. O temporizador solicita uma atualização a cada 65 ms durante a partida; a taxa real depende da pulseira.

O limite de 31.999 bytes vale para o pacote inteiro, incluindo ícone e cabeçalho. A RAM de execução é separada. `.\compilar.bat testar` na raiz executa o código ARM do pacote em simulação com chamadas de firmware substituídas. As prévias usam o framebuffer gerado pelo jogo e uma fonte local.
