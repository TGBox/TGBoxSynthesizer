#pragma once

/**
 * Stable parameter IDs shared by processor, editor, presets and tests.
 * Never rename an ID once presets exist: saved sounds refer to these strings.
 */
namespace ParamIDs
{
inline constexpr const char* osc1Shape = "osc1Shape";
inline constexpr const char* osc2Shape = "osc2Shape";
inline constexpr const char* osc2Octave = "osc2Octave";
inline constexpr const char* osc2Detune = "osc2Detune";
inline constexpr const char* oscMix = "oscMix";
inline constexpr const char* noiseLevel = "noiseLevel";

inline constexpr const char* filterCutoff = "filterCutoff";
inline constexpr const char* filterResonance = "filterResonance";
inline constexpr const char* filterEnvAmount = "filterEnvAmount";
inline constexpr const char* filterAttack = "filterAttack";
inline constexpr const char* filterDecay = "filterDecay";
inline constexpr const char* filterSustain = "filterSustain";
inline constexpr const char* filterRelease = "filterRelease";

inline constexpr const char* ampAttack = "ampAttack";
inline constexpr const char* ampDecay = "ampDecay";
inline constexpr const char* ampSustain = "ampSustain";
inline constexpr const char* ampRelease = "ampRelease";
inline constexpr const char* velocity = "velocity";

inline constexpr const char* lfoRate = "lfoRate";
inline constexpr const char* lfoDepth = "lfoDepth";
inline constexpr const char* lfoTarget = "lfoTarget";

inline constexpr const char* chorusMix = "chorusMix";
inline constexpr const char* reverbMix = "reverbMix";

inline constexpr const char* macroCharacter = "macroCharacter";
inline constexpr const char* macroSpace = "macroSpace";

inline constexpr const char* glide = "glide";
inline constexpr const char* playMode = "playMode";
inline constexpr const char* gain = "gain";
} // namespace ParamIDs
