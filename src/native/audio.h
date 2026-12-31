#pragma once
#include "diagnostics.h"
#include <kairo/serial_execution_context.hpp>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace cat {

// One serial context per audible scene. The player lives entirely on that
// thread, including device startup, track changes and final destruction.
template<class Player>
class AudioWorker {
    using Clock = std::chrono::steady_clock;
    struct Request {
        std::string sound;
        Clock::time_point sent;
    };
    std::mutex mutex;
    std::optional<Request> pending;
    std::optional<Player> player;
    kairo::SerialExecutionContext queue;

    void consume() {
        Request request;
        {
            std::lock_guard lock(mutex);
            request=std::move(*pending);
            pending.reset();
        }
        const auto start=Clock::now();
        try {
            if(request.sound.empty()) {
                player.reset();
            } else {
                if(!player) player.emplace();
                if(!player->load("assets/audio/"+request.sound+".mp3")) {
                    player.reset();
                } else {
                    // Mute or a newer request can arrive during device startup.
                    bool superseded;
                    {
                        std::lock_guard lock(mutex);
                        superseded=pending.has_value();
                    }
                    if(!superseded && Clock::now()-request.sent<std::chrono::milliseconds(250))
                        player->play();
                }
            }
        } catch(...) {
            player.reset();
        }
        reportAudioDelay(request.sound,start);
    }
public:
    // At most one active and one queued operation. Never hold the mailbox
    // lock across any player call or wait for the worker on the frame path.
    void submit(std::string sound) {
        std::lock_guard lock(mutex);
        bool queued=pending.has_value();
        pending=Request{std::move(sound),Clock::now()};
        if(!queued) queue.post([this]{ consume(); });
    }
    ~AudioWorker() {
        submit({});
        queue.shutdown();
    }
};
} // namespace cat
