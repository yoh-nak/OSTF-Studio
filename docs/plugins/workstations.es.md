# Instrumentos / OSTF Tools

[![English](../images/navigation/lang-en.svg)](workstations.en.md) [![日本語](../images/navigation/lang-ja.svg)](workstations.md) [![Español](../images/navigation/lang-es.svg)](workstations.es.md) [![简体中文](../images/navigation/lang-zh.svg)](workstations.zh-CN.md)

[Índice de plug-ins](es.md) · [Manual de Studio](../manual/es.md)

<a name="catalogue-instruments"></a>

## Instrumentos

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

### OSTF Studio

Abre un OSTFP desde el menú **File**. Como instrumento VST3, Studio recibe MIDI y puede seguir el transporte de la DAW, y devuelve la mezcla en estéreo. En **Copper Mile**, compara las tomas de guitarra con los botones de auriculares.

[Guía de controles](ostf-studio.es.md)

![Controles de OSTF Studio](../images/plugins/ostf-studio.png)

### GM Sound Module

Instrumento General MIDI de 16 partes que reproduce varios canales MIDI en una sola instancia. Las capturas corresponden a la versión en desarrollo.

En **16-Part Mixer** puedes ajustar el programa, el volumen, el panorama, la expresión, el silencio y el solo de los 16 canales en una pantalla. Los medidores y **Playing Ch** indican qué partes están sonando. Reproduce **Blue Hour Waltz (Shared GM)** desde el compás 9 para comparar la actividad de la batería con la salida de audio compartida.

![Mezclador de 16 partes de GM Sound Module](../images/plugins/gm-sound-module-mixer.png)

Haz clic en un número de canal o selecciona un canal en **Part Detail**. Ajusta el MSB y LSB del banco, la transposición, la afinación fina, el rango de inflexión de tono en semitonos y cents y el pedal de resonancia. El nivel y la afinación de **System / All Parts** se aplican a todas las partes. **Load SoundFont** carga un SF2 y **Factory bank** restaura el banco incluido. Las variaciones ausentes usan el programa base.

![Ajustes de parte y sistema de GM Sound Module](../images/plugins/gm-sound-module-part.png)

### OSTF Formant Singer

Asigna un sonido de voz a una melodía y edita la letra y su pronunciación en Studio. Escucha cómo cambian las sílabas al modificar su asignación a notas.

En la compilación de desarrollo, **Vocal Input** muestra la letra alineada, el fonema actual, la nota y el canal MIDI. **Received Expression** muestra CC11, vibrato, deslizamiento de entrada, caída, acento y pitch bend MIDI. **Recent Articulation** recoge las últimas sílabas o respiraciones. Reproduce la parte en Studio o carga un OSTF y arranca el transporte de la DAW. También se muestran las notas MIDI sin letra alineada.

![Letra japonesa recibida, fonema, expresión e historial en OSTF Formant Singer](../images/plugins/ostf-formant-singer-monitor.png)

### FM Synth

Elige una relación de modulación y ajusta **Tone** con una nota sostenida. El gráfico muestra la portadora y la señal modulada.

![Controles de FM Synth](../images/plugins/fm-synth.png)

### AN Synth

Mantén una nota grave y mueve **Tone** para escuchar cómo cambia el brillo al variar el filtro paso bajo.

![Controles de AN Synth](../images/plugins/analog-synth.png)

### WT Synth

Compara **Air Pad** y **Digital Stab**. Mueve **Tone** con un acorde sostenido y observa la posición activa en la tabla de ondas.

![Controles de WT Synth](../images/plugins/wavetable-synth.png)

### Drum Machine

Toca los pads o envíales notas MIDI. Compara el mismo patrón con **Studio Kit** y **Tight Machine**.

![Controles de Drum Machine](../images/plugins/drum-machine.png)

### Instrument Rack

Añade dos capas de instrumentos que respondan a la misma interpretación MIDI. Ajusta **Layer level** mientras sostienes un acorde.

![Controles de Instrument Rack](../images/plugins/instrument-rack.png)

### Asterism

Elige **Lead / GM** o **Pad / GM**. Arrastra una traza OSC para cambiar la forma de onda y usa el diagrama FM para seguir el flujo entre operadores.

[Guía de controles](super-knobber-lead.es.md)

![Controles de Asterism](../images/plugins/super-knobber-lead.png)

### PM Synth Piano

**Novedad en Alpha 3 pública**

Toca un acorde con pedal y ajusta **Damper**, **Sympathetic** y **Pedal Resonance** para comparar la cola de resonancia.

![Controles de PM Synth Piano](../images/plugins/super-knobber-piano.png)

### PM Synth Organ

**Novedad en Alpha 3 pública**

Sostén un acorde y cambia el registro. Compara cómo los tiradores cambian la mezcla de armónicos.

![Controles de PM Synth Organ](../images/plugins/super-knobber-organ.png)

### PM Synth Guitar

**Novedad en Alpha 3 pública**

Toca la frase con distintas velocidades y prueba el wah con CC11. Compara la articulación y la respuesta de las cuerdas.

![Controles de PM Synth Guitar](../images/plugins/super-knobber-guitar.png)

<a name="catalogue-ostf-tools"></a>

## OSTF Tools

[OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

### OSTF Scale Editor

Examina los acordes de la sección y prueba una escala. Desde la llave de la pista puedes revisar dónde se aplicará la propuesta antes de incorporarla.

![Controles de OSTF Scale Editor](../images/plugins/ostf-scale-editor.png)

### OSTF Velocity Shaper

**Novedad en Alpha 3 pública**

Selecciona notas en el piano roll. Previsualiza una curva de velocidad y escucha cómo cambia el énfasis antes de aplicarla.

![Controles de OSTF Velocity Shaper](../images/plugins/ostf-velocity-shaper.png)

### OSTF Guitar Voicer

**Novedad en Alpha 3 pública**

Parte de un acorde y compara las posiciones de guitarra. Revisa las cuerdas abiertas y el registro al elegir una digitación.

![Controles de OSTF Guitar Voicer](../images/plugins/ostf-guitar-voicer.png)

### OSTF Motif Expander

**Novedad en Alpha 3 pública**

Selecciona una frase y prueba variaciones conservando el motivo reconocible. Revisa la propuesta antes de aplicarla a la toma.

![Controles de OSTF Motif Expander](../images/plugins/ostf-motif-expander.png)

### OSTF Note Split

**Novedad en Alpha 3 pública**

Divide las notas seleccionadas en ataques más cortos. Revisa las posiciones, duraciones y velocidades de los ataques en la vista previa.

![Controles de OSTF Note Split](../images/plugins/ostf-note-split.png)

### OSTF Chord Trigger

**Novedad en Alpha 3 pública**

Pulsa una nota MIDI para disparar el acorde asignado. Cambia el acorde y compara el registro de las notas emitidas.

![Controles de OSTF Chord Trigger](../images/plugins/ostf-chord-trigger.png)

### OSTF Rhythm Generator

**Novedad en Alpha 3 pública**

Selecciona un patrón rítmico, mantén notas y compara cómo se distribuyen los ataques en el compás.

![Controles de OSTF Rhythm Generator](../images/plugins/ostf-rhythm-generator.png)

### OSTF Quantize

**Novedad en Alpha 3 pública**

Elige una rejilla y compara la interpretación antes y después de acercar los ataques al pulso.

![Controles de OSTF Quantize](../images/plugins/ostf-quantize.png)

### OSTF Arpeggiator

**Novedad en Alpha 3 pública**

Sostén un acorde y compara los órdenes de arpegio. Cambia la división rítmica para controlar la velocidad.

![Controles de OSTF Arpeggiator](../images/plugins/ostf-arpeggiator.png)

### OSTF Velocity Range

**Novedad en Alpha 3 pública**

Ajusta los límites de velocidad y compara notas suaves y fuertes con el mismo instrumento.

![Controles de OSTF Velocity Range](../images/plugins/ostf-velocity-range.png)

### OSTF Legato

**Novedad en Alpha 3 pública**

Ajusta la duración para unir notas consecutivas. Escucha el resultado en una frase de sonidos sostenidos.

![Controles de OSTF Legato](../images/plugins/ostf-legato.png)

### OSTF Practice Drummer

**Novedad en Alpha 3 pública**

Selecciona un acompañamiento rítmico y dirígelo a tu instrumento de batería para practicar con sus sonidos.

![Controles de OSTF Practice Drummer](../images/plugins/ostf-practice-drummer.png)

### OSTF Transpose

**Novedad en Alpha 3 pública**

Cambia el desplazamiento en semitonos y toca la misma frase para probar otro registro.

![Controles de OSTF Transpose](../images/plugins/ostf-transpose.png)

[Índice de plug-ins](es.md)
