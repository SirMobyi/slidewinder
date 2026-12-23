#pragma once
enum{P_HARP,P_ATTACK,P_RELEASE,P_BREATH,P_SCOOP,P_HANDS,P_VIB,P_RATE,P_REEDS,P_MIC,P_ECHO,P_ROOM,P_VOLUME,P_SLIDE,P_LEGATO,P_MOD,P_BEND,P_SUSTAIN,P_COUNT};
struct PInfo{const char*name;const char*unit;float def;int steps;bool hidden;};
static const PInfo PI[P_COUNT]={{"Harp","",0,1,0},{"Attack","ms",.08f,0,0},{"Release","ms",.22f,0,0},{"Breath","%",.25f,0,0},{"Scoop","%",.12f,0,0},
{"Hands","%",.15f,0,0},{"Vibrato","%",.25f,0,0},{"Rate","Hz",.5f,0,0},{"Double reed","%",0,0,0},{"Mic drive","%",0,0,0},{"Echo","%",0,0,0},{"Room","%",.25f,0,0},{"Volume","dB",.75f,0,0},
{"Slide","",0,1,0},{"Legato","",0,1,0},{"Mod Wheel","",0,0,1},{"Pitch Bend","",.5f,0,1},{"Sustain Pedal","",0,1,1}};
