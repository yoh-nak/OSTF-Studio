# EQ, filtros y dinámica

[![English](../images/navigation/lang-en.svg)](eq-dynamics.en.md) [![日本語](../images/navigation/lang-ja.svg)](eq-dynamics.md) [![Español](../images/navigation/lang-es.svg)](eq-dynamics.es.md) [![简体中文](../images/navigation/lang-zh.svg)](eq-dynamics.zh-CN.md)

[Índice de plug-ins](es.md) · [Manual de Studio](../manual/es.md)

[EQ](#eq) · [Parametric EQ](#parametric-eq) · [8-Band EQ](#8-band-eq) · [Graphic EQ](#graphic-eq) · [Dynamic EQ](#dynamic-eq) · [Filter](#filter) · [High-Pass Filter](#high-pass-filter) · [Low-Pass Filter](#low-pass-filter) · [Compressor](#compressor) · [Bus Compressor](#bus-compressor) · [Multiband Compressor](#multiband-compressor) · [Multiband Bus Compressor](#multiband-bus-compressor) · [Limiter](#limiter) · [Gate](#gate) · [De-Esser](#de-esser) · [Unmask](#unmask) · [Visual Mic](#visual-mic) · [Visual Pickup](#visual-pickup) · [Visual Noise Gate](#visual-noise-gate) · [Visual Noise Cancel](#visual-noise-cancel) · [Visual Rider](#visual-rider)

## EQ

Prueba un recorte suave y compara con el efecto desactivado a un volumen parecido.

![Controles de EQ](../images/plugins/eq.png)

## Parametric EQ

Elige frecuencia, ganancia y ancho de banda para corregir una zona concreta.

![Controles de Parametric EQ](../images/plugins/parametric-eq.png)

## 8-Band EQ

Reparte los ajustes entre ocho bandas. Empieza con cambios pequeños en graves y medios.

![Controles de 8-Band EQ](../images/plugins/8-band-eq.png)

## Graphic EQ

Mueve los deslizadores de frecuencia fija y escucha cómo cambia el balance.

![Controles de Graphic EQ](../images/plugins/graphic-eq.png)

## Dynamic EQ

Ajusta el umbral para que la banda se mueva cuando la frecuencia problemática sobresale.

![Controles de Dynamic EQ](../images/plugins/dynamic-eq.png)

## Filter

Cambia el tipo de filtro y mueve el corte mientras se reproduce un bucle.

![Controles de Filter](../images/plugins/filter.png)

## High-Pass Filter

Sube el corte hasta reducir el ruido grave sin perder cuerpo en la pista.

![Controles de High-Pass Filter](../images/plugins/high-pass-filter.png)

## Low-Pass Filter

Baja el corte para suavizar los agudos y compara con la mezcla completa.

![Controles de Low-Pass Filter](../images/plugins/low-pass-filter.png)

## Compressor

Ajusta umbral y relación. Observa la reducción de ganancia y compara a un volumen similar.

![Controles de Compressor](../images/plugins/compressor.png)

## Bus Compressor

Colócalo en un grupo y ajusta el ataque para controlar el nivel del conjunto preservando el pulso.

![Controles de Bus Compressor](../images/plugins/bus-compressor.png)

## Multiband Compressor

Controla por separado las bandas que necesitan compresión y escucha cómo quedan las demás.

![Controles de Multiband Compressor](../images/plugins/multiband-compressor.png)

## Multiband Bus Compressor

Prueba ajustes moderados por banda en un bus y compara con el efecto desactivado.

![Controles de Multiband Bus Compressor](../images/plugins/multiband-bus-compressor.png)

## Limiter

Ajusta el techo y vigila la reducción de ganancia en los picos más fuertes.

![Controles de Limiter](../images/plugins/limiter.png)

## Gate

Sube el umbral hasta atenuar el ruido entre frases y comprueba que los ataques suaves se conservan.

![Controles de Gate](../images/plugins/gate.png)

## De-Esser

Encuentra la sibilancia con **Detector Hz** y limita la reducción con **Maximum cut dB**.

![Controles de De-Esser](../images/plugins/de-esser.png)

## Unmask

Envía la voz a la entrada de cadena lateral y ajusta **Max cut (dB)** para abrir espacio en la pista insertada.

![Controles de Unmask](../images/plugins/unmask.png)

## Visual Mic

**Prototipo de Alpha 4 pública. Disponible en la compilación de desarrollo.** Los instaladores de Alpha 3 pública no lo incluyen.

Selecciona el micrófono de entrada y el de destino. **Low cut** está disponible de forma independiente para el U 87 Ai cardioide. **Proximity** aproxima el refuerzo de graves en micrófonos direccionales. Las gráficas superiores muestran la EQ, y las inferiores el espectro medido. Compara **Audition input**, **Flatten** y **Convert**. El ajuste se limita a unos 8 dB por etapa.

[Curva del fabricante U 87 Ai](https://www.neumann.com/en/products/microphones/u-87-ai/)

![Controles de Visual Mic](../images/plugins/visual-mic.png)

## Visual Pickup

**Prototipo de Alpha 4 pública. Disponible en la compilación de desarrollo.** Los instaladores de Alpha 3 pública no lo incluyen.

Inserta el efecto en una señal DI limpia y elige **Electric guitar** o **Electric bass**. Selecciona los tipos de pastilla de entrada y destino, y compara **Audition input**, **Flatten** y **Convert**. Para imitar la resonancia acústica, activa **Acoustic body IR**, carga un WAV mono o estéreo de hasta 0,5 s y 1 MiB, y ajusta la mezcla. **Body EQ** y **Comp** actúan sobre la señal procesada. El WAV se guarda en el estado VST3. Las curvas y figuras son modelos genéricos.

Usa un IR autorizado que corresponda al tipo de instrumento. Los analizadores siguen la señal en cada etapa y la gráfica superior del IR muestra su respuesta antes de aplicar EQ y compresión.

![Controles de Visual Pickup](../images/plugins/visual-pickup.png)

## Visual Noise Gate

**Prototipo de Alpha 4 pública.** Los instaladores de Alpha 3 pública no lo incluyen.

Con la entrada de línea al nivel de interpretación, pulsa **Learn idle noise (2 s)** sin tocar y luego **Apply learned threshold**. Ajusta **Hold** y **Release** para conservar las colas. La puerta atenúa en los silencios y deja pasar la señal cuando se abre.

![Controles de Visual Noise Gate](../images/plugins/visual-noise-gate.png)

## Visual Noise Cancel

**Prototipo de Alpha 4 pública.** Los instaladores de Alpha 3 pública no lo incluyen.

Usa **Line** para zumbido eléctrico: deja el instrumento en silencio y mide dos segundos. Usa **Mic** para aire acondicionado u otros sonidos constantes de la sala: conserva el ajuste del micrófono y mide tres segundos antes de cantar. Los perfiles se guardan por separado. Pulsa **Apply profile** y usa **Removed** para comprobar si también se ha reducido parte de la interpretación. A 48 kHz, la latencia es de unos 43 ms.

![Controles de Visual Noise Cancel](../images/plugins/visual-noise-cancel.png)

## Visual Rider

**Prototipo de Alpha 4 pública.** Los instaladores de Alpha 3 pública no lo incluyen.

Pon **Target level** al nivel que busques en la mezcla. El fader automático sube o baja una sola ganancia estéreo y muestra sus movimientos junto a la entrada y la salida. **Max boost** y **Max cut** limitan el recorrido. **Ignore below** hace volver el fader a la ganancia unitaria durante los silencios. El efecto no añade latencia de anticipación.

![Controles de Visual Rider](../images/plugins/visual-rider.png)

[Índice de plug-ins](es.md)
