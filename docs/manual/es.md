# Primeros pasos con OSTF Studio

[![English](../images/navigation/lang-en.svg)](en.md) [![日本語](../images/navigation/lang-ja.svg)](README.md) [![Español](../images/navigation/lang-es.svg)](es.md) [![简体中文](../images/navigation/lang-zh.svg)](zh-CN.md)

[Inicio](../languages/es.md)

1. Descarga Studio desde la [página del proyecto](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.4). Abre la aplicación y selecciona tus dispositivos de sonido y MIDI en **Settings**.
2. Elige **File → Demo songs → Paper Lantern Replies** y pulsa **Play**. La vista **Live Session** muestra tomas por sección. Pulsa **Piano Roll** para ver las notas.
3. Abre un archivo `.ostf` con **File → Open project…**. Guarda como OSTF para compartir la partitura y como OSTFP para conservar la configuración de producción de Studio.
4. Usa el navegador de plug-ins para buscar instrumentos o efectos y arrastrarlos a una pista compatible. Filtra por **OSTF Tools** para localizar las herramientas de composición.

![Sesión en vivo de OSTF Studio](../images/development-preview/ostf-studio-live-session.png)

[Crear OSTF y partituras PDF con ChatGPT](chatgpt-files.es.md) · [Catálogo ilustrado de plug-ins](../plugins/es.md) · [Manual completo (inglés)](en.md)

<a name="chord-roll"></a>

## Editar las voces de un acorde

Abre **File → Demo songs → Blue Hour Waltz**. En Arrangement, haz clic en el primer **Dm7** de la fila **Chord**. Sube la nota más aguda un semitono en el piano roll. El inicio y la duración del acorde se mantienen. Arrastra el control de velocidad bajo la nota para ajustar su intensidad. Para cambiar el símbolo del acorde, elige **Edit value...** en el panel izquierdo.

![Voces de Dm7 por colores en el piano roll](../images/chord-voicing.png)

<a name="track-freeze"></a>

## Congelar y descongelar pistas

Detén la reproducción. Haz clic derecho en la cabecera de la pista en Arrangement o Mixer y selecciona **Freeze track**. El nombre de la pista aparece con **[Frozen]** en Arrangement. Elige **Unfreeze track** para volver al instrumento y los efectos originales. Para hacerlo en bloque, usa **Track → Freeze all tracks** o **Track → Unfreeze all tracks**.

Durante la reproducción normal en Arrangement, Studio reutiliza temporalmente el audio del instrumento y los efectos de inserción. Puedes seguir ajustando el volumen, el panorama y los envíos. Las pistas que comparten instrumento se congelan juntas. Se omiten las pistas MIDI externas, las que intervienen en una cadena lateral y las pistas MIDI sin instrumento disponible. La caché dura durante la sesión abierta. Las notas, tomas y clips de audio permanecen en el proyecto.

![Dos pistas de audio congeladas en la vista Arrangement](../images/track-freeze-development.png)
