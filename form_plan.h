#ifndef FORM_PLAN_H
#define FORM_PLAN_H

static unsigned formNext(unsigned *x) {
  *x ^= *x << 13; *x ^= *x >> 17; *x ^= *x << 5; return *x;
}
static void formPlan(int style,int bpm,int minutes,unsigned seed,
                     unsigned char lengths[16],unsigned char intensity[16]) {
  static const unsigned char arc[3][3][16] = {
    {{0,1,1,2,2,3,1,0,4,4,3,3,2,2,1,0},
     {0,0,1,2,3,3,1,0,4,4,4,3,2,2,1,0},
     {0,1,2,2,3,2,1,0,3,4,4,3,2,1,1,0}},
    {{0,1,2,2,3,4,3,1,2,3,3,4,4,3,2,0},
     {0,1,2,3,4,3,2,1,2,3,4,4,3,3,1,0},
     {0,1,1,2,3,4,3,2,1,2,3,4,3,2,1,0}},
    {{0,1,1,2,2,2,3,2,2,3,2,2,1,1,1,0},
     {0,0,1,1,2,2,2,3,2,2,2,1,2,1,1,0},
     {0,1,2,1,2,3,2,2,1,2,2,1,1,1,0,0}}
  };
  static const unsigned char rank[3][16] = {
    {8,9,10,4,5,3,11,2,12,6,13,1,14,0,7,15},
    {11,12,5,10,13,4,6,9,14,3,8,2,7,1,15,0},
    {6,9,5,10,4,7,11,3,8,12,2,13,1,14,0,15}
  };
  unsigned char order[16];
  unsigned r=seed+0x9e3779b9u;
  int target=(minutes*bpm+1)/4,total,i,j,k=0,step,variant;
  if(target>256) target=256;
  variant=(int)(formNext(&r)%3u);
  step=target<64?3:4; total=target<64?16:64;
  for(i=0;i<16;i++) {
    lengths[i]=(unsigned char)(target<64?1:4);
    intensity[i]=arc[style][variant][i]; order[i]=rank[style][i];
  }
  for(i=0;i<16;i+=2) if(formNext(&r)&1u) {
    j=order[i]; order[i]=order[i+1]; order[i+1]=(unsigned char)j;
  }
  while(total+step<=target) {
    i=order[k++&15];
    if(lengths[i]+step<=16) lengths[i]=(unsigned char)(lengths[i]+step),total+=step;
  }
  for(j=15;j>=0&&total<target;j--) {
    i=order[j];
    if(lengths[i]+target-total<=16) lengths[i]=(unsigned char)(lengths[i]+target-total),total=target;
  }
}
#endif
