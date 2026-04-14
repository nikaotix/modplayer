#pragma once

#include <bit>
#include <cstdint>

// note that we're going to just do the standard "M.K."/"M&K!" files for now.
// updated formats may support more patterns but whatever.

// MOD format info grabbed from https://pollak.thebe.de/b/the-mod-format/
// better-ish info from https://wiki.multimedia.cx/index.php/Protracker_Module


class mod
{
public:

    // actual signature offset?
    // 0x438

    // Definitions for sizes/offsets within a mod file.
    // This may not match up with the internal representation, because we twiddle bits around in memory
    // to make them more sane. I assume some things were done to match Amiga/Paula registers.
    static const size_t numChannels = 4;
    static const size_t numDivisions = 64;
    static const size_t numSamples = 31;
    static const size_t cellSize = 4;
    static const size_t stepSize = cellSize * numChannels;

    // definitons for MOD header
    static const size_t titleOffset = 0;
    static const size_t titleSize = 20;
    static const size_t sampleHeadersOffset = titleOffset + titleSize;
    static const size_t sampleHeadersSize = numSamples * 30;
    static const size_t numSongPosOffset = sampleHeadersOffset + sampleHeadersSize;
    static const size_t numSongPosSize = 1;
    static const size_t restartPosOffset = numSongPosOffset + numSongPosSize;
    static const size_t restartPosSize = 1;
    static const size_t patternTableOffset = restartPosOffset + restartPosSize;
    static const size_t patternTableSize = 128;
    static const size_t signatureOffset = patternTableOffset + patternTableSize;
    static const size_t signatureSize = 4;
    static const size_t patternDataOffset = signatureOffset + signatureSize;
    static const size_t patternSize = 256;

    // Note that the sample data offset is the patternData offset + 256 * number of patterns!
    // That needs to be calculated manually.

    // definitions for sample header
    static const size_t sampleTitleOffset = 0;
    static const size_t sampleTitleSize = 22;
    static const size_t lengthOffset = sampleTitleOffset + sampleTitleSize;
    static const size_t lengthSize = 2;
    static const size_t finetuneOffset = lengthOffset + lengthSize;
    static const size_t finetuneSize = 1;
    static const size_t volumeOffset = finetuneOffset + finetuneSize;
    static const size_t volumeSize = 1;
    static const size_t repeatStartOffset = volumeOffset + volumeSize;
    static const size_t repeatStartSize = 2;
    static const size_t repeatLenOffset = repeatStartOffset + repeatStartSize;
    static const size_t repeatLenSize = 2;

    static const size_t frequencyThingy = 8363 * 428;

    inline static size_t getFrequency(uint16_t period) //TODO this doesn't seem right? also need to handle the finetune stuff
    {
        return frequencyThingy / static_cast<size_t>(period);
    }

    // all lengths are in words, sample data is in 8-bit signed
    // so length in bytes is just doubled.
    // all uint16_t types are stored BIG-ENDIAN in the file, need to parse properly
    struct sampleHeader
    {
        char title[sampleTitleSize];
        uint16_t length;
        int8_t finetune; // actually just 4-bit signed, need to sign extend this!
        uint8_t volume; // 0-64? maybe 0-63 idk
        uint16_t repeatStart;
        uint16_t repeatLen;
    };

    // This doesn't directly match the pattern data stored in the file, we will parse it in-memory
    struct cell
    {
        uint8_t sample;
        uint16_t period; //period to frequency should be 8363 * 428 / period.
        uint8_t eff;
        uint8_t effParam;
    };

    struct division
    {
        cell cells[numChannels];
    };

    struct pattern
    {
        division divisions[numDivisions];
    };

private:
    char title[titleSize];
    sampleHeader sampleHeaders[numSamples];
    uint8_t numSongPos; //number of valid entries in the pattern table
    uint8_t restartPos; //position to restart playing, will use later?
    uint8_t patternTable[patternTableSize];
    uint8_t validPatterns;
    pattern *patterns;
    int8_t *sampleData[numSamples];

    void parsePattern(pattern &pattern, uint32_t *patternData);

public:
    mod() = delete;
    mod(mod &other) = delete;
    mod(uint8_t *data, size_t len);

    const int8_t* const getSampleData(uint8_t id);
    const sampleHeader& getSampleHeader(uint8_t id);
    const mod::pattern &getPattern(uint8_t id);
    const division &getDivision(uint8_t id);
    uint8_t getNumSongPos() {return numSongPos;};

    void test();
};
