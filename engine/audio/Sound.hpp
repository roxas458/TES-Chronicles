#pragma once
#include <SDL3/SDL.h>
#include <vector>
namespace chronicles {
class Sound {
 SDL_AudioStream* stream_{};
 std::vector<float> ambience_;
 bool muted_{};
public:
 Sound();~Sound();
 Sound(const Sound&)=delete; Sound& operator=(const Sound&)=delete;
 void update(); void cue(int note=0);
 void toggle();bool muted()const{return muted_;}
};
}
