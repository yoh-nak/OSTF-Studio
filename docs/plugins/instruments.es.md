# Instrumentos

[![English](../images/navigation/lang-en.svg)](instruments.en.md) [![日本語](../images/navigation/lang-ja.svg)](instruments.md) [![Español](../images/navigation/lang-es.svg)](instruments.es.md) [![简体中文](../images/navigation/lang-zh.svg)](instruments.zh-CN.md)

[Índice de plug-ins](es.md) · [Manual de Studio](../manual/es.md)

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

## OSTF Studio

Abre un OSTFP desde el menú **File**. Como instrumento VST3, Studio recibe MIDI y puede seguir el transporte de la DAW, y devuelve la mezcla en estéreo. En **Copper Mile**, compara las tomas de guitarra con los botones de auriculares.

[Guía de controles](ostf-studio.es.md)

![Controles de OSTF Studio](../images/plugins/ostf-studio.png)

## GM Sound Module

Instrumento General MIDI de 16 partes que reproduce varios canales MIDI en una sola instancia. Las capturas corresponden a la versión en desarrollo.

En **16-Part Mixer** puedes ajustar el programa, el volumen, el panorama, la expresión, el silencio y el solo de los 16 canales en una pantalla. Los medidores y **Playing Ch** indican qué partes están sonando. Reproduce **Blue Hour Waltz (Shared GM)** desde el compás 9 para comparar la actividad de la batería con la salida de audio compartida.

![Mezclador de 16 partes de GM Sound Module](../images/plugins/gm-sound-module-mixer.png)

Haz clic en un número de canal o selecciona un canal en **Part Detail**. Ajusta el MSB y LSB del banco, la transposición, la afinación fina, el rango de inflexión de tono en semitonos y cents y el pedal de resonancia. El nivel y la afinación de **System / All Parts** se aplican a todas las partes. **Load SoundFont** carga un SF2 y **Factory bank** restaura el banco incluido. Las variaciones ausentes usan el programa base.

![Ajustes de parte y sistema de GM Sound Module](../images/plugins/gm-sound-module-part.png)

## OSTF Formant Singer

Asigna un sonido de voz a una melodía y edita la letra y su pronunciación en Studio. Escucha cómo cambian las sílabas al modificar su asignación a notas.

En la compilación de desarrollo, **Vocal Input** muestra la letra alineada, el fonema actual, la nota y el canal MIDI. **Received Expression** muestra CC11, vibrato, deslizamiento de entrada, caída, acento y pitch bend MIDI. **Recent Articulation** recoge las últimas sílabas o respiraciones. Reproduce la parte en Studio o carga un OSTF y arranca el transporte de la DAW. También se muestran las notas MIDI sin letra alineada.

![Letra japonesa recibida, fonema, expresión e historial en OSTF Formant Singer](../images/plugins/ostf-formant-singer-monitor.png)

## FM Synth

Elige una relación de modulación y ajusta **Tone** con una nota sostenida. El gráfico muestra la portadora y la señal modulada.

![Controles de FM Synth](../images/plugins/fm-synth.png)

## AN Synth

Mantén una nota grave y mueve **Tone** para escuchar cómo cambia el brillo al variar el filtro paso bajo.

![Controles de AN Synth](../images/plugins/analog-synth.png)

## WT Synth

Compara **Air Pad** y **Digital Stab**. Mueve **Tone** con un acorde sostenido y observa la posición activa en la tabla de ondas.

![Controles de WT Synth](../images/plugins/wavetable-synth.png)

## Drum Machine

Toca los pads o envíales notas MIDI. Compara el mismo patrón con **Studio Kit** y **Tight Machine**.

![Controles de Drum Machine](../images/plugins/drum-machine.png)

## Instrument Rack

Añade dos capas de instrumentos que respondan a la misma interpretación MIDI. Ajusta **Layer level** mientras sostienes un acorde.

![Controles de Instrument Rack](../images/plugins/instrument-rack.png)

## Asterism

Elige **Lead / GM** o **Pad / GM**. Arrastra una traza OSC para cambiar la forma de onda y usa el diagrama FM para seguir el flujo entre operadores.

[Guía de controles](super-knobber-lead.es.md)

![Controles de Asterism](../images/plugins/super-knobber-lead.png)

## PM Synth Piano

**Novedad en Alpha 3 pública**

Toca un acorde con pedal y ajusta **Damper**, **Sympathetic** y **Pedal Resonance** para comparar la cola de resonancia.

![Controles de PM Synth Piano](../images/plugins/super-knobber-piano.png)

## PM Synth Organ

**Novedad en Alpha 3 pública**

Sostén un acorde y cambia el registro. Compara cómo los tiradores cambian la mezcla de armónicos.

![Controles de PM Synth Organ](../images/plugins/super-knobber-organ.png)

## PM Synth Guitar

**Novedad en Alpha 3 pública**

Toca la frase con distintas velocidades y prueba el wah con CC11. Compara la articulación y la respuesta de las cuerdas.

![Controles de PM Synth Guitar](../images/plugins/super-knobber-guitar.png)
