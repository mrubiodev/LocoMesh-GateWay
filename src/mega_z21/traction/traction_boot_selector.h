#ifndef TRACTION_BOOT_SELECTOR_H
#define TRACTION_BOOT_SELECTOR_H
#include <stdint.h>
#include "traction_config.h"

enum class TractionMode : uint8_t { Dummy = 0, XpressNet = 1 };
inline bool validMode(TractionMode mode) { return mode == TractionMode::Dummy || mode == TractionMode::XpressNet; }
inline const char* tractionModeName(TractionMode mode) { return mode == TractionMode::XpressNet ? "XpressNet" : "DEMO"; }

struct TractionModeRecord {
  uint8_t marker, version, mode, check;
  static TractionModeRecord encode(TractionMode mode) {
    uint8_t v=static_cast<uint8_t>(mode);
    return {0xB6,1,v,static_cast<uint8_t>(0xB6 ^ 1 ^ v ^ 0xFF)};
  }
  bool valid() const { return marker==0xB6 && version==1 && mode<=1 && check==static_cast<uint8_t>(marker ^ version ^ mode ^ 0xFF); }
  TractionMode decode() const { return valid()?static_cast<TractionMode>(mode):TractionMode::Dummy; }
};
// Mega EEPROM 0..1 hold serial; separate 16..19. Commit marker last.
static constexpr int TRACTION_MODE_EEPROM_ADDR=16;
template<class Store> TractionModeRecord readMode(Store& s) {
  return {s.read(16),s.read(17),s.read(18),s.read(19)};
}
template<class Store> bool saveMode(Store& s, TractionMode mode) {
  if (!validMode(mode)) return false;
  auto old=readMode(s);
  if(old.valid() && old.decode()==mode) return true;
  auto r=TractionModeRecord::encode(mode);
  s.update(16,0); if(s.read(16)!=0) return false;
  s.update(17,r.version); s.update(18,r.mode); s.update(19,r.check); s.update(16,r.marker);
  auto result=readMode(s); return result.valid() && result.decode()==mode;
}
class TractionBootSelector {
public:
  enum class Stage:uint8_t { Window, Choosing, Confirming, SavePending, AwaitReset, SaveFailed, Ready };
  void begin(uint32_t now, TractionModeRecord record, bool encoder) {
    stored_=encoder?record.decode():TractionMode::Dummy; proposed_=stored_; since_=now;
    stage_=encoder?Stage::Window:Stage::Ready;
  }
  Stage stage() const { return stage_; }
  TractionMode proposedMode() const { return proposed_; }
  TractionMode modeForBoot() const { return stage_==Stage::Ready?stored_:TractionMode::Dummy; }
  void poll(uint32_t now,long delta,bool press) {
    uint32_t elapsed=now-since_;
    switch(stage_) {
      case Stage::Window:
        if(elapsed>=5000) stage_=Stage::Ready;
        else if(press && delta==0) { stage_=Stage::Choosing; since_=now; }
        break;
      case Stage::Choosing:
      case Stage::Confirming:
        if(elapsed>=30000) { stored_=TractionMode::Dummy; stage_=Stage::Ready; break; }
        if(delta!=0) { proposed_=delta>0?TractionMode::XpressNet:TractionMode::Dummy; stage_=Stage::Choosing; since_=now; break; }
        if(press) { stage_=stage_==Stage::Choosing?Stage::Confirming:Stage::SavePending; since_=now; }
        break;
      default: break;
    }
  }
  void completeSave(bool ok) { if(stage_==Stage::SavePending) stage_=ok?Stage::AwaitReset:Stage::SaveFailed; }
  void cancelToDummy() { stored_=TractionMode::Dummy; stage_=Stage::Ready; }
private:
  Stage stage_=Stage::Window;
  TractionMode stored_=TractionMode::Dummy, proposed_=TractionMode::Dummy;
  uint32_t since_=0;
};
#endif
