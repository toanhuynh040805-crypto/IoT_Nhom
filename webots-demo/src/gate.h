#pragma once
#include <stdint.h>
// Counting is committed only after both beams clear after the second beam.
struct Gate {
  enum Phase { CLEAR, FIRST_A, FIRST_B, SECOND_A, SECOND_B, BLOCKED };
  Phase phase=BLOCKED;
  uint32_t started=0;
  bool firstCleared=false;
  int in=0,out=0,maximum=3;
  int current() const {return in-out;}
  void armAgain(){phase=BLOCKED;}
  void reset(){in=out=0;armAgain();}
  // result: +1 IN, -1 OUT, 0 no event
  int step(bool a,bool b,uint32_t now,uint32_t timeout) {
    if(phase!=CLEAR && phase!=BLOCKED && now-started>timeout) phase=BLOCKED;
    switch(phase){
      case BLOCKED: if(!a&&!b)phase=CLEAR;break;
      case CLEAR:
        if(a&&b)phase=BLOCKED;
        else if(a){phase=FIRST_A;started=now;firstCleared=false;}
        else if(b){phase=FIRST_B;started=now;firstCleared=false;}
        break;
      case FIRST_A:
        if(firstCleared&&a){phase=BLOCKED;break;}
        if(b)phase=SECOND_B;else if(!a)firstCleared=true;break;
      case FIRST_B:
        if(firstCleared&&b){phase=BLOCKED;break;}
        if(a)phase=SECOND_A;else if(!b)firstCleared=true;break;
      case SECOND_B:
        if(a&&!b){phase=BLOCKED;break;}
        if(!a&&!b){phase=CLEAR;++in;return 1;}break;
      case SECOND_A:
        if(b&&!a){phase=BLOCKED;break;}
        if(!a&&!b){phase=CLEAR;if(current()>0){++out;return -1;}}break;
    }
    return 0;
  }
  const char* name() const {
    switch(phase){case CLEAR:return "CLEAR";case FIRST_A:return "A_FIRST";case FIRST_B:return "B_FIRST";case SECOND_A:return "EXIT_A";case SECOND_B:return "EXIT_B";default:return "WAIT_CLEAR";}
  }
};
