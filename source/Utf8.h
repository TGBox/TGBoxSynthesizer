#pragma once

#include <juce_core/juce_core.h>

/**
 * Builds a juce::String from a UTF-8 literal, e.g. German UI text with umlauts.
 * Sources are compiled as UTF-8 (see /utf-8 in CMakeLists.txt).
 */
inline juce::String utf8(const char* text)
{
    return juce::String::fromUTF8(text);
}
