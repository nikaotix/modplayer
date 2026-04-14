#include <iostream>
#include <fstream>
#include <filesystem>
#include "mod.hpp"
#include "SDL3\SDL.h"

int main(int argc, char **argv)
{
    if (!SDL_Init(SDL_INIT_AUDIO))
    {
        return -1;
    }

    std::filesystem::path p = std::filesystem::current_path();
    p.append("test.mod");
    uintmax_t fileSize = 0;
    try
    {
        fileSize = std::filesystem::file_size(p);
    }
    catch (const std::filesystem::filesystem_error &e)
    {
        std::cout << "exception" << std::endl;
        std::cout << e.code() << e.path1() << e.path2() << std::endl;
    }
    if (fileSize == -1)
    {
        return -1;
    }

    uint8_t *buf = new uint8_t[fileSize];
    std::ifstream file_in(p, std::ios::binary);

    file_in.read(reinterpret_cast<char *>(buf), fileSize);

    mod test(buf, fileSize);
    test.test();

    // SDL Audio device setup
    SDL_AudioDeviceID audioDevID = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (audioDevID == 0)
    {
        std::cout << SDL_GetError() << std::endl;
        return -1;
    }
    SDL_PauseAudioDevice(audioDevID);

    SDL_AudioSpec inputSpec;
    SDL_zero(inputSpec);
    inputSpec.channels = 2;
    inputSpec.format = SDL_AUDIO_S8;
    inputSpec.freq = 8363; // this is obviously wrong but whatever, just to test that samples aren't entirely garbage.
    SDL_AudioStream *audioStream = SDL_CreateAudioStream(&inputSpec, nullptr);
    SDL_BindAudioStream(audioDevID, audioStream);
    /**/
    for (uint8_t i = 0; i < mod::numSamples; i++)
    {
        SDL_PutAudioStreamData(audioStream, test.getSampleData(i), test.getSampleHeader(i).length * 2);
    }
    int audioQueued = SDL_GetAudioStreamQueued(audioStream);
    std::cout << "Number of bytes queued: " << audioQueued << std::endl;
    //*/
    /*
        for (uint8_t patternID = 0; patternID < test.getNumSongPos(); patternID++)
        {
            mod::pattern pat = test.getPattern(patternID);
            for (size_t i = 0; i < 64; i++)
            {
                for (size_t chan = 0; chan < 4; chan++)
                {
                    mod::cell &c = pat.divisions[i].cells[chan];
                    if (c.period > 0 && c.sample < 31)
                    {
                        //inputSpec.freq = (int)mod::getFrequency(c.period);
                        //SDL_SetAudioStreamFormat(audioStream, &inputSpec, nullptr);
                        //std::cout << "Found sample " << c.sample << " with frequency" << inputSpec.freq << std::endl;
                        SDL_PutAudioStreamData(audioStream, test.getSampleData(c.sample), test.getSampleHeader(c.sample).length * 2);
                    }
                }
            }
        }
    */
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "ModPlayer", "Starting Audio!", NULL);
    SDL_FlushAudioStream(audioStream);
    SDL_ResumeAudioDevice(audioDevID);

    bool run = true;
    SDL_Event e;
    while (run)
    {
        while (SDL_PollEvent(&e))
        {
            switch (e.type)
            {
            case SDL_EVENT_QUIT:
                run = false;
            }
        }
        if ((SDL_GetAudioStreamQueued(audioStream) == 0) && (SDL_GetAudioStreamAvailable(audioStream) == 0))
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "ModPlayer", "Done Playing Audio!", NULL);
            run = false;
        }
    }

    SDL_CloseAudioDevice(audioDevID);

    return 0;
}