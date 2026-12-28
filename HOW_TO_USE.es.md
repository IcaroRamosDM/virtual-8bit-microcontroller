# VM8 Studio · Primer uso

[English](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.md) · [Português brasileiro](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.pt-BR.md) · Español

Vas a contar cuántos bits de un número valen 1. El programa ya incluye el ejemplo. Guarda tu trabajo antes de cambiar de archivo. Los nombres en negrita corresponden a los controles en inglés.

## Haz la primera prueba

1. Abre **VM8 Studio** y elige **Examples > Popcount** en el escritorio. En Android, toca **Files > Popcount example**.
2. Escribe `0xA5` en **Input** y pulsa **Apply**. En el móvil, abre **CPU** y toca **Apply input and clock**.
3. Usa **Assemble** para traducir el texto a instrucciones y **Run** para ejecutarlas.
4. Comprueba que la CPU se detuvo con una salida de `0x04` tras 126 ciclos. En binario, `0xA5` es `10100101`. Cuatro posiciones valen 1.
5. Cambia la entrada a `0xFF`. Pulsa **Reset** y **Run**. El resultado cambia a `0x08` en 138 ciclos. Los ocho bits valen 1.

El reloj de 1 MHz representa un microsegundo por ciclo. La velocidad de la animación cambia el tiempo de espera sin alterar el número de ciclos.

## Sigue una decisión en el diagrama

Vuelve a `0xA5` y aplica la entrada. En la versión de escritorio 1.2.0, abre **Flowchart** con F7. En VM8 Studio para Android a partir de la versión 1.1.0, toca **Flowchart** encima del editor.

1. Sigue **Next** hasta `0x0E`. La instrucción CALL guarda la dirección de retorno.
2. Elige **Call** hasta `0x1C`. Sigue **Yes** o **No** para ver si el programa suma 1 al contador.
3. Sigue **Return** hasta `0x10`. La instrucción JNZ vuelve siete veces al inicio del bucle y sale una vez. Comprueba la salida tras **No**.
4. Usa **Go to source** para localizar la primera instrucción del bloque. En Android, **Back** recorre el camino en sentido inverso. En el escritorio, utiliza la tecla de retroceso.

La vista previa empieza desde cero en otra CPU e ignora los puntos de interrupción. El número de visitas depende de la entrada aplicada. RET muestra los destinos observados en la vista previa. Un aviso indica el límite de 10.000 instrucciones, memoria modificada, dirección sin instrucción o fallo de la CPU. Si cambias el texto, **Flowchart** ensambla el nuevo código y reinicia la CPU cuando el ensamblado tiene éxito.

## Explora la CPU y corrige errores

- Usa **Reset** y **Step** para seguir una instrucción a la vez. Pulsa F2 en el escritorio o toca **Help > Processor** en el móvil para estudiar el recorrido de la instrucción.
- Si falla el ensamblado, la CPU muestra el resultado anterior para su consulta. Pulsa F4 o toca **Go to error**, corrige la línea y vuelve a usar **Assemble**. Comprueba que el contador de ciclos esté en cero antes de ejecutar.
- En el escritorio, pulsa F1 para abrir la ayuda y desmarca **View > Identity colors** para ver los colores clásicos. En el móvil, elige **Help > Use classic colors**. Al iniciar otra sesión se restablece la paleta predeterminada.
- En Android, usa **Files > Save source…** para guardar el texto antes de reemplazar el borrador. **Export binary…** guarda solo los bytes de la máquina virtual.

Consulta la [guía del sistema en inglés](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/docs/HOW_IT_WORKS.md) para estudiar los registros y las instrucciones.
