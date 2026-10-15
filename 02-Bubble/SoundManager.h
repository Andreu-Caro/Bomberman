#ifndef _SOUND_MANAGER_INCLUDE
#define _SOUND_MANAGER_INCLUDE

#include <string>

class SoundManager
{
public:
    static SoundManager& instance()
    {
        static SoundManager m;
        return m;
    }

    bool init();
    void release();

    // Reproducir efectos de sonido 
    void playSound(const std::string& soundFile);

    // Reproducir música de fondo en bucle
    void playMusic(const std::string& musicFile);
    void stopMusic();

    void setVolume(float volume);

private:
    SoundManager();
    ~SoundManager();
    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    void* audioEngine;
    void* currentMusicSound;
};

#endif