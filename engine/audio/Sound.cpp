#include "audio/Sound.hpp"
#include <cmath>
#include <numbers>
namespace chronicles {
Sound::Sound(){
 SDL_AudioSpec spec{SDL_AUDIO_F32,1,22050};stream_=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
 if(!stream_)return;ambience_.resize(22050*4);
 // Original ambient procedural drone; no external musical work.
 for(std::size_t i=0;i<ambience_.size();++i){double t=double(i)/22050;auto wave=[&](double f){return std::sin(2*std::numbers::pi*f*t);};ambience_[i]=float((.5+.5*wave(.25))*(wave(55)*.018+wave(82.5)*.009+wave(110)*.006));}
 SDL_ResumeAudioStreamDevice(stream_);
}
Sound::~Sound(){if(stream_)SDL_DestroyAudioStream(stream_);}
void Sound::update(){if(stream_&&!muted_&&SDL_GetAudioStreamQueued(stream_)<int(22050*sizeof(float)))SDL_PutAudioStreamData(stream_,ambience_.data(),int(ambience_.size()*sizeof(float)));}
void Sound::cue(int note){if(!stream_||muted_)return;std::vector<float> samples(2205);double f=220*std::pow(2.0,double(note%12)/12);for(std::size_t i=0;i<samples.size();++i){double t=double(i)/22050;samples[i]=float(std::sin(2*std::numbers::pi*f*t)*.06*(1-double(i)/samples.size()));}SDL_ClearAudioStream(stream_);SDL_PutAudioStreamData(stream_,samples.data(),int(samples.size()*sizeof(float)));}
void Sound::toggle(){muted_=!muted_;if(stream_)SDL_ClearAudioStream(stream_);}
}
