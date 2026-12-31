#include "audio.h"
#include <future>
#include <iostream>
#include <vector>

using namespace std::chrono_literals;

namespace {
// Block the backend until the caller has submitted replacement requests.
// No real device, wall-clock sleeps or access to the user's sound settings.
std::promise<void> loading,release,played,muting,unmute,stopped;
std::vector<std::string> tracks;
std::thread::id owner;
int created=0,destroyed=0;

struct Player {
    std::string path;
    Player() { owner=std::this_thread::get_id(); ++created; }
    ~Player() {
        if(owner!=std::this_thread::get_id()) std::abort();
        ++destroyed;
        if(destroyed==1) stopped.set_value();
    }
    bool load(std::string file) {
        if(owner!=std::this_thread::get_id()) std::abort();
        path=std::move(file);
        if(path=="assets/audio/first.mp3") {
            loading.set_value();
            release.get_future().wait();
        }
        if(path=="assets/audio/muting.mp3") {
            muting.set_value();
            unmute.get_future().wait();
        }
        return true;
    }
    void play() {
        if(owner!=std::this_thread::get_id()) std::abort();
        tracks.push_back(path);
        if(path=="assets/audio/latest.mp3") played.set_value();
    }
};
void await(std::promise<void>& event) {
    if(event.get_future().wait_for(3s)!=std::future_status::ready) std::abort();
}
}

int main() {
    {
        cat::AudioWorker<Player> audio;
        audio.submit("first");
        await(loading);
        if(owner==std::this_thread::get_id()) return 1;
        for(int i=0;i<500;++i) audio.submit("intermediate");
        audio.submit("latest");
        release.set_value();
        await(played);
        audio.submit("muting");
        await(muting);
        audio.submit({});
        unmute.set_value();
        await(stopped);
    }
    if(created!=1 || destroyed!=1 || tracks!=std::vector<std::string>{"assets/audio/latest.mp3"})
        return 1;
    std::cout<<"Audio thread, reuse, latest request and mute passed\n";
}
