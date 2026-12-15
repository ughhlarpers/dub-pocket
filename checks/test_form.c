#include <assert.h>
#include "form_plan.h"

static int peak(const unsigned char *x,int lo,int hi) {
  int i,p=0;
  for(i=lo;i<=hi;i++) if(x[i]>p) p=x[i];
  return p;
}
static void check(int style,int bpm,int minutes,unsigned seed) {
  unsigned char a[18],v[18],*l=a+1,*in=v+1;
  int i,sum=0,bad=0,target=(minutes*bpm+1)/4,d;
  a[0]=a[17]=v[0]=v[17]=0xa5;
  formPlan(style,bpm,minutes,seed,l,in);
  assert(a[0]==0xa5&&a[17]==0xa5&&v[0]==0xa5&&v[17]==0xa5);
  if(target>256) target=256;
  for(i=0;i<16;i++) {
    assert(l[i]>=1&&l[i]<=16&&in[i]<=4);
    sum+=l[i]; bad+=l[i]%4!=0;
  }
  assert(sum==target&&bad<=(target<64?4:1));
  if(target>=64&&target%4==0) assert(bad==0);
  if(style==0) {
    assert(in[0]<=1&&in[7]==0&&in[15]<=1);
    assert(peak(in,0,7)<=3&&peak(in,8,11)==4);
  } else if(style==1) {
    assert(peak(in,0,7)==4&&peak(in,8,15)==4);
    assert(in[7]<=2&&in[8]<=2&&in[15]==0);
  } else {
    assert(peak(in,0,15)==3&&in[0]==0&&in[15]==0);
    for(i=1;i<16;i++) {
      d=(int)in[i]-in[i-1]; assert(d>=-1&&d<=1);
    }
  }
}
int main(void) {
  unsigned char a[16],b[16],c[16],d[16];
  int style,bpm,minutes,seed,i,varied;
  for(style=0;style<3;style++) for(bpm=70;bpm<=180;bpm++)
    for(minutes=3;minutes<=6;minutes++) for(seed=0;seed<16;seed++)
      check(style,bpm,minutes,(unsigned)seed);
  for(style=0;style<3;style++) {
    formPlan(style,120,4,0,a,b); varied=0;
    for(seed=1;seed<32;seed++) {
      formPlan(style,120,4,(unsigned)seed,c,d);
      for(i=0;i<16;i++) if(a[i]!=c[i]||b[i]!=d[i]) varied=1;
    }
    assert(varied);
  }
  return 0;
}
