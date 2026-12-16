static void sweepLoad(Engine *e,Project *p,int tick){
    for(int l=0;l<4;l++)padHit(e,p,l,0);
    for(int j=0;j<4;j++)auditionDegree(e,p,(tick+2*j)%7);
}
static void checkSweep(void){
    Project base,p,q;
    starter(&base);base.bpm=160;base.swing=62;base.bars=4;base.mute=0;
    for(int l=0;l<4;l++)for(int w=0;w<4;w++)
        base.grid[l][w]=base.accent[l][w]=0xffff;
    for(int mode=0;mode<4;mode++){
        p=q=base;resetEngine(&a);resetEngine(&b);
        assert(!b.sweep.down&&!b.sweep.wet&&!b.sweep.mode);
        b.sweep.mode=mode;b.sweep.x=83;b.sweep.y=74;b.sweep.down=1;
        double sig=0,diff=0;
        for(int tick=0;tick<128;tick++){
            if(tick%4==0){sweepLoad(&a,&p,tick);sweepLoad(&b,&q,tick);}
            render(&a,&p,other,256);render(&b,&q,block,256);
            for(int i=0;i<512;i++){
                double s=other[i],d=block[i]-s;
                sig+=s*s;diff+=d*d;
            }
        }
        assert(sig>0&&diff>sig*4e-4&&b.sweep.wet>.99f);
        b.sweep.down=0;
        run(&a,&p,SR);run(&b,&q,SR);
        assert(!b.sweep.wet&&a.step==b.step&&a.remaining==b.remaining);
        render(&a,&p,other,1024);render(&b,&q,block,1024);
        assert(!memcmp(block,other,sizeof block)&&!memcmp(&p,&q,sizeof p));
        p=q=base;resetEngine(&a);resetEngine(&b);
        a.sweep=(Sweep){.mode=mode,.x=83,.y=74,.down=1};b.sweep=a.sweep;
        for(int tick=0;tick<16;tick++){
            sweepLoad(&a,&p,tick);sweepLoad(&b,&q,tick);
            render(&a,&p,other,256);render(&b,&q,block,256);
            assert(!memcmp(other,block,512*sizeof(int16_t)));
        }
        assert(!memcmp(&p,&base,sizeof p));
        // Rapid pad change lands within two hardware blocks.
        a.sweep.mode=(mode+1)%4;
        run(&a,&p,512);
        assert(a.sweep.active==a.sweep.mode&&a.sweep.down&&a.sweep.wet>.4f);
    }
    puts("PASS four live Sweep modes under dense attacks, exact dry return, no transport or project drift");
}
