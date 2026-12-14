#pragma once
#include <WickedEngine.h>
#include <string>
#include <fstream>
#include "temple.hpp"
#include "actors.hpp"
#include "armory_view.hpp"
#include "interface.hpp"
#include "audio.hpp"
#include "feedback.hpp"
#include "../tests/pilot.hpp"

namespace vow {
namespace studio { struct Desk; }
struct Presentation final : wi::RenderPath3D {
    std::shared_ptr<studio::Desk> studio;
    Temple temple;
    Actors actors;
    RigMetrics rigMetrics;
    ArmoryView armory;
    Battle battle;
    View view;
    PhotoView photo;
    Device device;
    Input pending;
    GameUI ui;
    Effects effects;
    Audio audio;
    Feedback feedback;
    float accumulator=0;
    bool tour=false,menus=false,idle=false,onTitle=false,inputs=false,soak=false,film=false;
    static constexpr int firstVideoFrame=19;
    int runs=0,passed=0;
    float pauseTime=0;
    std::string report;
    bool blockHeld=false,recorded=false,gallery=false,dress=false;
    bool meeting=false;
    int inspected=0,book=-1;
    void inspectBook();
    uint32_t forcedSeed=0;
    int checkpointID=-1,savedUrns=-1,lastRoom=0;
    qa::Pilot pilot;
    bool roster=false,inspectHero=false,heroReel=false,talonReel=false,poses=false;
    bool movementReel=false,breakage=false;
    void studyBreakage();
    void measureBreakage();
    void movementTake();
    void measureTake();
    bool footwork=false,sideView=false,walkStudy=false,reactions=false,dashStudy=false,comboStudy=false,floorTest=false;
    std::ofstream footLog;
    Footprint previousBoot[2]{};
    int groundPairs=0;
    float bootDrift=0;
    void studyMovement();
    void measureMovement();
    float clock=0;
    bool test=false, windowless=false, done=false, failed=false, hideCursor=false;
    int frames=140, frame=0;
    int warming=0,maxPending=0,settled=0;
    int graphics=-1;
    float warmTime=0;
    float elapsed=0;
    std::string snap;
    HWND window=nullptr;
    void Load() override;
    void applyGraphics();
    void assetError();
    void Update(float dt) override;
    void Compose(wi::graphics::CommandList cmd) const override;
    void lostFocus();
    void choose(Choice choice);
    void begin(Choice mode=Choice::Play);
    void boundary();
    void navigate();
    void galleryInput();
    void tourCapture();
    void injectInput(XINPUT_STATE& state);
    void practiceInput(XINPUT_STATE& state);
    void checkPractice();
    void inspectRig();
    void studyPose();
    void heroTake();
    void checkInput();
    void check(bool result,const char* name);
    void repeatEncounter();
    void captureVideo(const wi::graphics::Texture& frameTexture);
    void testInput();
    void testCapture();
};
}
