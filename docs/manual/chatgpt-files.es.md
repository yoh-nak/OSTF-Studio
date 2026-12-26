# Crear OSTF con ChatGPT y preparar una partitura PDF

[![English](../images/navigation/lang-en.svg)](chatgpt-files.en.md) [![日本語](../images/navigation/lang-ja.svg)](chatgpt-files.ja.md) [![Español](../images/navigation/lang-es.svg)](chatgpt-files.es.md) [![简体中文](../images/navigation/lang-zh.svg)](chatgpt-files.zh-CN.md)

[Inicio](../languages/es.md)

## Componer o editar en OSTF

Descarga [Evening Walk](../../examples/chatgpt/evening-walk.ostf) para probar. Adjunta el archivo en ChatGPT o pega el JSON completo. Si tu chat acepta JSON pero no reconoce la extensión, usa una copia con extensión `.json`. Para escribir tu propia canción, describe el estilo, las secciones y las partes. Utiliza el ejemplo como estructura y guarda el resultado como `.ostf`.

```text
Usa el OSTF adjunto como ejemplo de formato. Crea ocho compases de jazz en 4/4,
a 96 BPM, con melodía y bajo. Conserva la versión y los PPQ del ejemplo. Usa IDs
únicos, posiciones y duraciones coherentes. Devuelve el OSTF completo y comprueba
duración, compás y número de notas. Si no puedes adjuntar un archivo, devuelve el JSON.
```

Cuando hayas elegido la versión final, puedes pedir un MIDI con las partes separadas. Abre el OSTF en Studio para escuchar o editar. [Guía ilustrada de importación (inglés)](chatgpt-files.en.md#apply-to-tracks) · [Ejemplos de prompts (inglés)](chatgpt-prompts.en.md)

## Crear una guía de melodía y acordes o una partitura PDF

Adjunta el OSTF final. Primero confirma las partes, los compases y las tomas de origen. Guarda el resultado como MusicXML editable y, si la conversación dispone de un motor de notación, pide también el PDF.

```text
Convierte el OSTF adjunto en una guía para ensayo. Usa el título del archivo.
Créditos: compositor [nombre], letrista [nombre], arreglista [nombre].
Omite cualquier crédito sin datos. Usa A4 vertical, compases 1–4, Melody en
clave de sol y los acordes originales encima. Si hay letra alineada, pon la
letra escrita debajo de cada nota. Indica las escalas explícitas como texto.
Conserva la armadura, el compás y el tempo documentados. No deduzcas una
armadura de los nombres de escalas. Usa la altura de concierto y señala las
tomas o repeticiones ambiguas antes de convertir. Entrega MusicXML y un PDF real
si existe un motor de notación. Comprueba compases, acordes y notas.
```

Para una partitura de conjunto, pide «Melody en clave de sol y Bass en clave de fa, en ese orden, con silencios y nombre de cada parte». Puedes pedir solo las partes que van a tocarse o una parte por archivo. Revisa los créditos, la letra, las barras y los saltos de página.

Si el PDF no está disponible, abre el MusicXML en MuseScore Studio y exporta a PDF desde **Archivo → Exportar**. Si tu chat solo devuelve texto, guarda el XML completo en UTF-8 como `.musicxml`. [Importar MusicXML](https://handbook.musescore.org/en_gb/file-management/working-with-musicxml-files) · [Exportar a PDF](https://handbook.musescore.org/it/file-management/file-export)
