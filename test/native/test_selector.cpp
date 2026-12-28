#include <cassert>
#include <array>
#include <iostream>
#include "traction/traction_boot_selector.h"
#include "traction/traction_backend_dummy.h"
#include "traction/traction_backend_xpressnet.h"
#include "display/display_status_panel.h"
#include "display/display_driver.h"
MCUFRIEND_kbv tft;
struct Store {
 std::array<uint8_t,32> data; int remaining=99,writes=0;
 Store(){data.fill(255);}
 uint8_t read(int i){return data.at(i);}
 void update(int i,uint8_t v){if(remaining-->0){data.at(i)=v;++writes;}}
};
int main(){
 using M=TractionMode; using S=TractionBootSelector::Stage;
 Store e; e.data[0]=42;e.data[1]=43;
 assert(readMode(e).decode()==M::Dummy);
 for(int n=0;n<5;++n){Store t;t.remaining=n;assert(!saveMode(t,M::XpressNet));assert(readMode(t).decode()==M::Dummy);}
 assert(saveMode(e,M::XpressNet));assert(readMode(e).valid());assert(e.data[0]==42&&e.data[1]==43);
 int writes=e.writes;assert(saveMode(e,M::XpressNet)&&e.writes==writes);
 assert(!saveMode(e,static_cast<M>(3)));
 for(int i=16;i<20;++i){auto bad=e;bad.data[i]^=1;assert(readMode(bad).decode()==M::Dummy);}
 TractionBootSelector x;
 x.begin(0,readMode(e),false);assert(x.stage()==S::Ready&&x.modeForBoot()==M::Dummy);
 x.begin(0xFFFFFF00,readMode(e),true);x.poll(0xFFFFFF00+4999u,0,false);assert(x.stage()==S::Window);x.poll(0xFFFFFF00+5000u,0,false);assert(x.stage()==S::Ready&&x.modeForBoot()==M::XpressNet);
 x.begin(1,TractionModeRecord::encode(M::Dummy),true);x.poll(2,0,true);assert(x.stage()==S::Choosing);
 x.poll(3,1,true);assert(x.stage()==S::Choosing&&x.proposedMode()==M::XpressNet&&x.modeForBoot()==M::Dummy);
 x.poll(4,0,true);assert(x.stage()==S::Confirming);x.poll(5,0,true);assert(x.stage()==S::SavePending);
 x.completeSave(true);x.poll(100000,1,true);assert(x.stage()==S::AwaitReset&&x.modeForBoot()==M::Dummy);
 x.begin(0,readMode(e),true);x.poll(1,0,true);x.poll(30001,0,false);assert(x.stage()==S::Ready&&x.modeForBoot()==M::Dummy);
 x.begin(0,readMode(e),true);x.poll(1,0,true);x.poll(2,0,true);x.poll(3,0,true);x.completeSave(false);assert(x.stage()==S::SaveFailed);x.poll(99999,0,true);assert(x.stage()==S::SaveFailed);
 x.begin(0,readMode(e),true);x.cancelToDummy();assert(x.stage()==S::Ready&&x.modeForBoot()==M::Dummy);
 assert(netBadge(false,false,0,1)==NetBadge::Unknown);assert(netBadge(true,false,0,0)==NetBadge::Unknown);
 assert(netBadge(true,false,0,1)==NetBadge::Wifi);assert(netBadge(true,false,1,1)==NetBadge::Hotspot);assert(netBadge(true,false,2,1)==NetBadge::Unknown);
 assert(trackBadge(false,true,false,false,false)==TrackBadge::Unknown);assert(trackBadge(true,true,false,false,false)==TrackBadge::Run);
 assert(trackBadge(true,false,false,false,false)==TrackBadge::Stop);assert(trackBadge(true,true,true,false,false)==TrackBadge::Stop);
 assert(modeBadge(false,true)==ModeBadge::Unknown);assert(modeBadge(true,false)==ModeBadge::Demo);assert(modeBadge(true,true)==ModeBadge::Xpress);
 DummyTractionBackend d;TrackState ts;d.begin();assert(d.confirmedTrackState(ts)&&!ts.powerOn);d.setTrackPower(true);assert(d.confirmedTrackState(ts)&&ts.powerOn);
 for(unsigned width:{320u,480u}) {
   DisplayLayout layout{};layout.header={0,0,(uint16_t)width,120};displayStatusPanelInit(layout);
   uint8_t mac[6]{};DisplayStatusSnapshot snap{};snap.netInfoMac=mac;snap.netInfoMode=0xFF;
   snap.netBadgeState=NetBadge::Wifi;snap.trackBadgeState=TrackBadge::Stop;snap.modeBadgeState=ModeBadge::Demo;
   tft.fills.clear();displayStatusPanelUpdate(snap);
   for(auto r:tft.fills) assert(r.x>=0&&r.y>=0&&r.x+r.w<=(int)width&&r.y+r.h<=120);
   tft.fills.clear();displayStatusPanelUpdate(snap);assert(tft.fills.empty());
   snap.trackBadgeState=TrackBadge::Run;displayStatusPanelUpdate(snap);assert(tft.fills.size()==1&&tft.fills[0].y==1);
 }
 std::cout<<"selector, EEPROM, status model, TFT mock PASS for build profile "<<TRACTION_BACKEND_SELECTED<<"\n";
}
