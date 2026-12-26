#include "../PluginCcMap.h"
#include "../RackSurface.h"
#include "../StudioPluginEditor.h"
#include "SingingScore.h"
#include "VoiceBank.h"
#include "SdkSinger.h"
#include "../../core/VocalDelivery.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <bitset>
#include <cmath>

namespace {
using namespace ostfstudio::singing;
constexpr double maxVocalReleaseSeconds = .044;

// A band of turbulent air. Only an explicit OSTF breath marker starts it.
// Filter coefficients are prepared once; the audio loop uses fixed-size state.
struct BreathVoice {
    double phase = 1., increment = 0., gain = 0.;
    float low = 0, high = 0;
    bool inhale = true;
    std::uint32_t noise = 137;
    void start(double strength, bool inward, double step, double elapsed = 0.) {
        phase = elapsed;
        increment = step;
        gain = strength;
        inhale = inward;
        low = high = 0;
    }
    float sample(float lowCoefficient, float highCoefficient) {
        if (phase >= 1.) return 0;
        const double position = phase;
        phase += increment;
        noise = noise * 1664525u + 1013904223u;
        const float white = float(double(noise) / 2147483648. - 1.);
        high += highCoefficient * (white - high);
        low += lowCoefficient * (high - low);
        const double arch = 4. * position * (1. - position);
        const double contour = inhale ? (.5 + position) : (1.5 - position);
        return float(.18 * gain * arch * arch * contour * (high-low));
    }
};

class SyllableVoice {
  public:
    int channel = -1, key = -1, accentPhone = 0;
    const Phone& monitorPhone() const noexcept { return phone; }
    bool isReleasing() const noexcept { return released; }
    void start(int ch, int pitch, float velocity, Phone p, double sr, const VoiceBank* bank) {
        const bool connected = key >= 0 && channel == ch && envelope > .01;
        const auto targetHz = juce::MidiMessage::getMidiNoteInHertz(pitch);
        const int english = accentPhone & 63;
        const bool voicedJoin = english ? (english <= 15 || (english >= 26 && english <= 28))
                                        : (p.onset == vowelOnly || p.onset == moraN);
        // A tightly gated short phrase can have a few milliseconds between
        // adjacent vowels even though the singer is still in the same breath.
        const double joinGap = p.durationMs > 0 && p.durationMs <= 150 ? .012 : .003;
        const bool joinPitch = connected && waveReady && voicedJoin && (!p.strengthFor(scoop) || p.windowFor(scoop).startMs > 0)
            && key != pitch && (!released || releaseFrames <= sr * joinGap);
        const auto glideMs = p.durationMs > 0 ? std::min(22., p.durationMs * .25) : 22.;
        glideFrames = joinPitch ? std::max(1, juce::roundToInt(sr * glideMs * .001)) : 0;
        glideOctaves = joinPitch ? std::log2(nominalHz / targetHz) : 0.;
        hz = targetHz;
        if (!joinPitch) nominalHz = hz;
        if (!connected) { envelope = 0; recorded = nullptr; }
        channel = ch; key = pitch;
        targetGain = velocity;
        const auto gainMs = p.durationMs > 0 ? std::min(5., p.durationMs * .25) : 5.;
        gainFrames = connected && gain != targetGain ? std::max(1,juce::roundToInt(sr * .001 * gainMs)) : 0;
        if (gainFrames > 0) gainStep = (targetGain - gain) / gainFrames;
        else gain = targetGain;
        if (!connected) phase = 0;
        released = false; noteAge = 0; releaseFrames = 0;
        expressionOffset = p.elapsedAtSeekMs * .001;
        articulate(p, sr, bank, connected);
        if (!connected) for (auto& res : resonators) res.y1 = res.y2 = 0;
    }
    void articulate(Phone p, double sr, const VoiceBank* bank, bool legato) {
        constexpr float freq[5][3] = {
            {760, 1200, 2600}, {290, 2250, 3100}, {330, 1250, 2350}, {490, 1880, 2650}, {490, 900, 2450}};
        constexpr float bandwidth[3] = {90, 120, 175};
        englishSound = p.english ? &VoiceBank::english()[size_t(p.english & 63)] : nullptr;
        const int arpabet = accentPhone & 63;
        voicedEnglishStop = bank && (arpabet == 16 || arpabet == 18 || arpabet == 21);
        // CH, F, HH, K, P, S, SH, T and TH have no sung fundamental.
        unvoicedEnglishConsonant = bank && (arpabet==17 || arpabet==20 || arpabet==22 || arpabet==24
            || arpabet==29 || arpabet==31 || arpabet==32 || arpabet==33 || arpabet==34);
        morphFromPrevious = waveReady && legato;
        waveReady = false;
        joinedRecording = false;
        phone = p;
        age = 0;
        recorded = !englishSound && bank ? bank->find(p) : nullptr;
        vowelSample = false;
        if (!englishSound && bank && !recorded && p.onset != closure && p.onset != moraN) {
            recorded = bank->find({p.vowel, vowelOnly});
            vowelSample = recorded != nullptr;
        }
        nasalBody = nullptr;
        nasalAttack = nullptr;
        // A connected ん continues the breath. Replaying the isolated recording's
        // unvoiced lead-in would interrupt a short note before it reaches its pitch.
        if (legato && !arpabet && p.onset == moraN && recorded && recorded->pitchMarks.size() >= 3)
            nasalBody = recorded;
        if (bank && arpabet >= 26 && arpabet <= 28) {
            // A CV contains both the nasal closure and an open vowel. Keep
            // the distinctive /m/ or /n/ attack, then sustain the bank's /N/.
            if (arpabet != 28 && recorded && !vowelSample
                && recorded->consonantFrames - recorded->voicedStart >= 2 * recorded->period)
                nasalAttack = recorded;
            nasalBody = bank->find({2, moraN});
            if (!nasalBody && !nasalAttack) {
                // A bank with only open vowels can still model a closed nasal.
                recorded = nullptr;
                vowelSample = false;
                p.onset = phone.onset = moraN;
                p.vowel = phone.vowel = 2;
            }
        }
        // A connected vowel enters after the initial breath of the recording.
        position = legato && recorded && p.onset == vowelOnly && p.durationMs > 0
            ? std::min(.014 * recorded->rate, .5 * recorded->consonantFrames) : 0.;
        attackSeconds = 0.;
        if (recorded) {
            attackStep = recorded->rate / sr;
            const double frames = p.onset == vowelOnly || vowelSample ? 0. : recorded->voicedStart;
            if (frames > 0 && p.durationMs > 0) {
                const double samples = sr * .001 * p.durationMs;
                if (arpabet > 15) {
                    attackStep = std::clamp(frames / samples, .55 * attackStep, 1.75 * attackStep);
                } else if (arpabet == 0 && recorded->pitchMarks.size() >= 3) {
                    // A short mora needs time for its sung vowel. Consume leading
                    // silence first, then shorten only the remaining consonant.
                    const double budget = .5 * samples;
                    position = std::clamp(frames - budget * attackStep, 0., double(recorded->attackFirst));
                    if (legato && p.durationMs <= 150) position = std::min(frames, double(recorded->attackFirst));
                    attackStep = std::max(attackStep, (frames - position) / budget);
                }
            }
            attackSeconds = std::max(0., frames - position) / (sr * attackStep);
        }
        const int onset = p.onset;
        nasal = onset == m || onset == n || onset == moraN;
        stop = onset == velar || onset == g || onset == t || onset == d || onset == pStop || onset == b;
        fricative = onset == sibilant || onset == sh || onset == z || onset == j || onset == ch || onset == ts
            || onset == h || onset == f || onset == v;
        voiced = onset == g || onset == d || onset == b || onset == z || onset == j || onset == v;
        double first = freq[p.vowel][0], second = freq[p.vowel][1];
        if (p.glide == 1 || onset == y || onset == sh || onset == j || onset == ch) { first = 305; second = 2200; }
        else if (p.glide == 2 || onset == w || onset == b || onset == pStop || onset == m) { first = 280; second = 800; }
        else if (nasal || onset == r || onset == t || onset == d) { first = 280; second = 1570; }
        else if (onset == velar || onset == g) { first = 380; second = 1800; }
        const double initial[3] = {first, second, freq[p.vowel][2]};
        transition = 1 - std::exp(-1 / (.017 * sr));
        for (int i = 0; i < 3; ++i) {
            const double pole = std::exp(-juce::MathConstants<double>::pi * bandwidth[i] / sr);
            auto coefficient = [&](double f) { return 2 * pole * std::cos(juce::MathConstants<double>::twoPi * std::min(.44 * sr, f) / sr); };
            auto& res = resonators[i];
            res.a = coefficient(initial[i]); res.target = coefficient(freq[p.vowel][i]);
            res.b = -pole * pole; res.drive = (1 - pole) * (i == 0 ? 1.0 : .65);
        }
    }
    void stopNote() {
        if (!released) releaseLevel = envelope;
        released = true;
    }
    bool endingOn(int ch) const { return channel == ch && released && envelope > 0; }
    bool soundingOn(int ch) const { return channel == ch && envelope > 0; }
    int retimeCurrentPhone(double remainingMs, double sr) {
        const auto duration = 1000.*age/sr + std::max(0.,remainingMs);
        phone.durationMs = juce::roundToInt(std::clamp(duration,1.,16383.));
        return phone.durationMs;
    }
    float sample(double sr, double bendRatio, float expression, float deliveryDepth, const juce::dsp::FFT& fft) {
        if (released) {
            if (releaseFrames == 0) {
                // Let an established voiced syllable decay into the gap. A short
                // note or an unvoiced ending keeps the original release time.
                const bool voicedTail = waveReady && phone.onset != closure && !unvoicedEnglishConsonant && !voicedEnglishStop;
                const auto seconds = voicedTail ? std::clamp(.12 * noteAge / sr, 1./36., maxVocalReleaseSeconds) : 1./36.;
                releaseLength = std::max(1,juce::roundToInt(sr * seconds));
            }
            const double t = std::min(1., double(++releaseFrames) / releaseLength);
            envelope = releaseLevel * (1. - t*t*(3. - 2.*t));
        } else {
            envelope = std::min(1., envelope + 110. / sr);
        }
        if (released && envelope == 0) { key = channel = -1; return 0; }
        const double time = age++ / sr, held = noteAge++ / sr;
        if (phone.onset == closure) return 0;
        const auto strength = [&](Delivery kind) { return deliveryDepth * phone.strengthFor(kind) / 127.0; };
        const double noteTime = held + expressionOffset;
        const double noteMs = noteTime * 1000.;
        double cents = 0;
        if (phone.strengthFor(vibrato)) {
            double gate = 1.;
            if (phone.vibratoEndMs > 0) {
                const double ms = (held + expressionOffset) * 1000.;
                // Ease into and out of a partial gesture without retriggering the vowel.
                const double edge = std::min(ms - phone.vibratoStartMs, phone.vibratoEndMs - ms);
                const double t = std::clamp(edge / 20., 0., 1.);
                gate = t*t*(3.-2.*t);
            }
            cents = vibratoCents(held + expressionOffset, strength(vibrato) * gate);
        }
        if (phone.strengthFor(scoop)) {
            const auto& w = phone.windowFor(scoop);
            cents += w.endMs ? w.gate(noteMs)*scoopCents(std::max(0.,noteTime-w.startMs*.001),strength(scoop))
                             : scoopCents(noteTime,strength(scoop));
        }
        if (phone.strengthFor(fall)) {
            const auto& w = phone.windowFor(fall);
            cents += w.endMs ? w.gate(noteMs)*fallCents(noteTime-w.startMs*.001,(w.endMs-w.startMs)*.001,strength(fall))
                             : fallCents(time,phone.durationMs*.001,strength(fall));
        }
        const double sustain = std::clamp((held - .15) / .28, 0., 1.);
        nominalHz = hz;
        if (noteAge <= static_cast<uint64_t>(glideFrames)) {
            const double t = double(noteAge - 1) / glideFrames;
            nominalHz *= std::exp2(glideOctaves * (1. - t*t*(3. - 2.*t)));
        }
        const auto pitch = nominalHz * bendRatio * (cents == 0 ? 1 : std::exp2(cents / 1200));
        // Gently accent the nucleus of a stressed English syllable. Follow
        // the scored vowel length so a short word retains its consonants.
        double accent = 1.;
        if (accentPhone && (accentPhone & 63) <= 15) {
            const double progress = time / std::max(.08, phone.durationMs ? .001*phone.durationMs : .26);
            const double rise = std::min(1., progress/.24);
            accent = (accentPhone & 64) ? 1. + .12*rise*std::exp(-2.6*progress) : .94;
        }
        if (phone.strengthFor(attackAccent)) {
            const auto& w = phone.windowFor(attackAccent);
            const double localTime = std::max(0.,noteTime-w.startMs*.001);
            accent *= 1. + .38 * strength(attackAccent) * std::exp(-localTime / .075) * (w.endMs ? w.gate(noteMs) : 1.);
        }
        double arc = 1.;
        if (phone.durationMs >= 120) {
            const double u = std::clamp(time * 1000. / phone.durationMs,0.,1.);
            // A longer vowel blooms after the attack and eases into the next syllable.
            arc += .065*std::sin(juce::MathConstants<double>::pi*u) - .12*u*u*u;
        }
        if (gainFrames > 0) {
            --gainFrames;
            gain = gainFrames ? gain + gainStep : targetGain;
        }
        const auto level = gain * envelope * expression * accent * arc * (1. - sustain * (.035 + .025 * std::sin(6.3 * held)));
        if (englishSound) {
            const auto& sound = *englishSound;
            const auto length = double(sound.frames.size() - 2);
            float tone;
            if ((phone.english & 63) <= 15) {
                // Stretch the middle of the vowel and leave time for the off-glide.
                const double fraction = phone.durationMs ? std::clamp(time * 1000 / phone.durationMs, 0., 1.)
                                                        : std::min(.85, time / .24);
                const auto centre = length * (.10 + .76 * fraction * fraction * (3. - 2. * fraction));
                tone = voicedSample(sound, centre, pitch, sr, fft);
            } else if ((phone.english & 63) >= 25 && (phone.english & 63) <= 28 && !sound.pitchMarks.empty()) {
                // Carry the sung pitch through L, M, N and NG into the vowel.
                const double fraction = std::min(1., time / std::max(.025, phone.durationMs * .001));
                tone = voicedSample(sound, length * (.13 + .70 * fraction), pitch, sr, fft);
            } else {
                const double seconds = phone.durationMs ? phone.durationMs / 1000. : .055;
                const double pos = time * length / seconds;
                tone = pos < length ? sound.sampleAt(pos) : 0.f;
            }
            return float(level * tone);
        }
        if (nasalBody || nasalAttack) {
            const double duration = phone.durationMs > 0 ? phone.durationMs * .001 : .195;
            const double prefix = std::min(.026, duration * .35);
            if (nasalAttack && (time < prefix || !nasalBody)) {
                const double at = std::min(nasalAttack->voicedStart + time * nasalAttack->rate,
                                           nasalAttack->consonantFrames - nasalAttack->period);
                return float(level * voicedSample(*nasalAttack, at, pitch, sr, fft));
            }
            const double at = nasalBody->sungPosition(time, duration, false);
            return float(level * voicedSample(*nasalBody, at, pitch, sr, fft));
        }
        // Use only the unvoiced portion of a CV for the /s/ in "lights".
        if (unvoicedEnglishConsonant)
            return float(level * unvoicedAttack(time,sr));
        if (voicedEnglishStop)
            return float(level * stopClosure(time,pitch,sr));
        float recording = 0;
        if (recorded) {
            const double onset = attackSeconds;
            if (recorded->pitchMarks.size() < 3) {
                recording = recorded->read(position,time < onset ? attackStep : pitch*recorded->period/sr);
                lastAttack = recording;
            } else if (time < onset) {
                recording = recorded->cycleSample(position,attackStep);
                position += attackStep;
                lastAttack = recording;
            } else {
                // Pitch analysis found a contiguous voiced region here. Marks in the
                // breath or release can jump between harmonics on consecutive cycles.
                const double elapsed = time - onset;
                const double duration = phone.durationMs > 0 ? std::max(.020, phone.durationMs * .001 - onset) : 0.;
                const double at = recorded->sungPosition(elapsed, duration, phone.onset != vowelOnly && !vowelSample);
                const auto sustained = voicedSample(*recorded, at, pitch, sr, fft);
                // Join the unvoiced attack once. Mixing the raw pitched vowel and
                // its retuned copy produces beating whenever their phases diverge.
                if (!joinedRecording) { joinDelta = onset > 0 ? lastAttack-sustained : 0.f; joinedRecording = true; }
                const auto smooth = std::clamp(1.-elapsed/.003,0.,1.);
                recording = sustained + joinDelta*float(smooth*smooth);
            }
        }
        if (recorded && !vowelSample) return float(level * recording);
        if (vowelSample) {
            // Only the recording supplies voiced energy. Model an unavailable consonant
            // with a short obstruction or noise burst ahead of the recorded vowel.
            noise = noise * 1664525u + 1013904223u;
            const double white = double(noise) / 2147483648.0 - 1.0;
            const double hiss = white - previousNoise;
            previousNoise = white;
            const double attack = fricative ? .055 : stop ? .032 : .025;
            const double opening = std::clamp(time/attack,0.,1.);
            const double noiseGain = fricative ? .10*(1.-opening) :
                stop && time>=.009 ? .08*std::exp(-150.*(time-.009)) : 0.;
            return float(level * (recording * opening + hiss * noiseGain));
        }
        const double step = std::min(.45, pitch / sr);
        phase += step; phase -= std::floor(phase);
        // A band-limited glottal edge excites the higher formants as well as the fundamental.
        double edge = 2 * phase - 1;
        if (phase < step) { const double t = phase/step; edge -= 2*t-t*t-1; }
        else if (phase > 1-step) { const double t = (phase-1)/step; edge -= t*t+2*t+1; }
        const double pulse = .82*edge + .18*std::sin(phase*juce::MathConstants<double>::twoPi);
        noise = noise * 1664525u + 1013904223u;
        const double white = double(noise) / 2147483648.0 - 1.0;
        const double hiss = white - previousNoise;
        previousNoise = white;
        const auto onset = phone.onset;
        const double attack = fricative ? .075 : stop ? .042 : nasal ? .065 : .035;
        const double opened = std::min(1.0, time / attack);
        double source = pulse + white * .012, unfiltered = 0;
        if (fricative || stop) {
            const double burst = stop ? (time < .014 ? 0 : std::exp(-95 * (time - .014))) : 1 - opened;
            source = pulse * (opened + (voiced ? .40 : 0) * (1 - opened)) + white * burst * .38;
            unfiltered = (onset == h || onset == f ? white * .10 : hiss * (onset == sh || onset == j ? .13 : .19)) * burst;
        }
        if (nasal) {
            const double nasalMix = onset == moraN ? 1 : 1 - opened;
            source *= 1 - .88 * nasalMix;
            unfiltered += nasalMix * .46 * std::sin(juce::MathConstants<double>::twoPi * phase);
        }
        if (onset == r && time > .009 && time < .022) source *= .10;
        double out = 0;
        for (auto& res : resonators) {
            res.a += (res.target - res.a) * transition;
            const double value = res.drive * source + res.a * res.y1 + res.b * res.y2;
            res.y2 = res.y1; res.y1 = value; out += value;
        }
        double tone = .45 * std::tanh(out) + unfiltered;
        return float(level * tone);
    }
  private:
    struct Resonator { double a{}, target{}, b{}, drive{}, y1{}, y2{}; };
    std::array<Resonator, 3> resonators{};
    const RecordedMora* recorded = nullptr;
    const RecordedMora* englishSound = nullptr;
    const RecordedMora* nasalAttack = nullptr;
    const RecordedMora* nasalBody = nullptr;
    bool unvoicedEnglishConsonant = false;
    bool voicedEnglishStop = false;
    float stopClosure(double time, double pitch, double sr) {
        const double duration = phone.durationMs ? phone.durationMs * .001 : .065;
        if (time >= duration) return 0;
        const double burst = std::min(.009, duration * .25);
        const double release = duration - burst;
        if (time < release) {
            // A closed mouth carries low-frequency voicing, without an open vowel.
            const double level = std::min({1., time/.003, (release-time)/.003});
            const double tone = std::sin(juce::MathConstants<double>::twoPi * phase);
            phase += std::min(.45, pitch/sr);
            phase -= std::floor(phase);
            return float(.16 * level * tone);
        }
        const double fraction = (time-release)/burst;
        const double level = std::min({1., (time-release)/.001, (duration-time)/.002});
        if (recorded && !vowelSample && recorded->voicedStart > recorded->attackFirst + 2) {
            const double frames = std::min(burst * recorded->rate, double(recorded->voicedStart-recorded->attackFirst-1));
            return float(.65 * level) * recorded->sampleAt(recorded->voicedStart-1-frames*(1.-fraction));
        }
        noise = noise*1664525u+1013904223u;
        return float(.05 * level * (1.-fraction) * (double(noise)/2147483648.-1.));
    }
    float unvoicedAttack(double time,double sr) {
        const double allotted = phone.durationMs>0 ? .001*phone.durationMs : .065;
        if (recorded && !vowelSample && recorded->voicedStart-recorded->attackFirst >= .003*recorded->rate) {
            const int frames=recorded->voicedStart-recorded->attackFirst;
            const double natural=frames/recorded->rate;
            const double duration=stop ? std::min(allotted,natural) : allotted;
            // A stop closes first and then releases into the vowel. Keep the
            // recorded burst at its natural rate when the score allows space.
            const double elapsed=time-(stop && phone.durationMs>0 ? allotted-duration : 0.);
            if (elapsed<0 || elapsed>=duration) return 0;
            const double step=frames/(duration*sr);
            const double taper=std::clamp((duration-elapsed)/.003,0.,1.);
            return float(taper)*recorded->cycleSample(recorded->attackFirst+elapsed*frames/duration,step);
        }
        // A vowel-only custom bank has no recorded hiss or release burst.
        const double duration=stop && phone.durationMs>0 ? std::min(allotted,.015) : allotted;
        time-=allotted-duration;
        if (time<0 || time>=duration) return 0;
        noise=noise*1664525u+1013904223u;
        const double white=double(noise)/2147483648.0-1.;
        const double hiss=white-previousNoise;
        previousNoise=white;
        const double env=std::min(1.,time/.002)*std::clamp((duration-time)/.004,0.,1.);
        return float(.085*hiss*env*(stop ? std::exp(-time/.012) : 1.));
    }
    bool waveReady = false, morphFromPrevious = false, joinedRecording = false;
    double attackSeconds = 0., attackStep = 1.;
    float lastAttack = 0.f, joinDelta = 0.f;
    RecordedMora::Wave previousWave{}, nextWave{};
    int frameAge = 0, frameLength = 1;
    int pulseOffset = 0;
    float voicedSample(const RecordedMora& source, double at, double pitch, double sr, const juce::dsp::FFT& fft) {
        const int hop = std::max(1, juce::roundToInt(sr * .005));
        if (!waveReady || frameAge >= frameLength) {
            const bool connected = !waveReady && morphFromPrevious && age < sr * .010;
            if (connected) {
                // Morph the timbre of adjacent voiced phones on the same pitch clock.
                const float blend = std::min(1.f,float(frameAge) / frameLength);
                for (size_t i = 0; i < previousWave.size(); ++i)
                    previousWave[i] = std::lerp(previousWave[i], nextWave[i], blend);
            } else if (waveReady) previousWave = nextWave;
            source.renderCycle(nextWave, fft, at, pitch, sr);
            if (!waveReady) pulseOffset = connected ? RecordedMora::matchingPhaseOffset(previousWave,nextWave) : 0;
            if (pulseOffset) {
                std::rotate(nextWave.begin(),nextWave.begin()+pulseOffset,nextWave.end()-1);
                nextWave.back() = nextWave.front();
            }
            if (!waveReady && !connected) previousWave = nextWave;
            waveReady = true;
            morphFromPrevious = false;
            frameLength = connected ? 2 * hop : hop;
            frameAge = 0;
        }
        const double position = phase * RecordedMora::waveSize;
        const int i = int(position);
        auto read = [&](const RecordedMora::Wave& wave) { return std::lerp(wave[i], wave[i+1], float(position-i)); };
        const float out = std::lerp(read(previousWave), read(nextWave), float(frameAge++) / frameLength);
        phase += std::min(.45, pitch / sr);
        phase -= std::floor(phase);
        return out;
    }
    Phone phone;
    int gainFrames = 0;
    double targetGain{}, gainStep{};
    double hz{}, phase{}, gain{}, envelope{}, position{}, transition{}, previousNoise{};
    double nominalHz{}, glideOctaves{};
    int glideFrames{}, releaseFrames{}, releaseLength{1};
    double releaseLevel{};
    unsigned noise = 1397;
    uint64_t age = 0, noteAge = 0;
    double expressionOffset = 0.;
    bool released = false, nasal = false, stop = false, voiced = false, fricative = false, vowelSample = false;
};
// Connect the waveform at phone boundaries without rendering a second pitched source.
class Voice : public SyllableVoice {
  public:
    void start(int ch, int pitch, float velocity, Phone p, double sr, const VoiceBank* bank) {
        preparePhones(p, bank);
        beginTransition(ch, segments[0], sr);
        accentPhone = p.english;
        SyllableVoice::start(ch, pitch, velocity, segments[0], sr, bank);
    }
    void articulate(Phone p, double sr, const VoiceBank* bank) {
        preparePhones(p, bank);
        beginTransition(channel, segments[0], sr);
        accentPhone = p.english;
        SyllableVoice::articulate(segments[0], sr, bank, true);
    }
    void stopNote() { count = 0; SyllableVoice::stopNote(); }
    void followTempo(double remainingMs, double ratio, double sr) {
        if (count == 0) return;
        for (int i = stage+1; i < count; ++i) {
            auto& duration = segments[i].durationMs;
            duration = juce::roundToInt(std::clamp(duration*ratio,1.,16383.));
            remainingMs -= duration;
        }
        segments[stage].durationMs = retimeCurrentPhone(remainingMs,sr);
    }
    float sample(double sr, double bend, float expression, float deliveryDepth, const juce::dsp::FFT& fft) {
        if (stage+1 < count && ++stageFrames >= segments[stage].durationMs * .001 * sr) {
            const auto next = segments[++stage];
            beginTransition(channel,next,sr);
            SyllableVoice::articulate(next,sr,sourceBank,true);
            stageFrames = 0;
        }
        const float current = SyllableVoice::sample(sr, bend, expression, deliveryDepth, fft);
        if (remaining == length) spliceOffset = lastOutput - current;
        const float t = float(remaining) / length;
        if (remaining > 0) --remaining;
        lastOutput = current + spliceOffset * (t * t * (3.f - 2.f * t));
        return lastOutput;
    }
  private:
    float lastOutput = 0.f, spliceOffset = 0.f;
    std::array<Phone,3> segments{};
    const VoiceBank* sourceBank = nullptr;
    int stage = 0, count = 0, stageFrames = 0;

    // A selected Japanese CV bank supplies every English vowel and consonant.
    // With KAL selected, a Japanese mora uses that singer's onset, glide and vowel.
    // Only split internal articulation time; the score note and MIDI pitch stay intact.
    void preparePhones(Phone p, const VoiceBank* bank) {
        sourceBank = bank;
        count = 1; stage = stageFrames = 0;
        segments[0] = p;
        const int en = p.english & 63;
        const int ms = p.durationMs > 0 ? p.durationMs : 195;
        if (bank && en) {
            // ARPAbet order in the bundled pronunciation dictionary.
            auto& first = segments[0];
            first.english = 0;
            first.vowel = en <= 15 ? japaneseVowelForEnglish(en) : p.vowel;
            first.onset = en <= 15 ? vowelOnly : japaneseOnsetForEnglish(en);
            const int offglide = en == 5 || en == 12 ? 2 : (en == 6 || en == 9 || en == 13 ? 1 : -1);
            if (offglide >= 0 && ms >= 24) {
                segments[1] = first;
                first.durationMs = ms * 2 / 3;
                segments[1].vowel = offglide;
                segments[1].durationMs = ms - first.durationMs;
                count = 2;
            }
        } else if (!bank && !en && p.onset != closure) {
            constexpr int vowels[] = {1,11,15,7,4};
            constexpr int onsets[] = {0,31,24,28,21,38,33,18,27,22,16,29,26,30,37,36,32,23,17,33,20,35,0,0};
            count = 0;
            auto add = [&](int phone, int duration) {
                auto& part = segments[count++];
                part = p; part.english = phone;
                part.durationMs = std::max(1,duration);
            };
            if (p.onset == moraN) { add(28,ms); return; }
            int left = ms;
            if (onsets[p.onset]) {
                const bool hiss = p.onset == sh || p.onset == sibilant || p.onset == f || p.onset == h;
                const int attack = std::min(hiss ? 65 : 42,std::max(1,ms/4));
                add(onsets[p.onset],attack); left -= attack;
            }
            if (p.glide && !(p.onset == w && p.glide == 2) && left >= 12) {
                const int glide = std::min(32,left/3);
                add(p.glide == 1 ? 37 : 36,glide); left -= glide;
            }
            add(vowels[p.vowel],left);
        }
    }
    int remaining = 0, length = 1;
    void beginTransition(int ch, Phone incoming, double sr) {
        remaining = 0;
        if (key < 0 || channel != ch) return;
        const int en = incoming.english & 63;
        const bool vowel = en ? en <= 15 : incoming.onset == vowelOnly;
        const bool sonorant = en ? en >= 25 && en <= 28 :
            incoming.onset == m || incoming.onset == n || incoming.onset == r || incoming.onset == moraN;
        // One short splice removes sample discontinuities without carrying a second sung pitch.
        double seconds = vowel ? .006 : sonorant ? .005 : .003;
        if (incoming.durationMs > 0) seconds = std::min(seconds,incoming.durationMs * .00035);
        length = remaining = std::max(1, int(seconds * sr));
    }
};
struct MonitorEvent {
    LyricLabel text{};
    Phone phone{};
    int key = -1, channel = -1;
    bool breath = false, inhale = false;

    bool matches(const MonitorEvent& other) const {
        return text == other.text && key == other.key && channel == other.channel
            && breath == other.breath && inhale == other.inhale
            && phone.english == other.phone.english && phone.onset == other.phone.onset
            && phone.vowel == other.phone.vowel && phone.glide == other.phone.glide;
    }
};

struct MonitorState {
    MonitorEvent active;
    std::array<MonitorEvent, 5> recent{};
    size_t count = 0, next = 0;
    float expression = 1.f, depth = 1.f;
    double pitchBend = 0.;
    bool release = false;
};

juce::String phoneLabel(const Phone& p) {
    if (const auto code = size_t(p.english & 63); code > 0) {
        constexpr std::array labels{"", "AA","AE","AH","AO","AW","AY","EH","ER","EY","IH","IY","OW","OY","UH","UW",
            "B","CH","D","DH","F","G","HH","JH","K","L","M","N","NG","P","R","S","SH","T","TH","V","W","Y","Z","ZH"};
        return code < labels.size() ? juce::String(labels[code]) : juce::String(code);
    }
    constexpr std::array onsets{"", "s", "k", "n", "g", "z", "t", "d", "n", "h", "b", "p", "m", "r", "y", "w",
                                 "sh", "j", "ch", "ts", "f", "v", "", ""};
    if (p.onset == moraN) return juce::String::fromUTF8("\xe3\x82\x93") + " / N";
    if (p.onset == closure) return juce::String::fromUTF8("\xe3\x81\xa3") + " / closure";
    if (p.onset == lengthMark) return "Long vowel";
    const auto vowel = juce::jlimit(0, 4, p.vowel);
    const auto glide = p.glide == 1 ? "y" : p.glide == 2 && p.onset != w ? "w" : "";
    return juce::String(onsets[size_t(juce::jlimit(0, int(onsets.size()) - 1, p.onset))])
        + glide + juce::String("aiueo").substring(vowel, vowel + 1);
}

juce::String readableLyric(const LyricLabel& label) {
    return juce::CharPointer_UTF8::isValidString(label.data(), int(label.size()))
        ? juce::String::fromUTF8(label.data()) : juce::String{};
}

class Singer;
class Editor final : public ostfstudio::StudioPluginEditor, private juce::ChangeListener, private juce::Timer {
  public:
    explicit Editor(Singer&);
    ~Editor() override;
    void resized() override;
    void paint(juce::Graphics&) override;

  private:
    Singer& singer;
    ostfstudio::PluginCcButton ccButton;
    juce::TextButton open{"Load OSTF..."};
    juce::TextButton importVoice{"Load voice folder..."};
    juce::ComboBox voicePicker;
    juce::ComboBox parts;
    juce::Label status, voiceStatus, lyric, phone, eventStatus;
    juce::Rectangle<float> currentPanel, expressionPanel, historyPanel;
    MonitorState monitor;
    juce::Label depthLabel;
    juce::Slider depthSlider;
    std::unique_ptr<juce::SliderParameterAttachment> depthAttachment;
    juce::ImageComponent portrait;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TextButton sdkOpen{"SDK render..."}, sdkPaste{"Paste score"}, sdkReturn{"Return to MIDI"};
    std::unique_ptr<SdkJob> job;
    std::shared_ptr<const SdkTake> displayedTake;
    std::array<float, 384> peaks{};
    juce::Label engine;
    void offerScore(std::shared_ptr<juce::MemoryBlock>);
    void pollSdkJob();
    void refresh();
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
};
class Singer final : public juce::AudioProcessor, public juce::ChangeBroadcaster {
public:
    ostfstudio::PluginCcMap ccMap{*this};
    const bool studioHost = juce::File::getSpecialLocation(juce::File::hostApplicationPath)
        .getFileNameWithoutExtension().equalsIgnoreCase("OSTF Studio");
    Singer() : AudioProcessor(BusesProperties().withOutput("Voice", juce::AudioChannelSet::stereo(), true)) {
        addParameter(pitchDepth=new juce::AudioParameterFloat({"pitchExpressionDepth",1},
            "Vocal expression depth",juce::NormalisableRange<float>(0.f,100.f,1.f),100.f,
            juce::AudioParameterFloatAttributes{}.withLabel("%")));
        (void) VoiceBank::english();
    }
    juce::AudioParameterFloat* pitchDepth{};
    const juce::String getName() const override { return "OSTF Formant Singer"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return maxVocalReleaseSeconds; }
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() ||
               l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Formant voice"; }
    void changeProgramName(int, const juce::String&) override {}
    MonitorState readMonitor() const {
        const juce::SpinLock::ScopedLockType guard(monitorLock);
        return monitor;
    }

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return new Editor(*this); }
    void prepareToPlay(double r, int) override {
        rate = r;
        breathLow = float(1.-std::exp(-juce::MathConstants<double>::twoPi * 850./rate));
        breathHigh = float(1.-std::exp(-juce::MathConstants<double>::twoPi * 5200./rate));
        depthRamp.reset(rate,.015);
        reset();
    }
    void releaseResources() override {}
    void reset() override {
        voices = {};
        breaths = {};
        breathCursor = activeBreath = -1;
        articulation = {};
        for (auto& channel : noteLabels) channel.fill({});
        sequenceLabel = {};
        focusVoice = 0;
        publishMonitor(false);
        bend.fill(1.0);
        for (auto& gain : expression) {
            gain.reset(rate, .004);
            gain.setCurrentAndTargetValue(1.f);
        }
        depthRamp.setCurrentAndTargetValue(pitchDepth->get()*.01f);
        lastPart = -1;
        lastIndex = -1;
        expected = -1;
        previousStep = 0;
    }
    bool load(const juce::String& source, int index) {
        ostfstudio::TempoMap nextClock;
        auto next = readParts(juce::JSON::parse(source), &nextClock);
        if (next.empty())
            return false;
        juce::String nextText = source;
        const juce::SpinLock::ScopedLockType guard(lock);
        parts.swap(next);
        std::swap(scoreClock, nextClock);
        text.swapWith(nextText);
        selected = juce::jlimit(-1, int(parts.size()) - 1, index);
        ++generation;
        return true;
    }
    void select(int index) {
        const juce::SpinLock::ScopedLockType guard(lock);
        selected = juce::jlimit(-1, int(parts.size()) - 1, index);
        ++generation;
    }
    juce::StringArray trackNames(int& index) const {
        const juce::SpinLock::ScopedLockType guard(lock);
        juce::StringArray names;
        for (const auto& part : parts)
            names.add(part.name);
        index = selected;
        return names;
    }
    bool setVoice(const juce::File& directory, juce::String& error, bool recalling = false, int builtinChoice = 0) {
        auto next = directory == juce::File{} ? nullptr : VoiceBank::load(directory, error);
        if (!next && directory != juce::File{} && !recalling) return false;
        {
            const juce::SpinLock::ScopedLockType guard(lock);
            bank.swap(next);
            builtin = builtinChoice == 1 ? 1 : 0;
            requestedVoice = directory;
            ++generation;
        }
        if (!recalling) updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
        return true;
    }
    juce::String voiceName() const {
        const juce::SpinLock::ScopedLockType guard(lock);
        if (bank) return bank->name + "  /  " + juce::String(int(bank->sounds.size())) + " recorded morae";
        if (requestedVoice != juce::File{}) return "Voice folder unavailable: " + requestedVoice.getFileName() + "  /  using built-in voice";
        return builtin == 1 ? "KAL16 / CMU" : "Mei / MMDAgent";
    }
    int voiceChoice() const {
        const juce::SpinLock::ScopedLockType guard(lock);
        return requestedVoice != juce::File{} ? 3 : builtin + 1;
    }
    juce::File voicePortrait() const {
        const juce::SpinLock::ScopedLockType guard(lock);
        return bank ? bank->portrait : juce::File{};
    }
    int revision() const {
        const juce::SpinLock::ScopedLockType guard(lock);
        return generation;
    }
    std::shared_ptr<const SdkTake> sdkSnapshot() const {
        const juce::SpinLock::ScopedLockType guard(lock);
        return sdk;
    }
    bool replaceSdk(std::shared_ptr<const SdkTake> next, int revision, bool notify=true) {
        {
            const juce::SpinLock::ScopedLockType guard(lock);
            if (revision!=generation) return false;
            sdk.swap(next);
            ++generation;
        }
        if (notify) updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
        sendChangeMessage();
        return true;
    }
    void getStateInformation(juce::MemoryBlock& b) override {
        std::shared_ptr<const SdkTake> take;
        juce::XmlElement xml("OSTFSinger");
        xml.setAttribute("pitchExpressionDepth",double(pitchDepth->get()));
        {
            const juce::SpinLock::ScopedLockType guard(lock);
            take=sdk;
            xml.setAttribute("part", selected);
            xml.setAttribute("builtinVoice", builtin == 1 ? "kal16" : "mei");
            if (requestedVoice != juce::File{}) xml.setAttribute("voiceFolder", requestedVoice.getFullPathName());
            xml.addTextElement(text);
        }
        if (take) {
            xml.setAttribute("sdkLabel",take->label);
            xml.setAttribute("sdkPcm1",take->state.toBase64Encoding());
        }
        ccMap.save(xml);
        copyXmlToBinary(xml, b);
    }
    void setStateInformation(const void* b, int n) override {
        if (n>=8 && b && !std::memcmp(b,"OSTFPCM1",8)) {
            if (auto take=SdkTake::decode(b,size_t(n),"OSTFPCM1"))
                replaceSdk(take,revision(),false);
            return;
        }
        if (auto xml = getXmlFromBinary(b, n); xml && xml->hasTagName("OSTFSinger")) {
            std::shared_ptr<const SdkTake> take;
            if (xml->hasAttribute("sdkPcm1")) {
                juce::MemoryBlock data;
                auto encoded=xml->getStringAttribute("sdkPcm1");
                const auto prefix=encoded.upToFirstOccurrenceOf(".",false,false);
                if (prefix.isEmpty() || prefix.length()>7 || !prefix.containsOnly("0123456789")
                    || prefix.getLargeIntValue()>juce::int64(SdkTake::limit) || encoded.length()>8000000
                    || !data.fromBase64Encoding(encoded) || data.toBase64Encoding()!=encoded) return;
                take=SdkTake::decode(data.getData(),data.getSize(),xml->getStringAttribute("sdkLabel","OSTFPCM1"));
                if (!take) return;
            }
            ccMap.restore(*xml);
            *pitchDepth=juce::jlimit(0.f,100.f,float(xml->getDoubleAttribute("pitchExpressionDepth",100.)));
            const auto path = xml->getStringAttribute("voiceFolder");
            juce::String error;
            setVoice(juce::File::isAbsolutePath(path) ? juce::File(path) : juce::File{}, error, true, xml->getStringAttribute("builtinVoice") == "kal16" ? 1 : 0);
            auto source = xml->getAllSubText();
            if (source.isNotEmpty() && !studioHost)
                load(source, xml->getIntAttribute("part", -1));
            else {
                const juce::SpinLock::ScopedLockType guard(lock);
                parts.clear();
                text.clear();
                selected = -1;
                ++generation;
            }
            replaceSdk(take,revision(),false);
        }
    }
    void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override {
        ccMap.process(midi);
        juce::ScopedNoDenormals quiet;
        b.clear();
        const juce::SpinLock::ScopedTryLockType guard(lock);
        if (!guard.isLocked()) {
            midi.clear();
            return;
        }
        if (seen != generation) {
            reset();
            seen = generation;
        }
        if (sdk) {
            sdk->play(b,rate,getPlayHead());
            midi.clear();
            return;
        }
        depthRamp.setTargetValue(pitchDepth->get()*.01f);
        const auto* sequence = selected >= 0 ? &parts[size_t(selected)].syllables : nullptr;
        double beat = 0, step = 0;
        if (sequence) {
            auto* head = getPlayHead();
            const auto pos = head ? head->getPosition() : juce::Optional<juce::AudioPlayHead::PositionInfo>{};
            if (!pos || !pos->getIsPlaying() || !pos->getPpqPosition() || !pos->getBpm()
                || !std::isfinite(*pos->getPpqPosition()) || !std::isfinite(*pos->getBpm()) || *pos->getBpm() <= 0.) {
                reset();
                midi.clear();
                return;
            }
            beat = *pos->getPpqPosition();
            step = *pos->getBpm() / (60.0 * rate);
            if (lastPart != selected || std::abs(beat - expected) > step * 2) {
                reset();
                lastPart = selected;
                auto it = std::upper_bound(sequence->begin(), sequence->end(), beat,
                                           [](double at, const auto& s) { return at < s.start; });
                cursor = static_cast<int>(it - sequence->begin()) - 1;
                const auto& part = parts[size_t(selected)];
                const double tick = beat * part.ppq;
                const auto next = std::upper_bound(part.breaths.begin(),part.breaths.end(),tick,
                    [](double at,const BreathEvent& event){return at < event.start;});
                breathCursor = int(next-part.breaths.begin())-1;
            } else if (previousStep > 0 && step != previousStep && lastIndex >= 0) {
                const auto& sounding = (*sequence)[size_t(lastIndex)];
                if (beat >= sounding.start && beat < sounding.end)
                    voices[0].followTempo((sounding.end-beat)*1000./(step*rate), previousStep/step, rate);
            }
            previousStep = step;
        }
        auto ev = midi.cbegin();
        const auto end = midi.cend();
        for (int i = 0; i < b.getNumSamples(); ++i) {
            if (sequence) {
                const auto& part = parts[size_t(selected)];
                const double tick = beat * part.ppq;
                while (breathCursor+1 < int(part.breaths.size()) && part.breaths[size_t(breathCursor+1)].start <= tick)
                    ++breathCursor;
                if (breathCursor >= 0) {
                    const auto& event = part.breaths[size_t(breathCursor)];
                    if (tick < event.end) {
                        // Follow the host clock, including a seek into a breath or a tempo change.
                        const double progress = (tick-event.start) / (event.end-event.start);
                        if (activeBreath != breathCursor) {
                            breaths[0].start(event.intensity,event.inhale,0.,progress);
                            activeBreath = breathCursor;
                        } else breaths[0].phase = progress;
                    } else breaths[0].phase = 1.;
                }
                while (cursor + 1 < int(sequence->size()) && (*sequence)[size_t(cursor + 1)].start <= beat)
                    ++cursor;
                const int active = cursor >= 0 && beat < (*sequence)[size_t(cursor)].end ? cursor : -1;
                if (active != lastIndex) {
                    if (active >= 0) {
                        const auto& s = (*sequence)[size_t(active)];
                        sequenceLabel = s.label;
                        auto phone = s.phone;
                        phone.durationMs = std::clamp(juce::roundToInt((s.end - s.start) * 1000 / (step * rate)), 1, 16383);
                        if (s.continuesNote && lastIndex >= 0 && lastIndex + 1 == active)
                            voices[0].articulate(phone, rate, activeBank());
                        else {
                            if (s.noteStart >= 0. && beat-s.noteStart > step)
                                phone.elapsedAtSeekMs = elapsedGestureMs(s.noteStart,beat,parts[size_t(selected)].ppq,step*rate*60.);
                            voices[0].start(1, s.key, s.velocity / 127.f, phone, rate, activeBank());
                        }
                    } else
                        voices[0].stopNote();
                    lastIndex = active;
                }
                beat += step;
            } else
                while (ev != end && (*ev).samplePosition <= i) {
                    const auto first = ev;
                    const auto at = (*ev).samplePosition;
                    do { ++ev; } while (ev != end && (*ev).samplePosition == at);
                    handleMidiFrame(first,ev);
                }
            const float depth=depthRamp.getNextValue();
            std::array<float,16> channelExpression;
            for (size_t ch=0; ch<expression.size(); ++ch)
                channelExpression[ch]=expression[ch].getNextValue();
            float sample = 0;
            for (size_t ch=0; ch<breaths.size(); ++ch)
                if (breaths[ch].phase < 1.)
                    sample += channelExpression[ch] * breaths[ch].sample(breathLow,breathHigh);
            for (auto& v : voices)
                if (v.key >= 0)
                    sample += v.sample(rate, bend[v.channel - 1], channelExpression[v.channel - 1], depth, synthesisFFT);
            const float magnitude = std::abs(sample);
            if (magnitude > .9f)
                sample = std::copysign(.9f + .1f * std::tanh((magnitude - .9f) * 10.f), sample);
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
                b.setSample(ch, i, sample);
        }
        expected = beat;
        publishMonitor(sequence != nullptr);
        midi.clear();
    }

  private:
    void publishMonitor(bool inScore) {
        const juce::SpinLock::ScopedTryLockType guard(monitorLock);
        if (!guard.isLocked()) return;
        MonitorEvent event;
        const Voice* voice = &voices[focusVoice];
        if (voice->key < 0) {
            const auto next = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return v.key >= 0; });
            voice = next != voices.end() ? &*next : nullptr;
        }
        const auto air = std::find_if(breaths.begin(), breaths.end(), [](const BreathVoice& b) { return b.phase < 1.; });
        if (voice) {
            event.key = voice->key;
            event.channel = voice->channel;
            event.phone = voice->monitorPhone();
            event.text = inScore ? sequenceLabel : noteLabels[size_t(event.channel - 1)][size_t(event.key)];
            monitor.expression = expression[size_t(event.channel - 1)].getCurrentValue();
            monitor.pitchBend = std::log2(bend[size_t(event.channel - 1)]) * 1200.;
            monitor.release = voice->isReleasing();
        } else {
            monitor.expression = 1.f;
            monitor.pitchBend = 0.;
            monitor.release = false;
        }
        if (air != breaths.end()) {
            event.breath = true;
            event.inhale = air->inhale;
        }
        monitor.depth = depthRamp.getCurrentValue();
        if ((event.key >= 0 || event.breath) && !event.matches(monitor.active)) {
            monitor.recent[monitor.next] = event;
            monitor.next = (monitor.next + 1) % monitor.recent.size();
            monitor.count = std::min(monitor.count + 1, monitor.recent.size());
        }
        monitor.active = event;
    }

    int elapsedGestureMs(double attack, double beat, juce::int64 ppq, double hostBpm) const {
        double seconds = (beat-attack)*60./hostBpm;
        const auto startTick = std::llround(attack*ppq);
        const auto tick = static_cast<juce::int64>(std::floor(beat*ppq));
        const auto change = scoreClock.nextChangeAfter(startTick);
        if (change && *change <= tick && std::abs(scoreClock.bpmAt(tick)-hostBpm) < 1.e-5) {
            const double fraction = beat*ppq - static_cast<double>(tick);
            seconds = scoreClock.secondsAt(tick)-scoreClock.secondsAt(startTick) + fraction*60./(ppq*hostBpm);
        }
        return juce::roundToInt(std::clamp(seconds*1000.,0.,2097151.));
    }
    // Hosts can put a new note-on before the previous pitch's note-off at the
    // same sample. Release those voices first so the incoming vowel can join
    // its predecessor. Same-key retriggers retain the host's explicit order.
    void handleMidiFrame(juce::MidiBufferIterator first, juce::MidiBufferIterator last) {
        auto second = first;
        if (++second == last) {
            handle(*first);
            return;
        }
        std::array<std::bitset<128>,16> starting{};
        const auto handleEvent = [&](auto it) {
            const auto event = *it;
            auto next = it;
            // A 14-byte legacy fallback immediately precedes its extended
            // form. Render the articulation once, including inside one note.
            if (event.numBytes == 16 && event.data[0] == 0xf0 && event.data[1] == 0x7d
                && event.data[2] == 'O' && event.data[3] == 'S' && event.data[4] == 'V' && ++next != last) {
                const auto ext = *next;
                if ((ext.numBytes == 22 || ext.numBytes == 25 || ext.numBytes == 29 || ext.numBytes == windowedPhoneBytes+2)
                    && std::equal(event.data,event.data+15,ext.data)) return;
            }
            handle(event);
        };
        auto firstOn = last;
        for (auto it = first; it != last; ++it) {
            const auto m = *it;
            const auto status = m.data[0] & 0xf0;
            if (status == 0x90 && m.numBytes >= 3 && m.data[2] != 0) {
                starting[m.data[0] & 15].set(m.data[1] & 127);
                if (firstOn == last) firstOn = it;
            } else if (status != 0x80 && status != 0x90 && m.data[0] != 0xf0 && status != 0xe0
                       && !(status == 0xb0 && m.numBytes >= 3 && m.data[1] == 11)) {
                for (auto ordered = first; ordered != last; ++ordered) handleEvent(ordered);
                return;
            }
        }
        for (auto it = first; it != firstOn; ++it) handleEvent(it);
        auto releaseFirst = [&](juce::MidiMessageMetadata m) {
            if (m.numBytes < 3) return false;
            const auto status = m.data[0] & 0xf0;
            if (status != 0x80 && !(status == 0x90 && m.data[2] == 0)) return false;
            const auto& keys = starting[m.data[0] & 15];
            return keys.any() && !keys.test(m.data[1] & 127);
        };
        for (auto it = firstOn; it != last; ++it)
            if (releaseFirst(*it)) handle(*it);
        for (auto it = firstOn; it != last; ++it)
            if (!releaseFirst(*it)) handleEvent(it);
    }
    void handleSingerData(const juce::uint8* p, int size) {
        if (isSingerLyric(p, size)) {
            noteLabels[p[4]][p[5]] = readSingerLyric(p, size);
        } else if (size == 11 && p[0]==0x7d && p[1]=='O' && p[2]=='S'
            && p[3]=='B' && p[4]<16 && p[5]<=1) {
            const auto ms = p[7] | (p[8]<<7) | (p[9]<<14) | (p[10]<<21);
            if (ms > 0) breaths[p[4]].start(p[6]/127.,p[5]!=0,1000./(ms*rate));
        } else if (isPhoneData(p, size)) {
            Phone phone{p[6], p[7]};
            if (size >= 11) { phone.glide = p[8]; phone.delivery = p[9]; phone.intensity = p[10]; }
            if (size >= 12) phone.english = p[11];
            if (size >= 14) phone.durationMs = p[12] + 128 * p[13];
            if (size >= 20) {
                phone.vibratoStartMs = readSingerTime(p+14);
                phone.vibratoEndMs = readSingerTime(p+17);
            }
            if (size >= 23) phone.elapsedAtSeekMs = readSingerTime(p+20);
            if (size >= 27) std::copy_n(p+23, 4, phone.additionalStrength.begin());
            if (size == windowedPhoneBytes)
                for (size_t i=0; i<phone.windows.size(); ++i)
                    phone.windows[i] = {readSingerTime(p+28+6*i),readSingerTime(p+31+6*i),(p[27] & (1u<<i)) != 0};
            articulation[p[4]][p[5]] = phone;
            for (auto& v : voices)
                if (v.channel == p[4] + 1 && v.key == p[5] && !v.endingOn(v.channel))
                    v.articulate(phone, rate, activeBank());
        }
    }
    void handle(juce::MidiMessageMetadata event) {
        // Read long articulation packets directly from this audio block's MIDI buffer.
        if (event.numBytes <= 0) return;
        if (event.data[0] == 0xf0) {
            if (event.numBytes >= 2 && event.data[event.numBytes-1] == 0xf7)
                handleSingerData(event.data+1, event.numBytes-2);
            return;
        }
        if (event.numBytes > 3) return;
        const auto m = event.getMessage();
        if (m.isNoteOn()) {
            auto target = std::find_if(voices.begin(), voices.end(), [&](const Voice& v) {
                return v.channel == m.getChannel() && v.key == m.getNoteNumber();
            });
            if (target == voices.end()) target = std::find_if(voices.begin(), voices.end(),
                [&](const Voice& v) { return v.endingOn(m.getChannel()); });
            if (target == voices.end()) target = std::find_if(voices.begin(), voices.end(),
                [](const Voice& v) { return v.key < 0; });
            if (target == voices.end()) target = voices.begin();
            focusVoice = size_t(target - voices.begin());
            target->start(m.getChannel(), m.getNoteNumber(), m.getFloatVelocity(),
                          articulation[m.getChannel() - 1][m.getNoteNumber()], rate, activeBank());
            articulation[m.getChannel() - 1][m.getNoteNumber()].elapsedAtSeekMs = 0;
        } else if (m.isPitchWheel()) {
            bend[m.getChannel() - 1] = std::exp2((m.getPitchWheelValue() - 8192) / (8192.0 * 6));
        } else if (m.isController() && m.getControllerNumber() == 11) {
            const int channel = m.getChannel();
            auto& gain = expression[channel - 1];
            const float target = m.getControllerValue() / 127.f;
            if (std::any_of(voices.begin(), voices.end(), [channel](const auto& v) { return v.soundingOn(channel); }))
                gain.setTargetValue(target);
            else
                gain.setCurrentAndTargetValue(target);
        } else if (m.isNoteOff() || m.isAllNotesOff() || m.isAllSoundOff()) {
            if (!m.isNoteOff()) breaths[size_t(m.getChannel()-1)].phase = 1.;
            for (auto& v : voices)
                if (v.channel == m.getChannel() && (!m.isNoteOff() || v.key == m.getNoteNumber()))
                    v.stopNote();
        }
    }
    std::shared_ptr<const SdkTake> sdk;
    mutable juce::SpinLock lock;
    juce::String text;
    std::vector<Part> parts;
    ostfstudio::TempoMap scoreClock;
    int selected = -1, generation = 0, seen = -1, lastPart = -1, cursor = -1, lastIndex = -1;
    double rate = 48000, expected = -1, previousStep = 0;
    juce::SmoothedValue<float> depthRamp{1.f};
    juce::dsp::FFT synthesisFFT{RecordedMora::waveOrder};
    std::array<Voice, 16> voices{};
    std::array<BreathVoice, 16> breaths{};
    int breathCursor = -1, activeBreath = -1;
    float breathLow = 0, breathHigh = 0;
    const VoiceBank& factoryBank = VoiceBank::factory();
    std::unique_ptr<VoiceBank> bank;
    int builtin = 0;
    const VoiceBank* activeBank() const { return bank ? bank.get() : (builtin == 1 ? nullptr : &factoryBank); }
    juce::File requestedVoice;
    std::array<double, 16> bend{};
    std::array<juce::SmoothedValue<float>,16> expression{};
    std::array<std::array<Phone, 128>, 16> articulation{};
    std::array<std::array<LyricLabel, 128>, 16> noteLabels{};
    LyricLabel sequenceLabel{};
    size_t focusVoice = 0;
    mutable juce::SpinLock monitorLock;
    MonitorState monitor;
};
juce::Image loadPortrait(const juce::File& file) {
    if (!file.existsAsFile() || file.getSize() > 8*1024*1024) return {};
    if (!file.hasFileExtension("bmp")) return juce::ImageFileFormat::loadFrom(file);
    // UTAU banks often supply an uncompressed Windows bitmap.
    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes) || bytes.getSize() < 54) return {};
    const auto* p = static_cast<const juce::uint8*>(bytes.getData());
    const auto u32 = [&](int at) { return juce::ByteOrder::littleEndianInt(p+at); };
    const int w = int(u32(18)), h = int(u32(22)), bits = juce::ByteOrder::littleEndianShort(p+28);
    if (p[0]!='B' || p[1]!='M' || u32(14)<40 || u32(30)!=0 || (bits!=24 && bits!=32)
        || w<=0 || w>2048 || h==0 || h < -2048 || h>2048) return {};
    const int stride = (w*(bits/8)+3)&~3, height = std::abs(h);
    const size_t offset = u32(10);
    if (offset < 54 || offset > bytes.getSize() || size_t(height)*stride > bytes.getSize()-offset) return {};
    juce::Image img(juce::Image::RGB,w,height,false);
    juce::Image::BitmapData dest(img,juce::Image::BitmapData::writeOnly);
    for (int y=0;y<height;++y) {
        auto* src = p+offset+size_t(h>0 ? height-1-y : y)*stride;
        for (int x=0;x<w;++x,src+=bits/8) dest.setPixelColour(x,y,juce::Colour(src[2],src[1],src[0]));
    }
    return img;
}
Editor::Editor(Singer& s) : StudioPluginEditor(s), singer(s), ccButton(s.ccMap) {
    addAndMakeVisible(ccButton);
    depthLabel.setText("Vocal expression depth",juce::dontSendNotification);
    depthSlider.setTitle("Vocal expression depth");
    depthSlider.setTextValueSuffix(" %");
    depthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    depthSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,64,24);
    depthSlider.setTooltip("Scale the vibrato, scoop, fall and accent written on each note.");
    addAndMakeVisible(depthLabel); addAndMakeVisible(depthSlider);
    depthAttachment=std::make_unique<juce::SliderParameterAttachment>(*s.pitchDepth,depthSlider);
    addChildComponent(open);
    addChildComponent(parts);
    open.setVisible(!singer.studioHost);
    parts.setVisible(!singer.studioHost);
    addChildComponent(portrait);
    addAndMakeVisible(status);
    addAndMakeVisible(importVoice);
    voicePicker.setTitle("Singer voice");
    addAndMakeVisible(voicePicker);
    addAndMakeVisible(voiceStatus);
    singer.addChangeListener(this);
    parts.onChange = [this] { singer.select(parts.getSelectedId() - 2); };
    open.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>("Open an OSTF score", juce::File(), "*.ostf");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [safe = juce::Component::SafePointer<Editor>(this)](const auto& fc) {
                                 if (!safe || !fc.getResult().existsAsFile())
                                     return;
                                 if (fc.getResult().getSize() > 32 * 1024 * 1024 ||
                                     !safe->singer.load(fc.getResult().loadFileAsString(), 0)) {
                                     safe->status.setText("Select an OSTF score under 32 MB with pitched notes.",
                                                          juce::dontSendNotification);
                                     return;
                                 }
                                 safe->refresh();
                             });
    };
    importVoice.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>("Choose a Japanese CV voice folder (kana WAV files or oto.ini)");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [safe = juce::Component::SafePointer<Editor>(this)](const auto& fc) {
                if (!safe || !fc.getResult().isDirectory()) return;
                juce::String error;
                if (safe->singer.setVoice(fc.getResult(), error)) safe->refresh();
                else safe->voiceStatus.setText(error, juce::dontSendNotification);
            });
    };
    voicePicker.onChange = [this] {
        const int choice = voicePicker.getSelectedId();
        if (choice < 1 || choice > 2) return;
        juce::String error;
        singer.setVoice({},error,false,choice-1);
        refresh();
    };
    sdkOpen.setComponentID("sdk-render");
    sdkPaste.setComponentID("sdk-paste");
    sdkReturn.setComponentID("sdk-return");
    engine.setComponentID("singer-engine");
    engine.setFont(juce::FontOptions(13.f, juce::Font::bold));
    engine.setColour(juce::Label::textColourId, juce::Colour(0xff80dfd0));
    addAndMakeVisible(engine);
    addAndMakeVisible(sdkOpen);
    addAndMakeVisible(sdkPaste);
    sdkPaste.onClick=[this] {
        const auto source=juce::SystemClipboard::getTextFromClipboard();
        if (source.getNumBytesAsUTF8()>1048576) {
            status.setText("Choose a score up to 1 MiB",juce::dontSendNotification);
            return;
        }
        offerScore(std::make_shared<juce::MemoryBlock>(source.toRawUTF8(),source.getNumBytesAsUTF8()));
    };
    addAndMakeVisible(sdkReturn);
    sdkReturn.onClick=[this] {
        if (job) job.reset();
        else singer.replaceSdk({},singer.revision());
        refresh();
    };
    sdkOpen.onClick=[this] {
        chooser=std::make_unique<juce::FileChooser>("SDK voice: render score or load stem",
                                                     juce::File(),"*.ostf;*.ostfpcm");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Editor>(this)](const auto& fc) {
                if (!safe || !fc.getResult().existsAsFile()) return;
                const auto file=fc.getResult();
                const int revision=safe->singer.revision();
                if (file.hasFileExtension("ostfpcm")) {
                    auto next=SdkTake::read(file,file.getFileName());
                    if (!next || !safe->singer.replaceSdk(next,revision))
                        safe->status.setText("Invalid or stale OSTFPCM1 stem",juce::dontSendNotification);
                    return;
                }
                auto raw=std::make_shared<juce::MemoryBlock>();
                if (file.getSize()>1048576 || !file.loadFileAsData(*raw)) {
                    safe->status.setText("Choose a score up to 1 MiB",juce::dontSendNotification);
                    return;
                }
                safe->offerScore(raw);
            });
    };
    for (auto* label : {&status, &voiceStatus, &depthLabel, &lyric, &phone, &eventStatus}) {
        label->setColour(juce::Label::textColourId, juce::Colour(0xffd6eaef));
        label->setMinimumHorizontalScale(.7f);
    }
    lyric.setFont(juce::FontOptions(32.f, juce::Font::bold));
    phone.setFont(juce::FontOptions(17.f, juce::Font::bold));
    eventStatus.setFont(juce::FontOptions(12.f));
    lyric.setComponentID("singer-monitor-lyric");
    phone.setComponentID("singer-monitor-phone");
    eventStatus.setComponentID("singer-monitor-status");
    addAndMakeVisible(lyric);
    addAndMakeVisible(phone);
    addAndMakeVisible(eventStatus);
    setResizable(true, true);
    setResizeLimits(750, singer.studioHost ? 465 : 501, 1350, 790);
    refresh();
    setSize(862, singer.studioHost ? 503 : 539);
    timerCallback();
    startTimerHz(30);
}
void Editor::offerScore(std::shared_ptr<juce::MemoryBlock> raw) {
    if (job) return;
    const auto ids=sdkScoreVoices(*raw);
    if (ids.isEmpty()) {
        status.setText("Expected an OSTF score with unique voice IDs",juce::dontSendNotification);
        return;
    }
    juce::PopupMenu menu;
    for (int i=0;i<ids.size();++i) {
        menu.addItem(2*i+1,ids[i]+" / extended");
        menu.addItem(2*i+2,ids[i]+" / compact-wide");
    }
    const int revision=singer.revision();
    auto safe=juce::Component::SafePointer<Editor>(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&safe->sdkOpen),
        [safe,ids,raw,revision](int choice) {
            if (!safe || safe->job || choice<=0 || safe->singer.revision()!=revision) return;
            auto work=std::make_unique<SdkJob>();
            if (!work->start(*raw,ids[(choice-1)/2],choice%2 ? "extended":"compact-wide",revision)) {
                safe->status.setText(work->error,juce::dontSendNotification);
                return;
            }
            safe->job=std::move(work);
            safe->refresh();
        });
}
Editor::~Editor() { stopTimer(); singer.removeChangeListener(this); }
void Editor::pollSdkJob() {
    if (!job || job->child.isRunning()) return;
    auto work=std::move(job);
    auto take=work->child.getExitCode()==0 ? SdkTake::read(work->output.getFile(),work->label) : nullptr;
    const bool ok=take && singer.replaceSdk(take,work->generation);
    refresh();
    if (!ok) {
        auto reason=work->child.readAllProcessOutput().trim().substring(0,450);
        if (reason.isEmpty()) reason="Invalid or stale render";
        status.setText("SDK: "+reason,juce::dontSendNotification);
    }
}
void Editor::refresh() {
    int index;
    const auto names = singer.trackNames(index);
    parts.clear(juce::dontSendNotification);
    parts.addItem("Studio track / MIDI input", 1);
    parts.addItemList(names, 2);
    parts.setSelectedId(index + 2, juce::dontSendNotification);
    status.setText(singer.studioHost ? "Studio track  /  singing the track's notes and lyrics" :
        "MIDI input or OSTF score playback", juce::dontSendNotification);
    voicePicker.clear(juce::dontSendNotification);
    voicePicker.addItem("Mei (Japanese CV)",1);
    voicePicker.addItem("KAL16 (English phones)",2);
    const auto choice = singer.voiceChoice();
    if (choice == 3) voicePicker.addItem(singer.voiceName(),3);
    voicePicker.setSelectedId(choice,juce::dontSendNotification);
    voiceStatus.setText(singer.voiceName(), juce::dontSendNotification);
    auto image = loadPortrait(singer.voicePortrait());
    portrait.setImage(image, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    portrait.setVisible(image.isValid());
    auto next = singer.sdkSnapshot();
    if (next && next != displayedTake) {
        peaks.fill(0);
        const auto* pcm = static_cast<const juce::uint8*>(next->state.getData()) + 24;
        for (size_t i = 0; i < next->frames; ++i) {
            const int value = int(juce::ByteOrder::littleEndianShort(pcm + 2*i)) - (pcm[2*i+1] >= 128 ? 65536 : 0);
            auto& peak = peaks[i * peaks.size() / next->frames];
            peak = std::max(peak, std::abs(value) / 32768.f);
        }
    }
    displayedTake = std::move(next);
    const bool usingSdk = displayedTake != nullptr;
    engine.setText(job ? "OSTF SDK  /  Rendering" : usingSdk ? "OSTF SDK  /  Voice ready" : "Studio  /  MIDI",
                   juce::dontSendNotification);
    for (auto* component : std::array<juce::Component*,5>{&open,&parts,&importVoice,&voicePicker,&depthSlider})
        component->setEnabled(!usingSdk && !job);
    sdkOpen.setEnabled(!job);
    sdkPaste.setEnabled(!job);
    sdkReturn.setEnabled(usingSdk || job!=nullptr);
    sdkReturn.setButtonText(job ? "Cancel render" : "Return to original");
    if (usingSdk) {
        status.setText(singer.studioHost ? "SDK voice ready / Press Play in Studio from song start"
                                  : "SDK voice ready / Start host playback from song start",
                       juce::dontSendNotification);
        const auto& take = *displayedTake;
        voicePicker.setSelectedId(0, juce::dontSendNotification);
        voicePicker.setText("OSTF SDK", juce::dontSendNotification);
        voiceStatus.setText(take.label,juce::dontSendNotification);
        lyric.setText(take.label, juce::dontSendNotification);
        phone.setText("48 kHz   /   Mono   /   16-bit", juce::dontSendNotification);
        eventStatus.setText(juce::String(take.first / 48000., 3) + " - "
            + juce::String((take.first + double(take.frames)) / 48000., 3) + " s", juce::dontSendNotification);
        portrait.setVisible(false);
    }
    if (job) status.setText("Rendering "+job->label,juce::dontSendNotification);
    resized();
}
void Editor::resized() {
    auto area = getLocalBounds().reduced(18);
    auto title = area.removeFromTop(54);
    ccButton.setBounds(title.removeFromRight(83).withTrimmedTop(7).withHeight(28));
    status.setBounds(title.withTrimmedTop(32).withHeight(21));
    if (!singer.studioHost) {
        auto row = area.removeFromTop(30);
        open.setBounds(row.removeFromLeft(123));
        row.removeFromLeft(8);
        parts.setBounds(row);
        area.removeFromTop(6);
    }
    auto sdkRow = area.removeFromTop(30);
    sdkOpen.setBounds(sdkRow.removeFromLeft(152));
    sdkRow.removeFromLeft(8);
    sdkPaste.setBounds(sdkRow.removeFromLeft(128));
    sdkReturn.setBounds(sdkRow.removeFromRight(160));
    engine.setBounds(sdkRow.reduced(10,0));
    area.removeFromTop(6);
    auto voice = area.removeFromTop(33);
    if (portrait.isVisible()) portrait.setBounds(voice.removeFromLeft(35).reduced(2));
    voicePicker.setBounds(voice.removeFromLeft(211).reduced(1));
    voice.removeFromLeft(7);
    importVoice.setBounds(voice.removeFromRight(145).reduced(1));
    voiceStatus.setBounds(voice);
    area.removeFromTop(10);

    auto depth = area.removeFromBottom(34);
    depthLabel.setBounds(depth.removeFromLeft(181));
    depthSlider.setBounds(depth.removeFromLeft(std::min(300, depth.getWidth())));
    area.removeFromBottom(8);
    historyPanel = area.removeFromBottom(89).toFloat();
    area.removeFromBottom(9);
    currentPanel = area.removeFromLeft(area.getWidth() * 58 / 100).toFloat();
    area.removeFromLeft(9);
    expressionPanel = area.toFloat();
    auto content = currentPanel.toNearestInt().reduced(14, 6);
    content.removeFromTop(25);
    lyric.setBounds(content.removeFromTop(61));
    phone.setBounds(content.removeFromTop(33));
    eventStatus.setBounds(content.removeFromTop(28));
}

void Editor::timerCallback() {
    pollSdkJob();
    if (displayedTake) return;
    monitor = singer.readMonitor();
    const auto& event = monitor.active;
    const auto written = readableLyric(event.text);
    lyric.setText(event.key >= 0 ? (written.isNotEmpty() ? written : "Untexted note")
                               : event.breath ? (event.inhale ? "Inhale" : "Exhale") : "Waiting for input",
                  juce::dontSendNotification);
    phone.setText(event.key >= 0 ? "Phone   /   " + phoneLabel(event.phone) : "", juce::dontSendNotification);
    auto detail = event.key >= 0
        ? juce::MidiMessage::getMidiNoteName(event.key, true, true, 4) + "  /  Ch " + juce::String(event.channel)
        : juce::String{};
    if (event.key >= 0 && event.phone.durationMs > 0)
        detail += "  /  " + juce::String(event.phone.durationMs) + " ms";
    if (monitor.release) detail += "   /   Release";
    if (event.breath && event.key >= 0) detail += event.inhale ? "   /   Inhale" : "   /   Exhale";
    eventStatus.setText(detail, juce::dontSendNotification);
    repaint();
}

void Editor::paint(juce::Graphics& g) {
    using namespace juce;
    const auto all = getLocalBounds().toFloat();
    const auto accent = Colour(0xff80dfd0);
    const auto levelInk = Colour(0xff9abcf7);
    const auto text = Colour(0xffe2f1f4);
    ostfstudio::rack::metal(g, all, Colour(face.panel).interpolatedWith(Colour(0xff293e48), .7f),
                           Colour(face.background).interpolatedWith(Colour(0xff152129), .65f));
    for (float x : {9.f, all.getRight()-9.f})
        for (float y : {9.f, all.getBottom()-9.f}) ostfstudio::rack::screw(g,x,y);
    g.setColour(text);
    g.setFont(FontOptions(26.f, Font::bold));
    g.drawText("OSTF Formant Singer", 22, 12, 420, 31, Justification::centredLeft);
    for (const auto& panel : {currentPanel, expressionPanel, historyPanel})
        ostfstudio::rack::glass(g, panel, accent);

    const auto label = [&](const String& value, Rectangle<float> bounds, Colour ink) {
        g.setFont(FontOptions(11.f, Font::bold));
        g.setColour(ink);
        g.drawText(value, bounds, Justification::centredLeft);
    };
    if (displayedTake) {
        label("SDK VOICE", currentPanel.reduced(15.f, 6.f).withHeight(25.f), accent);
        auto info = expressionPanel.reduced(15.f, 6.f);
        label("PLAYBACK", info.removeFromTop(25.f), accent);
        label("Synced to host transport", info.removeFromTop(25.f), text);
        label("Duration   " + String(double(displayedTake->frames) / 48000., 3) + " s", info.removeFromTop(25.f), text);
        label("Render again after score or tempo edits.", info.removeFromTop(25.f), levelInk);
        auto wave = historyPanel.reduced(15.f, 6.f);
        label("RENDERED WAVEFORM", wave.removeFromTop(22.f), accent);
        g.setColour(accent);
        for (size_t i = 0; i < peaks.size(); ++i) {
            const float h = std::max(.5f, peaks[i] * wave.getHeight() * .5f);
            g.drawVerticalLine(int(wave.getX() + float(i)*wave.getWidth()/float(peaks.size())),
                               wave.getCentreY()-h, wave.getCentreY()+h);
        }
        return;
    }
    label("VOCAL INPUT", currentPanel.reduced(15.f, 6.f).withHeight(25.f), accent);
    auto controls = expressionPanel.reduced(13.f, 5.f);
    label("RECEIVED EXPRESSION", controls.removeFromTop(23.f), accent);
    const auto& p = monitor.active.phone;
    const auto bar = [&](const String& name, float value, Colour ink) {
        auto row = controls.removeFromTop(std::min(21.f, controls.getHeight()));
        label(name, row.removeFromLeft(77.f), text);
        auto digits = row.removeFromRight(36.f);
        label(String(roundToInt(value * 100.f)) + "%", digits, ink);
        auto rail = row.reduced(4.f, 7.f);
        g.setColour(Colour(0xff203840));
        g.fillRoundedRectangle(rail, 2.f);
        g.setColour(ink);
        g.fillRoundedRectangle(rail.withWidth(rail.getWidth()*std::clamp(value,0.f,1.f)), 2.f);
    };
    bar("CC11", monitor.active.key >= 0 ? monitor.expression : 0.f, levelInk);
    for (const auto& [name, kind] : std::array<std::pair<const char*, Delivery>,4>{{
             {"Vibrato",vibrato},{"Scoop",scoop},{"Fall",fall},{"Accent",attackAccent}}})
        bar(name, monitor.active.key >= 0 ? p.strengthFor(kind)/127.f : 0.f, accent);
    if (monitor.active.key >= 0)
        label("PITCH BEND   " + String(monitor.pitchBend, 1) + " cents",
              controls.removeFromTop(18.f), levelInk);

    auto history = historyPanel.reduced(12.f, 5.f);
    label("RECENT ARTICULATION", history.removeFromTop(21.f), accent);
    const float space = history.getWidth() / float(monitor.recent.size());
    for (size_t i = 0; i < monitor.count; ++i) {
        const auto& event = monitor.recent[(monitor.next + monitor.recent.size() - monitor.count + i) % monitor.recent.size()];
        const bool latest = i + 1 == monitor.count;
        auto card = history.removeFromLeft(space).withTrimmedRight(5.f).withTrimmedBottom(2.f);
        g.setColour(latest ? Colour(0xff29544e) : Colour(0xff1b2c35));
        g.fillRoundedRectangle(card, 4.f);
        auto content = card.reduced(7.f, 3.f).toNearestInt();
        auto labelText = readableLyric(event.text);
        if (labelText.isEmpty()) labelText = event.key >= 0 ? phoneLabel(event.phone) : event.inhale ? "Inhale" : "Exhale";
        g.setColour(text);
        g.setFont(FontOptions(16.f, Font::bold));
        g.drawFittedText(labelText, content.removeFromTop(22), Justification::centredLeft, 1);
        if (event.key >= 0)
            label(MidiMessage::getMidiNoteName(event.key, true, true, 4) + "  /  " + phoneLabel(event.phone),
                  content.toFloat(), latest ? accent : levelInk);
    }
}
} // namespace
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Singer; }
