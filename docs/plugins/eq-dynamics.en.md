# EQ, filtering and dynamics

[![English](../images/navigation/lang-en.svg)](eq-dynamics.en.md) [![日本語](../images/navigation/lang-ja.svg)](eq-dynamics.md) [![Español](../images/navigation/lang-es.svg)](eq-dynamics.es.md) [![简体中文](../images/navigation/lang-zh.svg)](eq-dynamics.zh-CN.md)

[All plug-ins](en.md) · [Studio user manual](../manual/en.md)

Insert these on the track or bus whose tone, dynamics or space in the mix you want to change.

[EQ](#eq) · [Parametric EQ](#parametric-eq) · [8-Band EQ](#8-band-eq) · [Graphic EQ](#graphic-eq) · [Dynamic EQ](#dynamic-eq) · [Filter](#filter) · [High-Pass Filter](#high-pass-filter) · [Low-Pass Filter](#low-pass-filter) · [Compressor](#compressor) · [Bus Compressor](#bus-compressor) · [Multiband Compressor](#multiband-compressor) · [Multiband Bus Compressor](#multiband-bus-compressor) · [Limiter](#limiter) · [Gate](#gate) · [De-Esser](#de-esser) · [Unmask](#unmask) · [Visual Mic](#visual-mic) · [Visual Pickup](#visual-pickup) · [Visual Noise Gate](#visual-noise-gate) · [Visual Noise Cancel](#visual-noise-cancel) · [Visual Rider](#visual-rider)

To map a hardware knob, route MIDI to the effect, open **MIDI CC**, choose a parameter and turn the knob. The menu displays the learned channel and CC number. Choose a mapped parameter to relearn or remove it. The mapping is saved with that effect instance.

Start with EQ to adjust a frequency range, Compressor to control loud passages, or Unmask to make room for a kick or vocal on a different track.

For tonal balance, start with the three-band EQ. Use Parametric EQ for a single resonance or Dynamic EQ when that resonance comes and goes.

For a vocal, compare De-Esser on consonants and Compressor on whole phrases. For drums, compare Bus Compressor on the group with Multiband Bus Compressor when the kick dominates.

## EQ

In the Windows development editor, move a low, mid or high fader to see the gain curve change across the frequency range. Play audio to read the actual output peaks beside the curve.

Three broad controls for lows, mids and highs. Move **Mid 1 kHz dB** a little in each direction to hear how the midrange changes.

![EQ showing low shelf, 1 kHz mid and high shelf](../images/plugins/eq.png)

## Parametric EQ

Four fully adjustable bands. Sweep one band’s frequency to find a resonance, then use gain and Q to set the depth and width of the cut.

![Parametric EQ showing frequency, gain and Q for each band](../images/plugins/parametric-eq.png)

## 8-Band EQ

Eight independent frequency, gain and Q controls. Combine a narrow resonance cut on one band with a broad tonal lift on another.

![8-Band EQ showing eight sets of frequency, gain and bandwidth controls](../images/plugins/8-band-eq.png)

## Graphic EQ

Ten fixed-frequency faders show the overall EQ shape at a glance. Move one band at a time to identify the part of the sound it affects.

![Graphic EQ showing ten fixed-frequency faders](../images/plugins/graphic-eq.png)

## Dynamic EQ

Reduces a band when its energy crosses the threshold. Set **Detector Hz** to the troublesome frequency, then use **Threshold** and **Maximum cut** to control the reduction.

![Dynamic EQ showing detector band, threshold, maximum cut and release](../images/plugins/dynamic-eq.png)

## Filter

Morph between low-pass, band-pass and high-pass responses. Sustain a sound and move **Low / band / high** and **Cutoff Hz** to hear the changing passband.

![Filter showing cutoff, resonance and filter type](../images/plugins/filter.png)

## High-Pass Filter

Passes highs and trims lows. Raise **Cutoff Hz** on a vocal or guitar until rumble recedes while the body of the performance remains.

![High-Pass Filter showing cutoff frequency and resonance](../images/plugins/high-pass-filter.png)

## Low-Pass Filter

Rolls off highs. Lower **Cutoff Hz** on a bright pad and adjust **Resonance Q** to emphasize the edge of the cutoff.

![Low-Pass Filter showing cutoff frequency and resonance](../images/plugins/low-pass-filter.png)

## Compressor

Evens out peaks on an individual part. Lower **Threshold dB**, then adjust **Ratio** and **Release ms** to control how firmly it reacts and recovers.

![Compressor showing threshold fader, ratio and release](../images/plugins/compressor.png)

## Bus Compressor

Compresses a group of tracks together. Insert it on a drum bus, adjust **Attack ms** to retain the stick attack, then blend with **Wet %**.

![Bus Compressor showing threshold, ratio, attack, release and wet mix](../images/plugins/bus-compressor.png)

## Multiband Compressor

Splits the signal into three dynamic bands. Set **Low split Hz** and **High split Hz**, then adjust the low-band ratio when bass peaks need more control.

![Multiband Compressor showing crossovers and per-band compression controls](../images/plugins/multiband-compressor.png)

## Multiband Bus Compressor

Three-band bus compression with a wet blend. Lower the low-band threshold when kicks dominate a group, then use **Wet %** to bring the original transients back.

![Multiband Bus Compressor showing crossovers and low, mid and high dynamics](../images/plugins/multiband-bus-compressor.png)

## Limiter

Sets an upper limit for peaks. Put it at the end of a chain, set **Ceiling dB**, then raise **Input gain dB** while observing the output.

![Limiter showing ceiling, input gain and release](../images/plugins/limiter.png)

## Gate

Attenuates quiet passages between notes. Set **Open dB** for the wanted signal and lengthen **Release ms** to preserve syllable endings or drum tails.

![Gate showing opening and closing thresholds, attack and release](../images/plugins/gate.png)

## De-Esser

Controls sharp sibilants in a vocal. Tune **Detector Hz** to the sound that sticks out and set **Maximum cut dB** so consonants stay intelligible.

![De-Esser showing detector frequency, bandwidth and maximum cut](../images/plugins/de-esser.png)

## Unmask

Makes room for a second track using a sidechain. Insert it on a guitar, send the vocal to its key input, then set **Max cut (dB)** for the space you want the vocal to occupy.

![Unmask showing maximum cut, key threshold, attack and release](../images/plugins/unmask.png)

[Return to the plug-in guide](en.md)

## Visual Mic

**Public Alpha 4 prototype. This plug-in is not included in the public Alpha 3 installers.**

In the development build, place **Visual Mic** on a recorded voice or microphone input. Choose the microphone used to record it and the target you want to audition. The upper graphs show the approximate source and target reference curves and the correction EQ. The lower graphs show the three measured signals on the same dBFS scale.

Press **Audition input**, **Flatten**, or **Convert** to listen to the corresponding signal. Both processed spectra remain visible while you compare. The correction is bounded to approximately 8 dB per stage. The Flat spectrum retains the shape of the voice or instrument.

The library contains a unity reference, SM57, SM58 and U 87 Ai cardioid. For U 87 Ai, set each side's **Low cut** to match the recorded switch position or target sound. **Proximity** offers Reference, Near and Close bass contours for directional microphones. These are model settings without calibrated distances. The upper graphs show the actual bounded EQ. A source setting changes the correction, while a target setting changes the converted sound. The drawings are original and the chart links open the manufacturer references. [Shure SM57](https://www.shure.com/en-US/docs/guide/SM57) · [Shure SM58](https://www.shure.com/en-US/docs/guide/SM58) · [Neumann U 87 Ai](https://www.neumann.com/en/products/microphones/u-87-ai/)

![Visual Mic with three simultaneous spectra and a target microphone selected](../images/plugins/visual-mic.png)


## Visual Pickup

**Public Alpha 4 prototype. This plug-in is not included in the public Alpha 3 installers.**

Insert the effect on a clean DI, choose **Electric guitar** or **Electric bass**, then select the pickup that best describes the recorded signal and the target pickup. Start with **Audition input**, then compare **Flatten** and **Convert**. The top graphs show the EQ used in each stage and the lower graphs show the live spectra. The outlines and response curves represent pickup types rather than measurements of commercial models.

![Visual Pickup showing two pickup types and the three analysis stages](../images/plugins/visual-pickup.png)

For acoustic-style shaping, enable **Acoustic body IR** and choose **Load WAV IR**. Use a mono or stereo instrument body WAV up to 0.5 seconds and 1 MiB, with permission to use it. Choose **Convert** and adjust the IR blend. **Body EQ** and **Comp** independently shape the wet signal, and the live converted spectrum follows the result. The top chart in this mode shows the loaded IR before those controls. The VST3 state carries the loaded WAV. With an empty IR slot, the converted tap follows the corrected DI.

The match depends on body style and pickup type. IR processing shapes the recorded signal's resonances and cannot recapture the original instrument's radiation or playing response. Fishman's guide describes instrument-matched imaging, direct-signal blending, EQ and compression. [Aura Spectrum guide](https://www.fishman.com/wp-content/uploads/2025/06/Aura-Spectrum-User-Guide.pdf)

## Visual Noise Gate

**Public Alpha 4 prototype. The public Alpha 3 installers predate this plug-in.** Insert it on the line-input track for a guitar, bass, keyboard or other device. Keep the instrument volume and interface gain at their playing levels. Stop playing and choose **Learn idle noise (2 s)**. Review the measured noise level, then choose **Apply learned threshold** to enable the gate. If the input changed during measurement or was too low to measure, check the signal and learn again.

The graph shows the input detector and open threshold, with output and gain reduction in the header. Once the gate opens, audio passes at unity gain. Four milliseconds of lookahead help preserve the first attack. The VST3 reports this delay to the host. Lower **Open threshold** if a soft note fails to open the gate. Increase **Hold** or **Release** to retain decays, and reduce **Reduction** for a gentler transition. Electrical noise that overlaps a note remains audible while the gate is open. For monitoring, allow for the four milliseconds of plug-in latency.

![Visual Noise Gate showing input history, learned threshold and gain reduction](../images/plugins/visual-noise-gate.png)


## Visual Noise Cancel

**Public Alpha 4 prototype. The public Alpha 3 installers predate this plug-in.** Choose a mode for the source:

- **Line** learns electrical hum or hiss. Keep the device at its playing level, stop playing, and choose **Learn idle noise (2 s)**.
- **Mic** learns steady room noise such as an air conditioner. Keep the microphone position and gain set for recording, stay silent, and choose **Learn room noise (3 s)**. The Mic mask reduces attenuation in bands dominated by the voice.

Click **Apply profile**, then compare **Input** and **Cleaned**. **Removed** plays the difference. If it contains recognizable notes or consonants, lower **Maximum reduction**. Each mode retains its own profile. Mic mode attenuates noise in the microphone signal.

The display shows the input, measured profile and estimated cleaned spectrum. Frequency bands with a strong signal above the profile receive less attenuation. Noise overlapping a similarly quiet note can still affect that note. The analysis window adds about 43 ms at 48 kHz, so audition this during editing and mixing. The plug-in preserves the profile and control settings in its state. Relearn after a change in sample rate, gain or noise conditions.

For quiet intervals where reducing the whole signal is appropriate, use [Visual Noise Gate](#visual-noise-gate). A noise profile is useful for steady noise and can introduce artifacts when noise varies substantially or competes with the desired sound. [Audacity Noise Reduction reference](https://manual.audacityteam.org/man/noise_reduction.html)

![Visual Noise Cancel showing the input, noise profile and cleaned spectrum](../images/plugins/visual-noise-cancel.png)


## Visual Rider

**Public Alpha 4 prototype. The public Alpha 3 installers predate this plug-in.** Insert it on a vocal or bass track and set **Target level** while listening to the mix. Visual Rider estimates phrase level and moves a linked gain fader up or down. The upper display compares input, output and target level, and the moving fader at right shows the applied gain in dB.

**Max boost** and **Max cut** limit the range. **Response** controls how gradually the fader follows changes. Set **Ignore below** above the noise floor so quiet gaps do not get boosted. Toggle **Ride enabled** for comparison. The rider adds no lookahead and has no peak limiter. Leave some headroom if the track has loud transients.

![Visual Rider showing input, output, target and automatic gain](../images/plugins/visual-rider.png)
