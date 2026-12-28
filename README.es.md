# VM8 Studio · Microcontrolador virtual de 8 bits

[English](README.md) · [Português brasileiro](README.pt-BR.md) · Español

Escribe un programa en ensamblador y observa cómo cambia el estado de la CPU con cada instrucción. VM8 simula un procesador de 8 bits en C. El ensamblador traduce las instrucciones a los bytes que ejecuta la CPU. Los ejemplos, el editor, los diagramas y la ayuda funcionan sin conexión.

## Primeros pasos

Elige el archivo adecuado en la [página de versiones](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/releases/latest).

- **Ubuntu o Debian de 64 bits** — abre el paquete `.deb` con el instalador de aplicaciones. Busca VM8 Studio en el menú. Desde la versión 1.2.0, la guía en español está en `/usr/share/doc/vm8-studio/README.es.md`.
- **Linux x86-64 portátil** — permite la ejecución del archivo AppImage y ábrelo. Requiere glibc 2.36 o posterior y X11 o XWayland.
- **Windows x64** — abre `vm8-studio.exe`.
- **Android** — instala la aplicación desde [Google Play](https://play.google.com/store/apps/details?id=com.icaroramos.vm8studio). Su numeración es independiente de la versión de escritorio.

La [guía de uso](HOW_TO_USE.es.md) recorre un ejemplo completo. En **Popcount**, utiliza la entrada `0xA5`, pulsa **Assemble** y luego **Run**. La CPU termina con una salida de `0x04` tras 126 ciclos. El valor 4 indica cuántos bits de la entrada valen 1.

## Qué observar

El registro A recibe los resultados y B ayuda en los cálculos. PC indica la siguiente instrucción. SP controla una pila de 16 bytes. De las 256 direcciones, 238 almacenan programas y datos. Las direcciones `0xEE` y `0xEF` simulan la entrada y la salida.

En el escritorio, desde la versión 1.2.0, pulsa **F2** para estudiar una instrucción y **F7** para explorar el programa ensamblado. En VM8 Studio para Android a partir de la versión 1.1.0, abre **Help > Processor** y **Flowchart**. Sigue los dos caminos de una decisión y compara el número de visitas tras cambiar la entrada.

El bucle pasa ocho veces por `JNZ`. El procesador vuelve al inicio siete veces y sale una vez. ¿Dónde se ven ambas cifras?

![Popcount en VM8 Studio, entrada 0xA5, salida 0x04, siete saltos y una salida del bucle](docs/popcount-flow.png)

## Compilar y probar en Linux

Para el simulador de terminal, utiliza GCC con soporte para C17 y GNU Make. Las pruebas también usan Python 3, Bash y utilidades Unix. En la raíz del repositorio, ejecuta los siguientes comandos.

```sh
make test
make assemble-popcount
make run-popcount INPUT_VALUE=0xA5
```

Para la interfaz gráfica, consulta las [dependencias de compilación](docs/STUDIO.md) y ejecuta `make studio-linux`. La [guía del sistema](docs/HOW_IT_WORKS.md) explica las instrucciones. La [referencia de terminal](README.md#command-line-development-requirements-and-quick-start) detalla las demás opciones en inglés.

## Autor y licencia

**Icaro Ramos Rodrigues dos Santos** · Ingeniero electrónico
[Contacto](mailto:icaroelt@gmail.com) · [GitHub](https://github.com/IcaroRamosDM) · [LinkedIn](https://www.linkedin.com/in/icaro-ramos-r/)
[Licencia MIT](LICENSE) · [Privacidad en Android](docs/PRIVACY_POLICY.md)
