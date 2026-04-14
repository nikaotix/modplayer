
#include <algorithm>
#include <bit>
#include <cstring>
#include <cassert>
#include <iostream>

#include "mod.hpp"

// TODO: STOP USING NEW AND DO NICER SMART-ISH POINTER THINGS!!!!

void mod::parsePattern(pattern &pattern, uint32_t *patternData)
{
    for (size_t currDivision = 0; currDivision < numDivisions; currDivision++)
    {
        for (size_t currCell = 0; currCell < numChannels; currCell++)
        {
            uint32_t *cellData = patternData + (currDivision * stepSize) + (currCell * cellSize);

            if constexpr (std::endian::native != std::endian::big)
            {
                *cellData = std::byteswap(*cellData);
            }

            pattern.divisions[currDivision].cells[currCell].sample = (cellData[0] & 0xF0) | ((cellData[2] * 0xF0) >> 4);
            pattern.divisions[currDivision].cells[currCell].period = (uint16_t(cellData[0] & 0x0F) << 8) + cellData[1];
            pattern.divisions[currDivision].cells[currCell].eff = cellData[2] & 0x0F;
            pattern.divisions[currDivision].cells[currCell].effParam = cellData[3];
        }
    }
}

mod::mod(uint8_t *data, size_t len)
{
    assert(len > sizeof(mod)); // we should be at least this big lmao

    assert(strncmp((char *)data + signatureOffset, "M.K.", 4) || strncmp((char *)data + signatureOffset, "M&K!", 4)); // check for correct signature

    // copy out the title and other constant data.
    memcpy_s(&(this->title), sizeof(this->title), data + titleOffset, titleSize);
    memcpy_s(&(this->sampleHeaders), sizeof(this->sampleHeaders), data + sampleHeadersOffset, sampleHeadersSize);
    memcpy_s(&(this->numSongPos), numSongPosSize, data + numSongPosOffset, numSongPosSize);
    memcpy_s(&(this->restartPos), restartPosSize, data + restartPosOffset, restartPosSize);
    memcpy_s(&(this->patternTable), patternTableSize, data + patternTableOffset, patternTableSize);

    // fix endianness issues in 16-bit values.
    if constexpr (std::endian::native != std::endian::big)
    {
        for (sampleHeader &sh : this->sampleHeaders)
        {
            sh.length = std::byteswap(sh.length);
            sh.repeatStart = std::byteswap(sh.repeatStart);
            sh.repeatLen = std::byteswap(sh.repeatLen);
        }
    }

    validPatterns = 0;
    for (uint8_t p : patternTable)
    {
        validPatterns = std::max(validPatterns, p);
    }
    // allocate patterns
    patterns = new pattern[validPatterns + 1];
    for (size_t i = 0; i < validPatterns; i++)
    {
        parsePattern(patterns[i], reinterpret_cast<uint32_t *>(data + patternDataOffset + (i * patternSize)));
    }

    uint8_t *sampleDataStart = data + patternDataOffset + ((validPatterns + 1) * patternSize);
    for (size_t index = 0; index < numSamples; index++)
    {
        size_t sampleLen = sampleHeaders[index].length * 2;
        sampleData[index] = new int8_t[sampleLen];
        memcpy_s(sampleData[index], sampleLen, sampleDataStart, sampleLen);
        sampleDataStart += sampleLen;
    }
}
const int8_t *const mod::getSampleData(uint8_t id)
{
    if (id < 32)
    {
        return sampleData[id];
    }
    return sampleData[0];
}
const mod::sampleHeader &mod::getSampleHeader(uint8_t id)
{
    if (id < 31)
    {
        return sampleHeaders[id];
    }
    return sampleHeaders[0];
}
const mod::pattern &mod::getPattern(uint8_t id)
{
    if (id < validPatterns)
    {
        return patterns[id];
    }
    return patterns[0];
}
void mod::test()
{
    std::cout << "Running test to show mod file info" << std::endl;
    std::cout << title << std::endl;
    for (auto &sh : sampleHeaders)
    {
        std::cout << sh.title << std::endl;
    }
};