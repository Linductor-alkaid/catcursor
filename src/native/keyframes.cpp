// Cat Cursor by Bitan Paul. Authored poses and delayed tracks from the v0.3.7 rig.
#include "keyframes.h"
#include <algorithm>
#include <initializer_list>
#include <utility>

namespace cat::motion {
namespace {
constexpr double deg=3.141592653589793/180;
Frame over(Frame p,std::initializer_list<std::pair<int,double>> changes) {
    for(auto [channel,value]:changes) p[channel]=value;
    return p;
}
Frame difference(Frame p,const Frame& base) {
    for(int i=0;i<Count;++i) p[i]-=base[i];
    return p;
}
Curve sequence(std::initializer_list<Key> keys,double tail=0,double ears=0,double head=0) {
    Curve curve;
    curve.keys=keys;
    auto track=[&](int begin,int end,double delay) {
        if(!curve.tracks.empty() && curve.tracks.back().delay==delay) curve.tracks.back().end=end;
        else curve.tracks.push_back({begin,end,delay});
    };
    track(0,HeadX,0); track(HeadX,LeftPitch,head); track(LeftPitch,FL,ears);
    track(FL,Lift,0); track(Lift,Open,tail); track(Open,Count,0);
    curve.prepare();
    return curve;
}
Curve swipe(const Frame& base,bool wide) {
    auto raise=over(base,{{Yaw,wide?24*deg:0},{PelvisX,0},{PelvisY,21},{PelvisZ,wide?-13.:-15.},
        {ChestX,-4},{ChestY,36},{ChestZ,wide?7.:2.},{ChestRoll,10*deg},{HeadX,-9},{HeadY,57},
        {HeadZ,wide?14.:6.},{HeadYaw,(wide?2:4)*deg},{HeadPitch,2*deg},{HeadRoll,(wide?-16:-14)*deg},
        {FL,wide?38.:27.},{FL+1,wide?55.:47.},{FL+2,wide?10.:26.},{FL+3,wide?.1:.15},
        {FR+2,16},{LeftPitch,10*deg},{RightPitch,10*deg},{Side,-10*deg},{CurlSide,-24*deg}});
    auto hit=over(base,{{PelvisX,0},{PelvisY,26.5},{PelvisZ,-12},{ChestX,2},{ChestY,20.5},{ChestZ,18},
        {ChestRoll,7*deg},{HeadX,0},{HeadY,39},{HeadZ,25},{HeadYaw,6*deg},{HeadPitch,14*deg},{HeadRoll,5*deg},
        {FL,5},{FL+1,0},{FL+2,reachZ},{FL+3,0},{FR+2,16},{LeftPitch,24*deg},{LeftSplay,6*deg},
        {RightPitch,24*deg},{RightSplay,6*deg},{Lift,60*deg},{Side,4*deg},{CurlSide,4*deg}});
    auto push=over(hit,{{ChestY,19.8},{HeadY,38},{FL+2,reachZ+.6}});
    auto back=over(base,{{ChestY,28},{ChestZ,14.5},{HeadY,50},{HeadZ,23.5},{HeadPitch,4*deg},
        {FL,9},{FL+1,7},{FL+2,25},{FL+3,.5}});
    return sequence({{0,false,base},{.24,false,raise},{hitTime,true,hit},{.55,false,push},
                     {.76,false,back},{1,false,base}},.07,.03);
}
Curve doubleSwipe(const Frame& base) {
    auto paws=[](Frame p,double x,double y,double z,double curl) {
        for(int i:{FL,FR}) { p[i]=i==FL?x:-x; p[i+1]=y; p[i+2]=z; p[i+3]=curl; }
        return p;
    };
    auto crouch=paws(over(base,{{PelvisY,22},{PelvisZ,-15},{ChestY,25},{ChestZ,9},{HeadX,0},{HeadY,46},
        {HeadZ,19},{HeadPitch,6*deg},{LeftPitch,8*deg},{RightPitch,8*deg}}),11,4,19,.5);
    auto raise=paws(over(base,{{PelvisX,0},{PelvisY,21},{PelvisZ,-13},{ChestX,0},{ChestY,43},{ChestZ,0},
        {HeadX,0},{HeadY,65},{HeadZ,6},{HeadYaw,0},{HeadPitch,-4*deg},{HeadRoll,0},
        {LeftPitch,10*deg},{LeftSplay,8*deg},{RightPitch,10*deg},{RightSplay,8*deg},
        {Lift,25*deg},{CurlUp,50*deg},{Side,0},{CurlSide,0},{Open,1.12}}),39,58,9,.1);
    auto hit=paws(over(base,{{PelvisX,0},{PelvisY,28},{PelvisZ,-11},{ChestX,0},{ChestY,19.5},{ChestZ,18},
        {HeadX,0},{HeadY,37},{HeadZ,26},{HeadYaw,0},{HeadPitch,16*deg},{HeadRoll,0},
        {LeftPitch,28*deg},{LeftSplay,10*deg},{RightPitch,28*deg},{RightSplay,10*deg},
        {Lift,72*deg},{Side,0},{CurlSide,0}}),7.5,0,reachZ,0);
    auto push=over(hit,{{ChestY,18.6},{HeadY,35.5}});
    auto back=paws(over(base,{{ChestY,28},{ChestZ,14.5},{HeadX,0},{HeadY,50},{HeadZ,23.5},{HeadPitch,4*deg}}),9.5,6,25,.5);
    return sequence({{0,false,base},{.07,false,crouch},{.27,false,raise},{hitTime,true,hit},
                     {.56,false,push},{.78,false,back},{1,false,base}},.07,.03);
}
Curve fall(const Frame& base) {
    auto wide=over(base,{{FL,14},{FL+2,19},{FR,-14},{FR+2,19},{BL,14},{BL+2,-19},{BR,-14},{BR+2,-19}});
    auto start=over(base,{{Yaw,-26*deg},{ChestY,22},{PelvisY,21},{HeadY,42},{HeadYaw,-14*deg},
        {Side,20*deg},{CurlSide,40*deg},{LeftPitch,8*deg},{RightPitch,8*deg}});
    auto turn=over(wide,{{ChestY,26},{PelvisY,24},{HeadY,48},{HeadPitch,-2*deg},{LeftPitch,8*deg},
        {LeftSplay,14*deg},{RightPitch,8*deg},{RightSplay,14*deg},{Lift,30*deg},{CurlUp,10*deg},
        {Side,-25*deg},{CurlSide,-95*deg},{Dizzy,.7}});
    auto right=over(wide,{{Roll,-10*deg},{ChestX,6},{ChestY,24},{PelvisX,3},{PelvisY,22},{HeadX,12},
        {HeadY,44},{HeadRoll,-18*deg},{HeadPitch,4*deg},{Lift,45*deg},{Side,25*deg},{CurlSide,60*deg},
        {Dizzy,1},{FR+1,9},{FR+2,21},{FR+3,.3},{BR+1,4}});
    auto left=over(wide,{{Roll,13*deg},{Yaw,-10*deg},{ChestX,-6},{ChestY,25},{PelvisX,-4},{PelvisY,22},
        {HeadX,-14},{HeadY,45},{HeadRoll,20*deg},{HeadPitch,-6*deg},{Lift,60*deg},{Side,-20*deg},
        {CurlSide,-50*deg},{Dizzy,1},{FL+1,17},{FL,18},{FL+2,22},{FL+3,.2},{BL+1,9},{BL,17}});
    auto hit=over(base,{{Roll,90*deg},{Yaw,-30*deg},{RootX,24},{RootZ,6},{RootY,7},{ChestY,25},{ChestZ,11},
        {PelvisY,25},{HeadX,-2},{HeadY,38},{HeadZ,27},{HeadYaw,8*deg},{HeadPitch,40*deg},
        {FL,12},{FL+1,-6},{FL+2,18},{FR,-6},{FR+1,-8},{FR+2,23},{BL,12},{BL+1,-6},{BL+2,-18},
        {BR,-6},{BR+1,-8},{BR+2,-23},{Lift,25*deg},{Side,-10*deg},{CurlUp,25*deg},{CurlSide,0},{Dizzy,1}});
    auto flat=over(hit,{{Roll,150*deg},{Yaw,-35*deg},{RootX,12},{RootZ,9},{RootY,9},{HeadY,34},
        {HeadYaw,-25*deg},{HeadPitch,62*deg},{FL,24},{FL+1,-13},{FL+2,13},{FR,-24},{FR+1,-9},{FR+2,12},
        {BL,26},{BL+1,-8},{BL+2,-22},{BR,-18},{BR+1,-13},{BR+2,-22},{Side,0},{CurlUp,-20*deg},{CurlSide,-55*deg}});
    auto bounce=over(flat,{{Roll,162*deg},{RootY,13},{HeadPitch,50*deg},{FL,28},{FL+1,-14},{FL+2,18},
        {BL,30},{BL+1,-8},{BL+2,-28},{FR,-23},{FR+1,-10},{BR,-21},{BR+1,-14},{CurlUp,20*deg}});
    auto rise=over(base,{{Roll,34*deg},{Yaw,-14*deg},{RootX,8},{RootY,3},{ChestY,18},{PelvisY,17},
        {HeadX,5},{HeadY,37},{HeadZ,21},{HeadPitch,14*deg},{HeadRoll,-16*deg},{Dizzy,.5},
        {FL,15},{FL+2,20},{FR,-6},{FR+2,17},{BL,14},{BR,-7}});
    auto recover=over(wide,{{ChestY,25},{PelvisY,23.5},{HeadY,46},{HeadPitch,5*deg}});
    return sequence({{0,false,base},{.05,false,start},{.13,false,turn},{.34,false,turn},{.43,false,right},
        {.51,false,left},{.57,true,hit},{.61,false,bounce},{.65,false,flat},{.82,false,flat},
        {.885,false,rise},{.925,false,recover},{1,false,base}},.02,.012);
}
} // namespace
Keyframes::Keyframes() {
    rest=over({},{{Squash,1},{PelvisY,25},{PelvisZ,-15},{ChestY,27},{ChestZ,13},{HeadY,50},{HeadZ,22},
        {FL,10},{FL+2,17},{FR,-10},{FR+2,17},{BL,10},{BL+2,-17},{BR,-10},{BR+2,-17},
        {Lift,35*deg},{CurlUp,40*deg},{Ground,1},{Open,1},{Shadow,1},{Scale,1},{Loud,1}});
    standing=over(rest,{{PelvisY,28},{PelvisZ,-16.5},{ChestY,29.5},{ChestZ,14},{HeadY,53},{HeadZ,23},
        {Lift,50*deg},{CurlUp,55*deg}});
    neutral=standing;
    idle(neutral,0);
    sitting=over(rest,{{PelvisY,14},{PelvisZ,-6},{ChestY,33},{ChestZ,3.5},{HeadY,62.5},{HeadZ,12},
        {HeadYaw,.47},{HeadRoll,.15},{HeadPitch,-.04},{FL,7.5},{FL+2,18},{FR,-7.5},{FR+2,18},
        {BL,16},{BL+2,8},{BR,-16},{BR+2,8},{Lift,0},{Side,2.35},{CurlUp,0},{CurlSide,-2.1}});
    sleeping=over(rest,{{PelvisX,6},{PelvisY,12},{ChestX,-2},{ChestY,12},{ChestZ,5},{HeadX,4},
        {HeadY,14},{HeadYaw,52*deg},{HeadPitch,10*deg},{HeadRoll,14*deg},{LeftPitch,8*deg},
        {LeftSplay,6*deg},{RightPitch,8*deg},{RightSplay,4*deg},{FL,13},{FL+2,9},{FL+3,1},
        {FR,-4},{FR+2,16},{FR+3,1},{BL,17},{BL+2,1},{BL+3,.6},{BR,-9},{BR+2,-10},{BR+3,.6},
        {Lift,-10*deg},{Side,84*deg},{CurlUp,0},{CurlSide,140*deg},{Open,0},{Scale,1.05}});
    dogBed=over(neutral,{{PelvisY,11.5},{PelvisZ,-15},{ChestY,12},{ChestZ,6},{HeadX,3},{HeadY,21.8},
        {HeadZ,21},{HeadYaw,20*deg},{HeadPitch,9*deg},{HeadRoll,7*deg},{FL,13},{FL+2,45},{FR,-9},
        {FR+2,43},{BL,21},{BL+2,-9},{BR,-20},{BR+2,-10},{Lift,-8*deg},{Side,66*deg},{CurlUp,0},
        {CurlSide,62*deg},{Open,0},{Scale,1.05}});
    const Frame bed=sleep(false,0),dog=sleep(true,0),seated=sit(false,0);
    {
        auto start=over(sitting,{{HeadPitch,3*deg}});
        auto lower=over(sitting,{{PelvisY,11},{PelvisZ,-12},{ChestY,12},{ChestZ,6},{HeadY,32},{HeadZ,16},
            {HeadPitch,6*deg},{HeadYaw,8*deg},{FL,8},{FL+2,24},{FR,-8},{FR+2,24},{BL,13},{BL+2,-5},
            {BR,-12},{BR+2,-6},{Side,112*deg},{CurlSide,0},{Open,.78}});
        auto tuck=over(sleeping,{{PelvisY,13},{HeadY,22},{HeadX,5},{HeadZ,21},{HeadYaw,36*deg},
            {HeadRoll,5*deg},{HeadPitch,2*deg},{ChestY,13},{FL+2,19},{FL+3,.6},{FR+2,19},{FR+3,.6},
            {CurlSide,100*deg},{Open,.08}});
        auto settle=over(bed,{{Squash,.95},{HeadY,13.2},{Sleep,0}});
        down=sequence({{0,false,neutral},{.26,false,start},{.36,false,over(start,{{HeadY,61}})},
            {.58,false,lower},{.78,false,tuck},{.9,false,settle},{1,false,bed}},.05,.03,.02);
        auto sitDog=over(seated,{{HeadPitch,3*deg}});
        auto circle=over(neutral,{{PelvisY,21},{PelvisZ,-14},{ChestY,21},{ChestZ,11},{HeadY,38},
            {HeadZ,21},{HeadYaw,16*deg},{HeadPitch,17*deg},{Lift,34*deg},{CurlUp,40*deg}});
        auto lie=over(dog,{{PelvisY,13},{ChestY,13.5},{HeadX,1},{HeadY,33},{HeadZ,23},{HeadYaw,12*deg},
            {HeadPitch,4*deg},{HeadRoll,2*deg},{Open,.6},{Sleep,0}});
        dogDown=sequence({{0,false,neutral},{.15,false,sitDog},{.19,false,sitDog},{.29,false,circle},
            {.6,false,circle},{.75,false,lie},{.81,false,over(lie,{{HeadY,32}})},
            {.92,false,over(dog,{{Squash,.95},{HeadY,20.5},{Sleep,0}})},{1,false,dog}},.03,.02,.015);
    }
    for(bool canine:{false,true}) {
        auto lift=canine?over(dog,{{HeadY,30},{HeadZ,25},{HeadYaw,10*deg},{HeadPitch,2*deg},{HeadRoll,8*deg},{Open,.6},{Sleep,0}})
                         :over(sleeping,{{HeadY,24},{HeadX,8},{HeadYaw,26*deg},{HeadRoll,4*deg},{HeadPitch,0},{Open,.55},{Sleep,0}});
        auto peek=canine?over(lift,{{HeadY,31},{HeadRoll,-4*deg}}):over(lift,{{HeadY,24.6}});
        auto rise=canine?over(neutral,{{PelvisY,22},{PelvisZ,-15},{ChestY,17},{ChestZ,7},{HeadY,37},
                             {HeadZ,20},{HeadPitch,4*deg},{FL+2,24},{FR+2,24},{Open,.7}})
                         :over(neutral,{{PelvisY,21},{PelvisZ,-14},{ChestY,19},{ChestZ,7},{HeadY,40},
                             {HeadZ,18},{HeadPitch,4*deg},{FL+2,20},{FR+2,20},{Lift,30*deg},{Side,20*deg},{CurlSide,30*deg},{Open,.6}});
        auto bow=over(neutral,{{PelvisY,32},{PelvisZ,-18},{ChestY,13},{ChestZ,7},{HeadY,27},{HeadZ,21},
            {HeadPitch,-8*deg},{FL,11},{FL+2,38},{FR,-11},{FR+2,38},{BL,11},{BL+2,-18},{BR,-11},{BR+2,-18},{Open,0}});
        bow=canine?over(bow,{{HeadY,30},{HeadZ,20},{Lift,70*deg}})
                  :over(bow,{{LeftPitch,13*deg},{LeftSplay,10*deg},{RightPitch,13*deg},{RightSplay,10*deg},{Lift,88*deg},{CurlUp,55*deg}});
        auto reach=over(bow,{{PelvisY,33.5},{PelvisZ,-19},{ChestY,11.5},{FL+2,40},{FR+2,40}});
        reach=canine?over(reach,{{HeadY,28.5},{HeadPitch,-15*deg},{Mouth,.75}})
                    :over(reach,{{HeadY,25},{HeadPitch,-14*deg},{Lift,96*deg},{CurlUp,40*deg}});
        auto up=canine?over(neutral,{{ChestY,30.5},{ChestZ,15},{HeadY,54},{HeadZ,24},{Open,.8}})
                      :over(neutral,{{PelvisY,27},{ChestY,31},{ChestZ,15},{HeadY,55},{HeadZ,24},{HeadPitch,-3*deg},{Open,.35}});
        (canine?dogWake:wake)=sequence({{0,false,canine?dog:bed},{.13,false,lift},{.2,false,peek},
            {.34,false,rise},{.46,false,bow},{canine?.59:.6,false,reach},{canine?.72:.74,false,up},
            {canine?.92:.9,false,neutral},{1,false,neutral}},canine?.03:.035,canine?.02:.025);
    }
    Frame reflected=neutral;
    mirror(reflected);
    for(int side=0;side<2;++side) for(int wide=0;wide<2;++wide)
        paw[side][wide]=swipe(side?reflected:neutral,wide!=0);
    both=doubleSwipe(neutral);
    spin=fall(neutral);
    auto crouch=over(neutral,{{ChestY,27},{HeadY,49},{HeadPitch,6*deg},{PelvisY,26},{Lift,60*deg}});
    auto high=over(neutral,{{ChestY,32},{PelvisY,29.5},{HeadY,57},{HeadZ,22},{HeadPitch,-7*deg},{Lift,90*deg},{CurlUp,6*deg}});
    purr=sequence({{0,false,neutral},{.07,false,crouch},{.17,false,high},{.84,false,high},
        {.93,false,over(neutral,{{ChestY,28.5},{HeadY,51}})},{1,false,neutral}},.03,.02);
    rolling=over(rest,{{Pivot,22},{PelvisY,18},{PelvisZ,-10},{ChestY,26},{ChestZ,0},{HeadY,21},{HeadZ,14},
        {HeadPitch,32*deg},{FL,7},{FL+1,3},{FL+2,6},{FL+3,1},{FR,-7},{FR+1,3},{FR+2,6},{FR+3,1},
        {BL,9},{BL+1,2},{BL+2,-2},{BL+3,1},{BR,-9},{BR+1,2},{BR+2,-2},{BR+3,1},
        {Lift,-115*deg},{CurlUp,-120*deg},{Ground,0}});
    for(bool rabbit:{false,true}) {
        Frame up=seated;
        sitUp(up,rabbit);
        sitDelta[rabbit]=difference(up,seated);
        sleepDelta[rabbit]=difference(smallSleep(rabbit,0),bed);
    }
    smallRoll[0]=over(rolling,{{Pivot,20.5},{PelvisY,26},{PelvisZ,-2},{ChestZ,2},{HeadY,20},{HeadZ,3},
        {HeadPitch,20*deg},{LeftPitch,1.5},{RightPitch,1.5},{FL,7.5},{FL+1,10},{FL+2,11},{FR,-7.5},
        {FR+1,10},{FR+2,11},{BL,10},{BL+1,8},{BL+2,-3},{BR,-10},{BR+1,8},{BR+2,-3}});
    smallRoll[1]=over(rolling,{{Pivot,21},{PelvisY,23.5},{PelvisZ,-4},{ChestY,25.5},{ChestZ,3},{HeadY,24},
        {HeadZ,5},{HeadPitch,22*deg},{LeftPitch,1.95},{RightPitch,1.95},{LeftSplay,-.05},{RightSplay,-.05},
        {Wave,1.3},{FL+1,9},{FL+2,10},{FR+1,9},{FR+2,10},{BL+1,8},{BL+2,0},{BR+1,8},{BR+2,0}});
    auto pose=over(seated,{{HeadX,0},{HeadZ,13},{HeadYaw,0},{HeadRoll,0},{HeadPitch,6*deg},{BL,13},{BR,-13}});
    std::copy(neutral.begin()+Lift,neutral.begin()+Open,pose.begin()+Lift);
    sitUp(pose,false);
    hamsterTurn=sequence({{0,false,neutral},{.06,false,over(neutral,{{PelvisY,20},{ChestY,24},{HeadY,44}})},
        {.2,false,pose},{.84,false,pose},{1,false,neutral}});
    auto low=over(neutral,{{PelvisY,19},{ChestY,20},{HeadY,41},{HeadPitch,5*deg}});
    auto jump=over(neutral,{{PelvisY,31},{PelvisZ,-19},{ChestY,33},{ChestZ,17},{HeadY,58},{HeadZ,26},
        {HeadPitch,-10*deg},{FL+1,7},{FL+2,24},{FL+3,.5},{FR+1,7},{FR+2,24},{FR+3,.5},
        {BL+1,3},{BL+2,-27},{BR+1,3},{BR+2,-27}});
    auto land=seated;
    sitUp(land,true);
    land=over(land,{{HeadX,0},{HeadYaw,.1},{HeadRoll,0},{BL,11},{BL+2,-10},{BR,-11},{BR+2,-10},
        {FL,8.6},{FL+2,17},{FR,-8.6},{FR+2,17},{PelvisY,17},{PelvisZ,-11}});
    rabbitJump=sequence({{0,false,neutral},{.09,false,low},{.2,false,jump},{.36,false,low},
        {.42,false,low},{.53,false,jump},{.69,false,low},{.77,false,land},{.88,false,land},{1,false,neutral}});
}
const Keyframes& keyframes() {
    static const Keyframes library;
    return library;
}
} // namespace cat::motion
