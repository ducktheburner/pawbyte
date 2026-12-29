#pragma once
#include <algorithm>
namespace paw {
enum class Action { Pat, Feed, Play, Nap, Wake };
enum class Reaction { None, Heart, Snack, Star, Sleep };
struct Interaction {
    bool asleep=false;
    Reaction reaction=Reaction::None;
    double remaining=0;
    // No upkeep penalty, timers, hunger bars or requirements.
    void act(Action a) {
        switch(a) {
        case Action::Pat: asleep=false; reaction=Reaction::Heart; remaining=1.2; break;
        case Action::Feed: asleep=false; reaction=Reaction::Snack; remaining=1.6; break;
        case Action::Play: asleep=false; reaction=Reaction::Star; remaining=1.5; break;
        case Action::Nap: asleep=true; reaction=Reaction::Sleep; remaining=0; break;
        case Action::Wake: asleep=false; reaction=Reaction::Heart; remaining=.9; break;
        }
    }
    void advance(double dt) {
        if(asleep) return;
        remaining=std::max(0.0,remaining-std::max(0.0,dt));
        if(remaining==0) reaction=Reaction::None;
    }
    bool stationary() const { return asleep || reaction==Reaction::Snack; }
};
}
