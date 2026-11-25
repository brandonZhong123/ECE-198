#pragma once
#include <stdint.h>
// Normalized 10-bit units; R4 thresholds = 1400 and 1550.
// Signal cycles only, not full/partial form classification.
struct YRepCounter {
 // Five recent samples feed a median filter to reject isolated spikes.
 float filtered=0, history[5]={};
 bool initialized=false,armed=false,moving=false,highPending=false,lowPending=false;
 uint32_t highSince=0,lowSince=0,started=0,reps=0;
 uint8_t index=0;
 // Separate departure/return thresholds prevent noise causing repeated counts.
 static constexpr float LOW=350.0f, HIGH=387.5f;
 void reset(){*this=YRepCounter();}
 bool update(float y,uint32_t now){
  // Seed the filter from the first sample rather than a false zero reading.
  if(!initialized){for(uint8_t i=0;i<5;++i)history[i]=y;filtered=y;initialized=true;}
  history[index]=y;index=(index+1)%5;
  float sorted[5];for(uint8_t i=0;i<5;++i)sorted[i]=history[i];
  // Sort a small local copy; sorted[2] is the median.
  for(uint8_t i=1;i<5;++i){float v=sorted[i];int8_t j=i-1;
   while(j>=0 && sorted[j]>v){sorted[j+1]=sorted[j];--j;}sorted[j+1]=v;}
  // Exponential smoothing: equal weight to median and previous output.
  filtered+=0.5f*(sorted[2]-filtered);
  // Abandon a motion that has not returned within ten seconds.
  if(moving && now-started>10000){moving=armed=highPending=lowPending=false;}
  // A stable high reading arms the detector or completes an active cycle.
  if(filtered>=HIGH){
   lowPending=false;
   if(!highPending){highSince=now;highPending=true;}
   if(now-highSince>=100){bool counted=moving && now-started>=500;
    // Count only on return, and reject cycles shorter than half a second.
    moving=false;armed=true;if(counted){++reps;return true;}}
  }else{
   highPending=false;
   // Require 100 ms below LOW before accepting a departure.
   if(filtered<=LOW && armed && !moving){
    if(!lowPending){lowSince=now;lowPending=true;}
    if(now-lowSince>=100){moving=true;armed=false;started=now;lowPending=false;}
   }else lowPending=false;
  }
  return false;
 }
};
