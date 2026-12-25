#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include "OctaveEngine.h"
#include "NineHandsPresets.h"
#include "NineHandsSize.h"

// order used everywhere (faders, presets)
namespace FogIDs
{
    static const char* const faders[8] = { "dry", "octm2", "octm1", "octp1", "octp2", "attack", "lpf", "detune" };
    static const char* const faderNames[8] = { "Dry Output", "-2 Octaves", "-1 Octave", "+1 Octave", "+2 Octaves", "Attack", "LP Filter", "Detune" };
    static const char* const dryFx  = "dryfx";
    static const char* const q      = "q";
    static const char* const bypass = "bypass";
}

struct FogPreset
{
    bool  valid = false;
    std::array<float, 8> v { 0.8f, 0.0f, 0.6f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f };
    int dryFx = 0, q = 0;
};

struct FactoryPreset { const char* name; FogPreset p; };
const std::vector<FactoryPreset>& getFactoryPresets();

class FogProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    FogProcessor();
    ~FogProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Fog Z"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    // ---------------- preset system (message thread) ----------------
    void selectPreset (int idx);              // knob turned
    void loadPreset (int idx);                // knob pressed / footswitch
    void savePreset (int idx);                // knob held 3 s
    void presetFootswitch();                  // logic: load, or next if already loaded
    void toggleBypass();
    void applyFactory (int factoryIndex);     // load a factory sound into the faders
    void restoreFactorySlots();               // slots 1-8 = factory 1-8
    bool isModified() const;
    juce::String presetLine() const;          // texte de la barre de presets (v2)
    std::atomic<int> lastFactory { -1 };      // dernier son d'usine charge dans les faders (-1 = un preset 1-8 ou rien)
    FogPreset captureCurrent() const;

    // presets du dossier choisi (NineHandsPresets.h), en plus des 8 presets de la pedale
    NineHandsPresets::Library presets { JucePlugin_Name, [this] (juce::XmlElement& x) { NineHandsPresets::writeParameters (*this, x, { FogIDs::bypass }); },
                                        [this] (const juce::XmlElement& x) { NineHandsPresets::readParameters (*this, x, { FogIDs::bypass }); },
                                        [this] { loaded = -1; lastFactory = -1; folderPreset = captureCurrent(); onFolder = true; ++presetCounter; },
                                        [] (NineHandsPresets::Library& l) { l.importSlots (l.appData().getChildFile ("Fog Z").getChildFile ("UserPresets.xml")); } };
    bool isFolderPreset() const { return onFolder; }            // dernier preset charge = un preset du dossier
    bool isFolderPresetEdited() const;                          // ... et un reglage a bouge depuis
    std::atomic<int> presetCounter { 0 };                       // +1 a chaque preset charge : la fenetre affiche son nom tout de suite

    int  getSelected() const { return selected.load(); }
    int  getLoaded()   const { return loaded.load(); }
    juce::uint32 getSaveBlinkStart() const { return saveBlinkStart.load(); }
    bool isBypassed() const { return bypassParam->get(); }

    // ---------------- MIDI : MIDI Learn sur toutes les commandes (v1.4) ----------------
    // v1.5.1 : aucun CC assigné par défaut ; legacyCC = ancienne table d'usine (footswitches CC 80 / 81),
    // servant uniquement à reconnaître (et vider) une table jamais modifiée dans un ancien projet
    enum LearnType { learnContinuous, learnToggle, learnSelector, learnFootswitch };
    struct LearnDef { const char* id; const char* name; int legacyCC; int type; int positions; };
    static constexpr int numLearn = 13;
    static constexpr int learnDryFx = 8, learnQ = 9, learnKnob = 10, learnPresetFs = 11, learnBypassFs = 12;
    static const LearnDef& learnDef (int i);
    std::atomic<int> ccMap[numLearn];             // numéro de CC de chaque commande, -1 = non assigné
    std::atomic<int> learnTarget { -1 };          // commande en attente d'un CC (-1 = pas de learn)
    std::atomic<int> lastLearned { -1 };          // dernière commande apprise (lue et remise à -1 par la fenêtre)
    void clearMidiMap();                          // efface toutes les assignations (-1)
    std::atomic<bool> latchingPedals { false };    // pedal sends 127 / 0 on alternate presses
    NineHandsSize::OwnSize ownSize;          // taille choisie pour cette fenêtre, enregistrée avec le projet

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;          // anti-gel v2 : vide la file des demandes du thread audio (60 Hz)
    void setParam (const char* id, float plainValue);

    std::array<FogPreset, 8> slots;
    FogPreset folderPreset;                 // reglages du preset du dossier en cours (thread de messages)
    bool onFolder = false;
    std::atomic<int> selected { 0 }, loaded { -1 };
    std::atomic<juce::uint32> saveBlinkStart { 0 };
    std::atomic<int> pendingPresetPress { 0 }, pendingProgram { -1 }, pendingFactory { -1 }, currentProgram { 0 };
    // anti-gel v2 : valeur (0..1 normalisée) demandée par le MIDI (thread audio), transmise à l'hôte par le timer
    // du processeur ; une case par commande apprenable (index LearnDef)
    std::atomic<float> pendingValue[numLearn];
    std::atomic<bool>  pendingSet[numLearn];
    juce::RangedAudioParameter* learnParam[numLearn] {};   // pointeurs mis en cache (aucune recherche par chaîne dans l'audio)
    void queueParam (int i, float norm01);
    int lastCcVal[128] {};
    int lastKnobPos = -1;                                  // bouton PRESET piloté en CC : charge seulement au changement de cran

    std::array<std::atomic<float>*, 8> raw {};
    std::atomic<float>* rawDryFx = nullptr; std::atomic<float>* rawQ = nullptr; std::atomic<float>* rawBypass = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;

    // DSP
    OctaveEngine engine;
    ResonantLP lpf;
    Detuner detUp, detDryL, detDryR;
    juce::AudioBuffer<float> work;           // mono in + 4 voices
    std::array<juce::SmoothedValue<float>, 8> sm;
    juce::SmoothedValue<float> bypassMix;
    juce::SmoothedValue<float> qSm, qCompSm, dryAttMix, dryLpMix, dryDetMix;   // v2.3.1 : Q et DRY FX sans clic
    float dryEnv = 1.0f, fastEnv = 0, slowEnv = 0, dryHold = 0; bool dryRetrig = false;
    float rmsEnv = 0.0f, peakHold = 0.0f, susGain = 1.0f;
    float stopFast = 0.0f, stopSlow = 0.0f, stopGain = 1.0f;
    float idleLvl = 0.0f, idleFloor = 3.0e-3f, idleGain = 0.0f; bool gateOpen = false; int gateHold = 0, idleFreeze = 0;
    double sr = 48000.0;
    int preparedBlock = 512;
    float hpState = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FogProcessor)
};
