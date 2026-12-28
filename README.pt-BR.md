# VM8 Studio · Microcontrolador virtual de 8 bits

[English](README.md) · Português brasileiro · [Español](README.es.md)

Escreva um programa em Assembly e veja o que muda dentro de uma CPU a cada instrução. O VM8 simula um processador de 8 bits em C. O montador traduz as instruções para os bytes que a CPU executa. Os exemplos, o editor, os fluxogramas e a ajuda funcionam sem internet.

## Como começar

Escolha o arquivo certo na [página de versões](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/releases/latest).

- **Ubuntu ou Debian de 64 bits** — abra o pacote `.deb` no instalador de aplicativos. Procure VM8 Studio no menu. O guia em português fica em `/usr/share/doc/vm8-studio/README.pt-BR.md` a partir da versão 1.2.0.
- **Linux x86-64 portátil** — permita a execução do arquivo AppImage e abra-o. Requer glibc 2.36 ou posterior e X11 ou XWayland.
- **Windows x64** — abra `vm8-studio.exe`.
- **Android** — instale pelo [Google Play](https://play.google.com/store/apps/details?id=com.icaroramos.vm8studio). A numeração é independente da edição para computador.

O [guia do primeiro uso](HOW_TO_USE.pt-BR.md) acompanha um exemplo do início ao fim. Em **Popcount**, use a entrada `0xA5`, clique em **Assemble** e depois em **Run**. A CPU termina com a saída `0x04` após 126 ciclos. O valor 4 indica quantos bits da entrada valem 1.

## O que observar

O registrador A recebe resultados e o B auxilia os cálculos. PC aponta para a próxima instrução. SP controla uma pilha de 16 bytes. Dos 256 endereços, 238 guardam programa e dados. Os endereços `0xEE` e `0xEF` simulam entrada e saída.

No computador, a partir da versão 1.2.0, pressione **F2** para estudar uma instrução e **F7** para explorar o programa montado. No VM8 Studio para Android a partir da versão 1.1.0, use **Help > Processor** e **Flowchart**. Experimente os dois caminhos de uma decisão e compare a contagem de visitas após mudar a entrada.

O laço passa oito vezes por `JNZ`. Em sete delas, o processador volta ao início do laço. Na última, ele sai. Onde aparecem essas duas contagens?

![Popcount no VM8 Studio, entrada 0xA5, saída 0x04, sete retornos e uma saída do laço](docs/popcount-flow.png)

## Compilar e testar no Linux

Para o simulador de terminal, use GCC com suporte a C17 e GNU Make. Os testes também usam Python 3, Bash e utilitários Unix. Na raiz do repositório, execute o bloco abaixo.

```sh
make test
make assemble-popcount
make run-popcount INPUT_VALUE=0xA5
```

Para a interface gráfica, consulte as [dependências de compilação](docs/STUDIO.md) e execute `make studio-linux`. A [explicação do sistema](docs/HOW_IT_WORKS.pt-BR.md) detalha as instruções. A [referência de terminal](README.md#command-line-development-requirements-and-quick-start) apresenta as demais opções em inglês.

## Autor e licença

**Icaro Ramos Rodrigues dos Santos** · Engenheiro eletrônico
[Contato](mailto:icaroelt@gmail.com) · [GitHub](https://github.com/IcaroRamosDM) · [LinkedIn](https://www.linkedin.com/in/icaro-ramos-r/)
[Licença MIT](LICENSE) · [Privacidade no Android](docs/PRIVACY_POLICY.md)
