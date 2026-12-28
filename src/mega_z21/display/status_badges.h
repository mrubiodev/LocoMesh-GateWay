#ifndef STATUS_BADGES_H
#define STATUS_BADGES_H
#include <stdint.h>
enum class NetBadge:uint8_t { Unknown, Wifi, Hotspot };
enum class TrackBadge:uint8_t { Unknown, Stop, Run };
enum class ModeBadge:uint8_t { Unknown, Demo, Xpress };
inline NetBadge netBadge(bool synced,bool degraded,uint8_t mode,uint32_t ip) {
  if(!synced || degraded || ip==0) return NetBadge::Unknown;
  return mode==0?NetBadge::Wifi:mode==1?NetBadge::Hotspot:NetBadge::Unknown;
}
inline TrackBadge trackBadge(bool confirmed,bool power,bool stopped,bool fault,bool programming) {
  if(!confirmed) return TrackBadge::Unknown;
  return !power || stopped || fault || programming ? TrackBadge::Stop : TrackBadge::Run;
}
inline ModeBadge modeBadge(bool ready,bool xpress) {
  return !ready?ModeBadge::Unknown:xpress?ModeBadge::Xpress:ModeBadge::Demo;
}
inline const char* badgeLabel(NetBadge b) { return b==NetBadge::Wifi?"WIFI":b==NetBadge::Hotspot?"AP":"RED ?"; }
inline const char* badgeLabel(TrackBadge b) { return b==TrackBadge::Run?"RUN":b==TrackBadge::Stop?"STOP":"VIA ?"; }
inline const char* badgeLabel(ModeBadge b) { return b==ModeBadge::Xpress?"XPRESS":b==ModeBadge::Demo?"DEMO":"MODO ?"; }
#endif
