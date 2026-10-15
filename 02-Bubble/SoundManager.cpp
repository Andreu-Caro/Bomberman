#include "SoundManager.h"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <iostream>

SoundManager::SoundManager()
{
    audioEngine = nullptr;
    currentMusicSound = nullptr;
}

SoundManager::~SoundManager()
{
    release();
}

bool SoundManager::init()
{
    ma_engine* engine = new ma_engine();

    if (ma_engine_init(NULL, engine) != MA_SUCCESS)
    {
        delete engine;
        std::cerr << "Error al inicializar el motor de audio de miniaudio." << std::endl;
        return false;
    }

    audioEngine = engine;
    return true;
}

void SoundManager::release()
{
    stopMusic();
    if (audioEngine != nullptr)
    {
        ma_engine* engine = static_cast<ma_engine*>(audioEngine);
        ma_engine_uninit(engine);
        delete engine;
        audioEngine = nullptr;
    }
}

void SoundManager::playSound(const std::string& soundFile)
{
    if (audioEngine == nullptr) return;

    ma_engine* engine = static_cast<ma_engine*>(audioEngine);
    ma_engine_play_sound(engine, soundFile.c_str(), NULL);
}

void SoundManager::playMusic(const std::string& musicFile)
{
    if (audioEngine == nullptr) return;

    stopMusic();

    ma_engine* engine = static_cast<ma_engine*>(audioEngine);
    ma_sound* sound = new ma_sound();

    if (ma_sound_init_from_file(engine, musicFile.c_str(), MA_SOUND_FLAG_STREAM, NULL, NULL, sound) == MA_SUCCESS)
    {
        ma_sound_set_looping(sound, MA_TRUE);
        ma_sound_start(sound);
        currentMusicSound = sound;
    }
    else
    {
        std::cerr << "No se pudo cargar el archivo de música: " << musicFile << std::endl;
        delete sound;
    }
}

void SoundManager::stopMusic()
{
    if (currentMusicSound != nullptr)
    {
        ma_sound* sound = static_cast<ma_sound*>(currentMusicSound);
        ma_sound_stop(sound);
        ma_sound_uninit(sound);
        delete sound;
        currentMusicSound = nullptr;
    }
}

void SoundManager::setVolume(float volume)
{
    if (currentMusicSound != nullptr)
    {
        ma_sound* sound = static_cast<ma_sound*>(currentMusicSound);
        ma_sound_set_volume(sound, volume);
    }
}