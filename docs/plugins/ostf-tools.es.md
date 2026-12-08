# OSTF Tools

[![English](../images/navigation/lang-en.svg)](ostf-tools.en.md) [![日本語](../images/navigation/lang-ja.svg)](ostf-tools.md) [![Español](../images/navigation/lang-es.svg)](ostf-tools.es.md) [![简体中文](../images/navigation/lang-zh.svg)](ostf-tools.zh-CN.md)

[Índice de plug-ins](es.md) · [Manual de Studio](../manual/es.md)

Abre cada herramienta desde la llave correspondiente a su ámbito.

[New Project Generator](#new-project-generator) · [Scale Guide](#scale-guide) · [CAGED Guitar Chord Scale Guide](#caged-guitar-chord-scale-guide) · [Chord Voicing Guide](#chord-voicing-guide) · [OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

## New Project Generator

**Versión de desarrollo** · [Código fuente y manual](https://github.com/yoh-nak/OSTF-Studio/blob/codex/new-project-generator-development/docs/manual/en.md#generate-a-new-project)

Activa el componente opcional **New Project Generator** en la instalación de desarrollo y arrastra la herramienta desde el explorador de OSTF Tools al arreglo o a las herramientas globales.

1. Busca entre **196 estructuras de 28 géneros**, incluidos City Pop, K-Pop, neo soul y góspel. Define el tempo y el compás y ajusta las secciones y las pistas.
2. Escucha tres propuestas locales y edita los acordes por sección. La guía de instrucciones permite buscar ejemplos para el género de la canción. Compara y recupera las versiones locales, editadas o generadas con IA.
3. Crea arreglos MIDI locales o con IA a partir de los acordes elegidos. Escucha con el instrumento GM interno a un tempo independiente y sigue la reproducción con el cursor. Amplía la vista de las pistas para revisar el arreglo y asigna instrumentos a las pistas MIDI después de aplicarlo.

[![Estructura y pistas](../images/new-project-generator-start.png)](../images/new-project-generator.png)

[![Propuestas de acordes y guía](../images/new-project-generator-music.png)](../images/new-project-generator-music.png)

[![Borrador y pistas de escucha](../images/new-project-generator-song.png)](../images/new-project-generator-song.png)

## Learning Tools

**Versión de desarrollo**

Asigna un instrumento a una pista MIDI melódica. Arrastra una guía desde **Plug-ins → OSTF Tools** a esa pista o ábrela con la llave de la pista. La escucha utiliza el instrumento de la pista y funciona de forma independiente de la partitura y del transporte del proyecto. Los ajustes se guardan en la ranura de la herramienta en OSTFP.

### Scale Guide

Consulta las notas y los grados de una escala en el piano, la guitarra o el bajo. En las escalas compatibles de siete notas puedes estudiar las tríadas y los acordes de séptima de cada grado. Compara do mayor con re dórico para escuchar cómo cambia el carácter de las mismas notas con otra tónica.

[![Teclado, modos relacionados y acordes de séptima de cada grado en Scale Guide](../images/plugins/scale-guide.png)](../images/plugins/scale-guide.png)

### CAGED Guitar Chord Scale Guide

Sigue las formas C, A, G, E y D por el diapasón y consulta las escalas superpuestas en posiciones bajas y altas. En do mayor, compara la forma abierta C con la forma A vecina. La guía indica las notas que comparten cuerda y traste, y las que suenan a la misma altura en cuerdas diferentes.

[![Diapasón y comparación de las formas C y A en la guía CAGED](../images/plugins/caged-guide.png)](../images/plugins/caged-guide.png)

### Chord Voicing Guide

Elige un acorde, un instrumento de estudio, un género, el número de intérpretes y una técnica para ver la distribución por manos y partes. En Cmaj7, selecciona **Drop 2** para ver la nota que baja una octava y escuchar las dos disposiciones. Para instrumentos transpositores, puedes ver la altura real y la escrita, y elegir la grafía enarmónica.

[![Comparación Drop 2, teclado y distribución por manos en Chord Voicing Guide](../images/plugins/chord-voicing-guide.png)](../images/plugins/chord-voicing-guide.png)

## OSTF Scale Editor

Examina los acordes de la sección y prueba una escala. Desde la llave de la pista puedes revisar dónde se aplicará la propuesta antes de incorporarla.

![Controles de OSTF Scale Editor](../images/plugins/ostf-scale-editor.png)

## OSTF Velocity Shaper

**Novedad en Alpha 3 pública**

Selecciona notas en el piano roll. Previsualiza una curva de velocidad y escucha cómo cambia el énfasis antes de aplicarla.

![Controles de OSTF Velocity Shaper](../images/plugins/ostf-velocity-shaper.png)

## OSTF Guitar Voicer

**Novedad en Alpha 3 pública**

Parte de un acorde y compara las posiciones de guitarra. Revisa las cuerdas abiertas y el registro al elegir una digitación.

![Controles de OSTF Guitar Voicer](../images/plugins/ostf-guitar-voicer.png)

## OSTF Motif Expander

**Novedad en Alpha 3 pública**

Selecciona una frase y prueba variaciones conservando el motivo reconocible. Revisa la propuesta antes de aplicarla a la toma.

![Controles de OSTF Motif Expander](../images/plugins/ostf-motif-expander.png)

## OSTF Note Split

**Novedad en Alpha 3 pública**

Divide las notas seleccionadas en ataques más cortos. Revisa las posiciones, duraciones y velocidades de los ataques en la vista previa.

![Controles de OSTF Note Split](../images/plugins/ostf-note-split.png)

## OSTF Chord Trigger

**Novedad en Alpha 3 pública**

Pulsa una nota MIDI para disparar el acorde asignado. Cambia el acorde y compara el registro de las notas emitidas.

![Controles de OSTF Chord Trigger](../images/plugins/ostf-chord-trigger.png)

## OSTF Rhythm Generator

**Novedad en Alpha 3 pública**

Selecciona un patrón rítmico, mantén notas y compara cómo se distribuyen los ataques en el compás.

![Controles de OSTF Rhythm Generator](../images/plugins/ostf-rhythm-generator.png)

## OSTF Quantize

**Novedad en Alpha 3 pública**

Elige una rejilla y compara la interpretación antes y después de acercar los ataques al pulso.

![Controles de OSTF Quantize](../images/plugins/ostf-quantize.png)

## OSTF Arpeggiator

**Novedad en Alpha 3 pública**

Sostén un acorde y compara los órdenes de arpegio. Cambia la división rítmica para controlar la velocidad.

![Controles de OSTF Arpeggiator](../images/plugins/ostf-arpeggiator.png)

## OSTF Velocity Range

**Novedad en Alpha 3 pública**

Ajusta los límites de velocidad y compara notas suaves y fuertes con el mismo instrumento.

![Controles de OSTF Velocity Range](../images/plugins/ostf-velocity-range.png)

## OSTF Legato

**Novedad en Alpha 3 pública**

Ajusta la duración para unir notas consecutivas. Escucha el resultado en una frase de sonidos sostenidos.

![Controles de OSTF Legato](../images/plugins/ostf-legato.png)

## OSTF Practice Drummer

**Novedad en Alpha 3 pública**

Selecciona un acompañamiento rítmico y dirígelo a tu instrumento de batería para practicar con sus sonidos.

![Controles de OSTF Practice Drummer](../images/plugins/ostf-practice-drummer.png)

## OSTF Transpose

**Novedad en Alpha 3 pública**

Cambia el desplazamiento en semitonos y toca la misma frase para probar otro registro.

![Controles de OSTF Transpose](../images/plugins/ostf-transpose.png)

[Índice de plug-ins](es.md)
