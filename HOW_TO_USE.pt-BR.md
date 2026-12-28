# VM8 Studio · Primeiro uso

[English](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.md) · Português brasileiro · [Español](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.es.md)

Você vai contar quantos bits de um número valem 1. O exemplo já vem no programa. Salve seu trabalho antes de trocar de arquivo. Os nomes em negrito correspondem aos controles em inglês.

## Faça o primeiro teste

1. Abra **VM8 Studio** e escolha **Examples > Popcount** no computador. No Android, toque em **Files > Popcount example**.
2. Digite `0xA5` em **Input** e clique em **Apply**. No celular, abra **CPU** e toque em **Apply input and clock**.
3. Use **Assemble** para traduzir o texto em instruções e **Run** para executá-las.
4. Confira se a CPU parou com a saída `0x04` após 126 ciclos. Em binário, `0xA5` é `10100101`. Quatro posições valem 1.
5. Mude a entrada para `0xFF`. Use **Reset** e **Run**. O resultado passa a `0x08` em 138 ciclos. Os oito bits valem 1.

O relógio de 1 MHz representa um microssegundo por ciclo. A velocidade da animação muda o tempo que você espera, sem alterar o número de ciclos.

## Siga uma decisão no fluxograma

Volte a `0xA5` e aplique a entrada. No computador 1.2.0, abra **Flowchart** com F7. No VM8 Studio para Android a partir da versão 1.1.0, toque em **Flowchart** acima do editor.

1. Siga **Next** até `0x0E`. A instrução CALL salva o endereço de retorno.
2. Escolha **Call** até `0x1C`. Siga **Yes** ou **No** para ver se o programa soma 1 ao contador.
3. Siga **Return** até `0x10`. A instrução JNZ volta sete vezes ao início do laço e sai uma vez. Confira a saída após **No**.
4. Use **Go to source** para localizar a primeira instrução do bloco. No Android, **Back** refaz o caminho ao contrário. No computador, use Backspace.

A prévia parte do zero em outra CPU e ignora os pontos de parada. A contagem de visitas depende da entrada aplicada. RET mostra os destinos observados na prévia. Um aviso identifica o limite de 10.000 instruções, memória alterada, endereço sem instrução ou falha da CPU. Se o texto mudou, **Flowchart** primeiro monta o novo código e reinicia a CPU quando a montagem dá certo.

## Explore a CPU e corrija erros

- Use **Reset** e **Step** para acompanhar uma instrução por vez. Pressione F2 no computador ou toque em **Help > Processor** no celular para estudar o caminho da instrução.
- Se a montagem falhar, a CPU mostra o resultado anterior para consulta. Pressione F4 ou toque em **Go to error**, corrija a linha e use **Assemble** novamente. Confirme zero ciclos antes de executar.
- No computador, pressione F1 para abrir a ajuda e desmarque **View > Identity colors** para ver as cores clássicas. No celular, escolha **Help > Use classic colors**. Reiniciar a sessão restaura a paleta padrão.
- No Android, use **Files > Save source…** para guardar o texto antes de substituir o rascunho. **Export binary…** salva apenas os bytes da máquina virtual.

Consulte [Como o sistema funciona](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/docs/HOW_IT_WORKS.pt-BR.md) para estudar os registradores e as instruções.
