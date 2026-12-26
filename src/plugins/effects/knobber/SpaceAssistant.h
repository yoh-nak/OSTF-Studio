#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace knobverb {
struct TextureMeasurement {
    // Stereo energy is summed after filtering so out-of-phase signals remain measurable.
    std::array<double,2> low{}, smooth{};
    double lowPole{}, highPole{}, energy{}, bass{}, treble{}, frameEnergy{}, frameSum{}, frameSquares{};
    int frames{}, frameSamples{}, window{};
    void prepare(double rate) {
        *this = {};
        lowPole = -std::expm1(-6.283185307*220/rate);
        highPole = -std::expm1(-6.283185307*2800/rate);
        window = std::max(1,int(std::round(rate*.02)));
    }
    void push(float l,float r) {
        const double samples[]{l,r};
        for (int c=0;c<2;++c) {
            const double x=samples[c];
            low[c] += lowPole*(x-low[c]);
            smooth[c] += highPole*(x-smooth[c]);
            energy += x*x; bass += low[c]*low[c]; treble += (x-smooth[c])*(x-smooth[c]);
            frameEnergy += x*x;
        }
        if (++frameSamples==window) {
            frameSum+=frameEnergy;
            frameSquares+=frameEnergy*frameEnergy;
            ++frames;frameSamples=0;frameEnergy=0;
        }
    }
    using Features=std::array<double,3>;
    Features features() const {
        const double variation=std::max(0.,frames*frameSquares/std::max(frameSum*frameSum,1.e-24)-1);
        return {bass/std::max(energy,1.e-12),std::sqrt(treble/std::max(energy,1.e-12)),
                std::clamp(std::sqrt(variation)/2.,0.,1.)};
    }
};

enum class Texture { drums, bass, melodic, diffuse };
struct SpaceAdvice {
    Texture texture;
    int algorithm;
    const char* name;
    float decay, predelay, damping;
};

// Supervised nearest-example classifier. Fit only on original procedural examples;
// the model is built lazily on the editor thread, never inside processBlock.
inline Texture classifyTexture(const TextureMeasurement::Features& observed) {
    struct Example { Texture label; TextureMeasurement::Features features; };
    static const auto examples=[] {
        std::array<Example,24> result{};
        constexpr double rate=24000.;
        for (int kind=0;kind<4;++kind) for (int variation=0;variation<6;++variation) {
            TextureMeasurement measure;
            measure.prepare(rate);
            uint32_t seed=177u+variation;
            for (int n=0;n<int(rate);++n) {
                const double t=n/rate;
                seed=seed*1664525u+1013904223u;
                const double noise=double(seed)/2147483648.-1.;
                const double f=(kind==1 ? 48.+variation*14. : 225.+variation*81.);
                const double phase=6.283185307*t*f;
                double sample{};
                switch (static_cast<Texture>(kind)) {
                case Texture::drums:
                    sample=(std::sin(phase*.52)+noise*.65)*std::exp(-std::fmod(t,.2+variation*.018)*(34+variation*3));break;
                case Texture::bass: sample=std::sin(phase)+.18*std::sin(2*phase);break;
                case Texture::melodic: sample=std::sin(phase)+.34*std::sin(2*phase)+.18*std::sin(3*phase);break;
                case Texture::diffuse: sample=.5*std::sin(phase)+.42*std::sin(phase*1.498)+noise*(.45+variation*.09);break;
                }
                measure.push(float(sample),float(sample));
            }
            result[kind*6+variation]={static_cast<Texture>(kind),measure.features()};
        }
        return result;
    }();
    Texture best=Texture::melodic;
    double shortest=1.e9;
    for (const auto& example : examples) {
        double distance=0;
        for (size_t i=0;i<observed.size();++i) {
            const double d=observed[i]-example.features[i];distance+=d*d;
        }
        if (distance<shortest) {shortest=distance;best=example.label;}
    }
    return best;
}

inline SpaceAdvice suggestSpace(TextureMeasurement::Features features,double bpm) {
    const double beat=bpm>=20 && bpm<=400 ? 60/bpm : .5;
    switch (classifyTexture(features)) {
    case Texture::drums: return {Texture::drums,2,"Transient / Small Room",float(beat*1.25),float(beat*25),55};
    case Texture::bass: return {Texture::bass,0,"Low sustain / Ambience",float(beat*.85),float(beat*12),68};
    case Texture::diffuse: return {Texture::diffuse,8,"Diffuse / Concert Hall",float(beat*5),float(beat*60),60};
    default: return {Texture::melodic,17,"Melodic / Plate",float(beat*3),float(beat*80),42};
    }
}
class SpaceListener {
public:
    enum class Status { idle, requested, listening, ready, quiet };
    Status status() const { return phase.load(); }
    // request() and advice() belong to the UI thread. The audio thread owns
    // the accumulator and publishes a complete result with the status store.
    void request() {
        if (status()!=Status::listening && status()!=Status::requested) phase.store(Status::requested);
    }
    void reset() { phase.store(Status::idle); }
    void capture(const float* left,const float* right,int count,double rate,double bpm) {
        if (status()==Status::requested) {
            measurement.prepare(rate);remaining=std::max(1,int(rate*2));tempo=bpm;
            phase.store(Status::listening);
        }
        if (status()!=Status::listening) return;
        const int amount=std::min(remaining,count);
        for (int i=0;i<amount;++i) measurement.push(left[i],right[i]);
        remaining-=amount;
        if (remaining==0) {
            observed=measurement.features();
            phase.store(measurement.energy > rate*4.e-9 ? Status::ready : Status::quiet);
        }
    }
    SpaceAdvice advice() const { return suggestSpace(observed,tempo); }
private:
    std::atomic<Status> phase{Status::idle};
    TextureMeasurement measurement;
    int remaining{};
    TextureMeasurement::Features observed{};
    double tempo{};
};
} // namespace knobverb
