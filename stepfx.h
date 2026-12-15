#pragma once
// Each nonzero field overrides just that control. Zero inherits the pad,
// including future edits. The disk representation uses explicit bit shifts.
static inline int stepValid(uint32_t w){
    return w<1u<<20&&(w&31)<=25&&((w>>5)&15)<=9&&((w>>9)&3)<=2&&
        ((w>>11)&7)<=5&&((w>>14)&7)<=5&&(w>>17)<=4;
}
static inline SliceFX hitFX(SliceFX f,uint32_t w){
    if(w&31)f.pitch=(int)(w&31)-13;
    if((w>>5)&15)f.filter=(int)((w>>5)&15)-5;
    if((w>>9)&3)f.reverse=((w>>9)&3)-1;
    if((w>>11)&7)f.attack=((w>>11)&7)-1;
    if((w>>14)&7)f.gate=((w>>14)&7)-1;
    if(w>>17)f.echo=(w>>17)-1;
    return f;
}
static inline uint32_t changeHit(uint32_t w,SliceFX base,SliceFX old,SliceFX f){
    // Turning a control back to the pad value releases its lock.
    #define FIELD(key,shift,mask,bias) if(f.key!=old.key)w=(w&~((uint32_t)(mask)<<(shift)))|((uint32_t)(f.key==base.key?0:f.key+(bias))<<(shift))
    FIELD(pitch,0,31,13);
    FIELD(filter,5,15,5);
    FIELD(reverse,9,3,1);
    FIELD(attack,11,7,1);
    FIELD(gate,14,7,1);
    FIELD(echo,17,7,1);
    #undef FIELD
    return w;
}
static inline int orderedPad(int j,int order){
    return order==1?15-j:order==2?(j+4)&15:order==3?j^2:j;
}
static inline int hitPad(const Project *p,int at){
    int pad=p->cuts[p->activePattern][at];
    if(!pad||!(p->grid[at/16][3]&(1u<<(at&15))))return -1;
    return orderedPad(pad-1,p->texture.order);
}
