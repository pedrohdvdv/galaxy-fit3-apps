# Katita

Calopsita cowboy em pixel art para a Galaxy Fit3. Aplicativo independente e offline, inspirado em bichinhos virtuais, com personagem e arte próprios.

**Pacote:** `compilados/katita.f3x` · **Nome no Hub:** Katita

## Seu rancho

- **Rancho:** quatro necessidades (F = alimentação, H = higiene, E = energia, A = felicidade). Toque na Katita para fazer carinho.
- **Cozinha:** selecione comida e toque em **Comer** ou na personagem. **Compra** repõe o alimento selecionado. Painço é gratuito e ilimitado.
- **Banheiro:** **Lavar**, ou toque na Katita, para banho com espuma.
- **Quarto:** **Dormir/Acordar**. O estado de sono é salvo.
- **Armazém:** alimentos, chapéus, lenços, acessórios e cacto decorativo. **Aba** percorre categorias. Compras ficam guardadas.
- **Guarda-roupa:** percorra os itens comprados, **Vestir** equipa ou retira o item. **Padrão** restaura o cowboy original sem apagar compras.
- **Perfil e conquistas:** nível, XP, tempo juntos, contadores, recordes e oito conquistas com recompensa única.
- **Ajustes:** vibração, animação, economia de animações, salvamento manual, restauração do backup e reinício com duas confirmações.

Deslizar para a direita volta ao Rancho; no Rancho, sai do app. O Hub continua responsável por interpretar os gestos e fechar a janela.

## Saloon

1. **Pega Milho:** mova para os lados para pegar milho; três erros encerram a rodada.
2. **Voo no Deserto:** toque em **Voar** para atravessar os obstáculos.
3. **Memória Western:** toque nas cartas para encontrar quatro pares.

Só uma rodada terminada gera prêmio. Abandonar pelo botão **Voltar** ou fechar não paga recompensa. Minijogos em andamento não são salvos; suas recompensas e recordes são.

## Salvamento obrigatório

Todos os cuidados, compras, roupas equipadas, moedas, XP, necessidades, sono, configurações, conquistas e recordes são persistentes.

- Dois arquivos pequenos: `/user/katita.sav` e `/user/katita.bak`.
- Ambos contêm versão, sequência e CRC-32.
- Cada gravação usa o slot alternativo e verifica a leitura antes de considerá-la concluída.
- Na abertura, o registro válido mais recente é escolhido. Um arquivo incompleto ou com CRC incorreto não invalida o outro.
- Alterações são agrupadas: gravação após cerca de três segundos sem nova ação, no máximo um minuto com atividade contínua, ao salvar manualmente e ao fechar normalmente.
- Interrupção abrupta pode perder ações ainda não gravadas. Não remova o app nem restaure a pulseira para testar persistência: essas operações podem apagar a pasta de dados.
- Se ambos os arquivos estiverem inválidos, o app **não os sobrescreve automaticamente**; informa erro. O reinício é uma ação explícita com duas confirmações.
- **Backup** restaura o estado anterior disponível, não uma cópia eterna. Ele muda conforme os slots se alternam.

O erro de gravação é exibido; nenhuma solução de software consegue garantir persistência se a memória da pulseira recusar a escrita.

## Tempo e compatibilidade

Por padrão, as necessidades evoluem pelo tempo de uso aberto. Fechar sempre preserva o estado salvo, inclusive o sono. Para experimentar tempo com o jogo fechado: **Menu → Ajustes → Mais → Relógio**, confira se a data/hora bate com a pulseira e toque em **Ativar**. Dormindo, a energia recupera; acordada, as necessidades diminuem. A Katita nunca morre por abandono.

A chamada de RTC tem a mesma assinatura documentada em dois projetos públicos, mas **não foi verificada por nós no hardware Samsung**. Por isso, a opção começa desligada. Datas inválidas ou relógio atrasado não avançam o bichinho; saltos grandes são limitados a sete dias por abertura. Se a data não aparecer corretamente, não ative. O salvamento não depende do RTC.

Requer **Galaxy Fit3 SM-R390 com R390XXU0AZA3**, Application Hub e carregador `.f3x` do [Fit3 Toolkit](https://github.com/yksen/fit3-toolkit). Não é um aplicativo de Wear OS.

Cena pixel art lógica de 128×96 ampliada exatamente 2×, com moldura western e controles nativos legíveis. Se não houver bloco contíguo suficiente, tenta a cena compacta 1×. Não utiliza suavização, emojis ou assets externos em execução.

## Gerar e verificar

Na raiz: `.\compilar.bat testar`. O compilador rejeita o pacote se atingir 32.000 bytes. `testes/arte_katita.py` gera os sprites e o ícone; `testes/katita.py` executa o ARM do pacote em Unicorn com firmware simulado e gera prévias.

As prévias usam fonte local. Testes simulados não comprovam a instalação Bluetooth, a renderização LVGL e o comportamento de memória/flash do hardware Samsung. A verificação física continua necessária.
