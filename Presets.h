#pragma once
#include "Engine.h"
namespace ja {
struct FactoryPreset {
 const char* id;
 const char* category;
 const char* name;
 Values values; // Sub, 40, 160, 650, 2.5k, Air selector, Air gain, Output, Smooth, EQ in.
};
// Original JA Beats starting points; moderate boosts and initial output trim.
// The values are control positions, except output (dB) and switch values.
inline constexpr FactoryPreset factory[]={
 {"init","ALL","Init",{0,0,0,0,0,3,0,0,0,1}},
 {"v_air","VOX","Vocal Air",{-1,-.8f,-.6f,-.7f,.4f,4,2.5f,-1.5f,1,1}},
 {"v_silk","VOX","Silk Lead",{-1,-1,-.5f,.2f,.7f,3,2,-1.5f,1,1}},
 {"v_warm","VOX","Warm Voice",{-.8f,-.5f,.8f,-.7f,0,4,1.2f,-1,1,1}},
 {"v_soft","VOX","Soft Presence",{-1,-1,-.5f,-.3f,.5f,2,1.2f,-1,1,1}},
 {"v_dark","VOX","Dark Mic",{-1,-.5f,-.5f,-.5f,.9f,3,3,-2,1,1}},
 {"v_edge","VOX","Vocal Focus",{-1,-1,-.8f,.3f,1,4,1.5f,-1.5f,1,1}},
 {"i_gtr","INST","Acoustic Shine",{-1,-.6f,-.2f,-.5f,.5f,3,2,-1.5f,1,1}},
 {"i_keys","INST","Keys Clarity",{-1,-.2f,-.6f,-.3f,.5f,4,1.5f,-1,1,1}},
 {"i_str","INST","String Detail",{-1,-.5f,-.3f,-.2f,.3f,4,2,-1,1,1}},
 {"i_brass","INST","Brass Focus",{-1,-.5f,-.3f,.2f,.6f,3,1,-1,1,1}},
 {"i_elec","INST","Electric Guitar",{-1,-.5f,.5f,-.4f,.5f,4,1.2f,-1,1,1}},
 {"d_kick","DRM","Kick Weight",{.5f,1.6f,-.6f,-.8f,.6f,0,0,-2,0,1}},
 {"d_snare","DRM","Snare Snap",{-1,-.6f,.6f,-.5f,1,3,1.2f,-1.5f,0,1}},
 {"d_hat","DRM","Hat Silk",{-1,-1,-1,-.4f,-.5f,4,2,-1,1,1}},
 {"d_loop","DRM","Drum Bus Punch",{.2f,.6f,.3f,-.7f,.5f,4,1.5f,-1.5f,1,1}},
 {"d_dembow","DRM","Dembow Drums",{0,.7f,.2f,-.8f,1,3,1.5f,-2,1,1}},
 {"b_808","BASS","808 Foundation",{.5f,1.2f,-.5f,-.6f,0,0,0,-1.8f,0,1}},
 {"b_elec","BASS","Bass Definition",{-.4f,.7f,.4f,.2f,.3f,0,0,-1.4f,0,1}},
 {"b_sub","BASS","Sub Control",{-.8f,.8f,-.6f,-.7f,0,0,0,-1,0,1}},
 {"m_air","BUS","Master Air",{0,0,-.2f,-.2f,0,5,2,-.8f,1,1}},
 {"m_glue","BUS","Mix Sweetener",{0,.3f,-.2f,-.3f,.3f,4,1.5f,-.8f,1,1}},
 {"m_warm","BUS","Warm Balance",{0,.4f,.2f,-.3f,-.2f,4,.8f,-.7f,1,1}},
 {"m_open","BUS","Open Mix",{0,.2f,-.3f,-.4f,.3f,4,2.2f,-1.2f,1,1}},
 {"m_soft","BUS","Master Silk",{0,0,-.2f,-.2f,-.3f,5,2.5f,-.8f,1,1}}
};
inline constexpr int factoryCount=int(sizeof(factory)/sizeof(factory[0]));
}
