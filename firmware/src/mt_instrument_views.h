#include "mt_ext_signal.h"
static void ext_signal_view(void){
  panel_text(120,4,"EXT. SIGNAL",gold,190,95);
  unsigned run=0;
  for(int row=0;row<EXT_ART_H;row++){
    uint16_t *dst=&cv_px[(32+row)*240+(240-EXT_ART_W)/2];
    for(int col=0;col<EXT_ART_W;){
      unsigned r=ext_art_rle[run++],len=(r&31u)+1u;
      uint16_t color=swap16(ext_ink[r>>5]);
      for(unsigned j=0;j<len;j++)dst[col++]=color;
    }
  }
  /* 1.21: what the USB port does, the device or the stream, and the input's level after GAIN and GATE */
  const char *what,*detail;uint32_t hz;int live;
  ext_status(&what,&detail,&hz,&live);
  panel_text(120,106,what,live?gold:silver,230,95);
  char line[40];int n=0;
  for(const char *c=detail;*c && n<26;)line[n++]=*c++;
  if(live){const char *r=hz==48000?"  48 kHz":"  44.1 kHz";while(*r && n<38)line[n++]=*r++;}
  line[n]=0;
  panel_text(120,121,n?line:knob[EXT_SIGNAL][0]==2?"powered hub: the FM-1 gives no power":"",metal,230,0);
  int bar=bound(ext_level*200/32767,0,200);
  cv_rect(20,138,200,4,ink);cv_rect(20,138,bar,4,ext_level>29000?RGB(230,80,60):gold);
}
/* All drawing coordinates are in the upper 240 x 146 instrument window. */
static void dot_at(int x,int y,int radius,uint16_t color){
  for(int dy=-radius;dy<=radius;dy++){
    int dx=radius;
    while(dx*dx+dy*dy>radius*radius)dx--;
    cv_rect(x-dx,y+dy,2*dx+1,1,color);
  }
}
#include "mt_faces.h"
static void photo_region(int face,int x,int y,int width,int height){
  for(int row=0;row<height;row++)for(int col=0;col<width;col++){
    int src=(row*104/height)*240+col*240/width;
    unsigned index=(faces[face][src>>1]>>((src&1)*4))&15;    /* 1.21: 16 colours, dithered */
    cv_px[(y+row)*240+x+col]=swap16(face_palettes[face][index]);
  }
}
static void vintage_knob(int x,int y,int position,int range){
  for(int row=0;row<37;row++)for(int col=0;col<37;col++)
    cv_pset(x+col-18,y+row-18,knob_cap[row*37+col]);
  unsigned angle=0xa0000000u+(0xc0000000u/256)*(range?position*256/range:0);
  int dx=sinus(angle),dy=-sinus(angle+0x40000000u);
  for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){
    int along=i*dx+j*dy,side=absolute(i*dy-j*dx);
    if(along<380 || along>1450 || side>=145)continue;
    int alpha=bound(180-side,0,128);
    uint16_t bg=knob_cap[(j+18)*37+i+18];
    int red=((bg>>11)*(128-alpha)+30*alpha)>>7;
    int green=(((bg>>5)&63)*(128-alpha)+56*alpha)>>7;
    int blue=((bg&31)*(128-alpha)+22*alpha)>>7;
    cv_pset(x+i,y+j,(red<<11)|(green<<5)|blue);
  }
}
static void fretboard(void){
  static const int open[]={64,59,55,50,45,40};
  lettering(78,2,mode_names[knob[SCALE][0]],silver,0);
  lettering(151,2,"ROOT",silver,0);
  lettering(190,2,tonic_names[knob[SCALE][1]],gold,0);
  cv_rect(32,26,202,90,RGB(61,40,32));
  for(int f=0;f<=12;f++)cv_rect(32+16*f,26,f?1:3,90,metal);
  for(int i=0;i<6;i++){
    int y=32+i*15;
    lettering(10,y-8,tonic_names[open[i]%12],silver,0);
    cv_line(19,y,233,y,i>2?gold:silver);
    for(int f=0;f<=12;f++){
      int note=open[i]+f;
      if(scale_note(note)==note)dot_at(f?26+16*f:23,y,note%12==knob[SCALE][1]?5:3,note%12==knob[SCALE][1]?gold:silver);
    }
  }
  static const int markers[]={3,5,7,9,12};
  for(int j=0;j<5;j++){int f=markers[j];char n[5];number(n,f);lettering(26+16*f,119,n,silver,0);}
}
static void modular_deck(unsigned clock){
  cv_rect(7,20,148,102,RGB(93,66,43));cv_rect(11,23,140,96,metal);
  for(int m=0;m<7;m++){
    int x=13+m*20;
    cv_rect(x,25,18,91,ink);
    for(int j=0;j<6;j++){
      cv_rect(x+2,29+3*j,14,1,metal);
      cv_rect(x+3+2*((m+j)%5),28+3*j,2,3,j&1?gold:silver);
    }
    for(int j=0;j<6;j++){
      int cx=x+5+(j&1)*8,cy=57+(j/2)*10;
      dot_at(cx,cy,3,metal);dot_at(cx,cy,2,RGB(28,31,30));
      cv_line(cx,cy,cx+((j+m)%3-1),cy-2,silver);
    }
    for(int j=0;j<7;j++){cv_rect(x+2,91+j*3,14,1,metal);cv_rect(x+2+2*((m+2*j)%6),90+j*3,3,2,j%3?silver:gold);}
  }
  cv_rect(160,23,75,95,RGB(92,65,41));cv_rect(163,26,69,89,metal);
  photo_region(5,10,23,142,96);
  for(int k=0;k<2;k++){
    int x=181+32*k,y=49;dot_at(x,y,15,silver);dot_at(x,y,12,ink);
    for(int a=0;a<3;a++){unsigned phase=clock*65536u+a*1431655765u;
      cv_line(x,y,x+sinus(phase)*12/128,y+sinus(phase+0x40000000u)*12/128,silver);}
    dot_at(x,y,3,gold);
  }
  cv_line(168,56,179,74,gold);cv_line(179,74,216,74,gold);cv_line(216,74,228,56,gold);
  for(int i=0;i<2;i++){int x=168+i*29;cv_rect(x,82,27,11,ink);cv_rect(x+1,83,25,8,RGB(214,185,130));cv_line(x+13,90,x+5+bound(vu_out/1200,0,15),84,ink);}
  for(int i=0;i<5;i++)cv_rect(171+11*i,96,7,9,silver);
  lettering(81,123,"ARP 2500",gold,0);lettering(198,123,"TAPE",silver,0);
}
static void pattern_view(void){
  static const unsigned char paths[][8]={{0,1,2,3,4,5,6,7},{0,1,2,3,2,1,0,1},{0,2,1,3,1,4,2,5},{0,3,1,4,2,5,1,3}};
  static unsigned glow[8];                       /* each step fades after it plays */
  int mode=knob[ARP][0], now=mode && phrase_size?(int)((phrase_step+7)&7):-1;
  lettering(120,9,patterns[mode],mode?gold:silver,0);
  cv_rect(14,112,212,1,RGB(40,42,38));
  for(int i=0;i<8;i++){
    int h=8+9*paths[bound(mode-1,0,3)][i], x=19+26*i;
    if(i==now)glow[i]=255;else if(glow[i]>12)glow[i]-=12;else glow[i]=0;
    unsigned g=glow[i];
    uint16_t body=RGB(60+(247-60)*g/255,62+(187-62)*g/255,58+(88-58)*g/255);
    if(!mode){cv_rect(x,112-h,18,1,metal);cv_rect(x,112-h,1,h,metal);cv_rect(x+17,112-h,1,h,metal);continue;}
    if(g>200)cv_rect(x-2,110-h,22,h+2,RGB(90,66,30));
    cv_rect(x,112-h,18,h,body);
    cv_rect(x,112-h,18,2,g?RGB(255,226,160):silver);
    disc(x+9,121,2,i==now?gold:RGB(50,52,48));
  }
}
/* ARP FEEL: the eight steps as they will fall in time. */
static void feel_view(void){
  int swing=knob[FEEL][0],accent=knob[FEEL][1],repeats=knob[FEEL][3],human=knob[FEEL][2];
  int now=knob[ARP][0] && phrase_size?(int)((phrase_step+7)&7):-1;
  lettering(120,4,"ARP FEEL",gold,0);
  cv_rect(14,104,212,1,RGB(40,42,38));
  int x=16;
  for(int i=0;i<8;i++){
    int w=26*(100+((i&1)?-swing:swing))/100;
    int acc=accent==1?(i==0||i==3||i==6):accent==2?!(i&3):accent==3?!(i&1):0;
    int h=acc?62:36, jitter=human?(int)((unsigned)(i*2654435761u)>>27)%(1+human/12)-human/24:0;
    uint16_t c=i==now?gold:acc?RGB(196,170,120):metal;
    int sub=(w-3)/repeats;
    for(int r=0;r<repeats;r++)cv_rect(x+jitter+r*sub+1,104-h+r*4,sub-2>1?sub-2:1,h-r*4,r?RGB(110,100,80):c);
    x+=w;
  }
  lettering(120,116,swing?"SWUNG PAIRS":"STRAIGHT",silver,0);
}
static void route_bar(int y,int target,int amount,int live){
  char s[24];const char *name=rf_target_name(target);
  lettering(-18,y,name,silver,0);
  s[0]=amount<0?'-':'+';number(s+1,absolute(amount));lettering(-196,y,s,amount?gold:metal,0);
  cv_rect(18,y+24,204,2,metal);cv_rect(119,y+20,2,10,silver);
  int a=target==RF_GATE ? (wifi_gate_previous?100:0) : bound(live,-100,100);
  if(a>0)cv_rect(120,y+21,a,8,gold);else if(a<0)cv_rect(120+a,y+21,-a,8,gold);
}
static void route_view(void){
  lettering(120,4,"WI-FI MODULATION",gold,0);
  route_bar(32,knob[ROUTE][0],knob[ROUTE][1],rf_amount);
  route_bar(78,knob[ROUTE][2],knob[ROUTE][3],rf_amount2);
  const char *status=!knob[UNCERT][0]?"SOURCE OFF":"TWO ROUTES";
  char note_label[20]="GATE ON  ";
  if(knob[UNCERT][0] && wifi_depth(RF_GATE)){
    status=air_signal_live?"GATE OFF":"WAITING FOR RF";
    int base=wifi_note;
    if(base>=0){
      int note=block_note_quantize?scale_note(bound(base+block_note_offset,0,127)):base;
      note=bound(note+knob[SCALE][2],0,127);
      const char *name=tonic_names[note%12];unsigned at=9;
      while(*name)note_label[at++]=*name++;
      number(note_label+at,note/12-1);
      status=note_label;
    }
  }
  lettering(120,124,status,silver,0);
}
/* LFO 2: one cycle of the chosen shape, the moving point, and where it goes. */
static int lfo2_shape_at(int shape,unsigned ph){
  switch(shape){
    case 1:return ph<0x80000000u?(int)(ph>>23)-128:383-(int)(ph>>23);
    case 2:return (int)(ph>>24)-128;
    case 3:return 127-(int)(ph>>24);
    case 4:return ph<0x80000000u?120:-120;
    case 5:case 6:return (int)((ph>>29)*2654435761u>>24)-128;
    default:return sinus(ph);
  }
}
static void lfo2_view(void){
  lettering(120,4,"LFO 2",gold,0);
  int shape=knob[LFO2][1],depth=knob[LFO2][3],prev=0;
  cv_rect(16,66,208,1,RGB(40,42,38));
  for(int x=0;x<=208;x+=2){
    int y=66-lfo2_shape_at(shape,(unsigned)x*20648881u)*34/127;
    if(x)aa_line((14+x)*16,prev*16,(16+x)*16,y*16,22,depth?silver:metal);
    prev=y;
  }
  int at=(int)(lfo2_phase>>24)*208/256;
  aa_disc((16+at)*16,(66-lfo2_wave*34/127)*16,5*16,gold,256);
  char s[16];s[0]=depth<0?'-':'+';number(s+1,absolute(depth));
  lettering(-18,116,rf_target_name(knob[LFO2][2]),silver,0);
  lettering(-186,116,s,depth?gold:metal,0);
}
/* ENSEMBLE: the moving delay taps, or the phaser's notches, drawn as they sweep. */
static void modfx_view(void){
  static const char *const titles[]={"ENSEMBLE OFF","STRING ENSEMBLE","CHORUS","PHASER","FLANGER"};
  int post=knob[MODFX][0]>4,type=post?knob[MODFX][0]-4:knob[MODFX][0],depth=knob[MODFX][2];
  lettering(120,4,titles[type],type?gold:silver,0);
  unsigned ph=modfx.phase;
  int voices=type==1?3:type==2||type==4?2:type==3?4:0;
  for(int v=0;v<voices;v++){
    unsigned offset=type==1?(unsigned)v*0x55555555u:type==3?(unsigned)v*0x40000000u:(unsigned)v*0x80000000u;
    int prev=0;
    for(int x=0;x<=208;x+=2){
      int y=68+sinus((unsigned)x*41297762u+ph*(type==3?1u:2u)+offset)*(type==3?10:18)*depth/(127*100)+(v-voices/2)*(type==3?14:8);
      if(x)aa_line((14+x)*16,prev*16,(16+x)*16,y*16,v?16:24,v?RGB(150,128,90):gold);
      prev=y;
    }
  }
  if(!type)lettering(120,64,"TURN K1 TO CHOOSE",metal,0);
  lettering(120,120,!type?"OFF":post?"POST  /  AFTER THE TAPE":"PRE  /  BEFORE THE TAPE",silver,0);
}
/* RING MOD (STOCKHAUSEN): carrier, modulator and their product. */
static void ring_view(void){
  static const unsigned short ratio_q8[]={128,192,256,320,384,512,640,768,950};
  static const char *const excite[]={"STRIKE","BOW","SCRAPE"};
  lettering(120,4,"RING MODULATOR",gold,0);
  int amount=knob[RING][0],py=0,pm=0,pp=0;
  for(int x=0;x<=208;x+=2){
    unsigned a=(unsigned)x*41297762u,b=(unsigned)((unsigned long long)a*ratio_q8[knob[RING][1]]>>8);
    int c=sinus(a),m=sinus(b),y1=40-c*12/127,y2=74-m*12/127,y3=110-(c*(8-amount)+c*m/127*amount)/8*14/127;
    if(x){aa_line((14+x)*16,py*16,(16+x)*16,y1*16,16,metal);aa_line((14+x)*16,pm*16,(16+x)*16,y2*16,16,RGB(150,128,90));
          aa_line((14+x)*16,pp*16,(16+x)*16,y3*16,24,amount?gold:silver);}
    py=y1;pm=y2;pp=y3;
  }
  lettering(120,128,excite[knob[RING][2]],silver,0);
}
/* MATRIX (RADIGUE): the four routings, the selected one lit, each with its live value. */
static void matrix_view(void){
  lettering(120,4,"MODULATION MATRIX",gold,0);
  for(int i=0;i<MT_SLOTS;i++){                   /* 1.22 b5: six rows */
    const MatrixSlot *m=&mtx.slot[i];
    int y=24+i*17,sel=knob[MATRIX][0]==i,on=m->dst && m->amount;
    uint16_t c=sel?gold:on?silver:metal;
    char t[4]={(char)('1'+i),0};
    lettering(16,y,t,c,0);
    lettering(62,y,on||sel?mtx_src_name[m->src&3]:"-",c,0);
    lettering(150,y,mtx_dst_name[bound(m->dst,0,MT_COUNT-1)],c,0);
    int live=on?mtx.voice[0][(int)m->dst]:0;
    cv_rect(196,y+7,36,2,metal);
    if(on){int w=live*16/127;cv_rect(w<0?214+w:214,y+4,w<0?-w:w+1,8,sel?gold:RGB(150,128,90));}
  }
}
/* MATRIX LFO: LFO A and LFO B as traces, and the four voices placed by Spread. */
static void mlfo_view(void){
  lettering(120,4,"MATRIX LFO",gold,0);
  int tri=knob[MLFO][3],spread=knob[MLFO][2],la=0,lb=0;
  for(int x=0;x<=200;x+=2){
    unsigned ph=(unsigned)x*21474836u+mtx.phase_a;
    int a=tri?(ph<0x80000000u?(int)(ph>>23)-128:383-(int)(ph>>23)):sinus(ph);
    int ya=50-a*16/127,yb=100-(sinus((unsigned)x*9000000u+mtx.phase_b)+sinus((unsigned)x*23000000u+mtx.phase_b*3u)/2)*12/190;
    if(x){aa_line((18+x)*16,la*16,(20+x)*16,ya*16,24,gold);aa_line((18+x)*16,lb*16,(20+x)*16,yb*16,20,RGB(150,128,90));}
    la=ya;lb=yb;
  }
  for(int v=0;v<4;v++){
    unsigned pa=mtx.phase_a+(unsigned)(spread*v)*0x10000000u;
    int a=tri?(pa<0x80000000u?(int)(pa>>23)-128:383-(int)(pa>>23)):sinus(pa);
    aa_disc((24+v*8)*16,(50-a*16/127)*16,3*16,silver,256);
  }
  lettering(120,128,"A  SINE / TRI      B  RANDOM",silver,0);
}
static void instrument_diagram(void){
  int kind=voice_kind(),a=knob[TIMBRE][0],b=knob[TIMBRE][1];
  if(page==HEAD2 || page==NOTE_FX){
    int back=page==NOTE_FX && knob[NOTE_FX][0];
    lettering(120,10,page==HEAD2?"SECOND PLAYBACK HEAD":back?"REVERSE NOTE":"FORWARD NOTE",gold,0);
    cv_line(18,100,222,100,metal);
    if(page==HEAD2){
      for(int i=0;i<2;i++){cv_rect(55+100*i,50,26,42,!i||knob[HEAD2][0]?silver:metal);cv_rect(65+100*i,70,5,29,ink);}
    }else for(int i=0;i<90;i++){int x=back?211-2*i:28+2*i;int h=(88-i)*(10+absolute(sinus(i*117000000u)))/240;cv_line(x,85-h,x,85+h,gold);}
    return;
  }
  if(kind>=ABYSS && kind<=UMBRA){                /* 1.20: the dark pads, slow bands of colour under the title */
    static const char *const titles[]={"ABYSS","NOCTURNE","UMBRA"};
    static const uint16_t tint[3][3]={{RGB(18,30,52),RGB(34,58,96),RGB(86,120,170)},{RGB(36,22,44),RGB(70,42,86),RGB(150,104,160)},{RGB(30,26,20),RGB(66,54,36),RGB(176,140,90)}};
    int i=kind-ABYSS,c=knob[TIMBRE][2];
    lettering(120,6,titles[i],gold,0);
    for(int band=0;band<3;band++){
      int last=0;
      for(int x=0;x<216;x+=2){
        unsigned ph=(unsigned)x*(16000000u+band*9000000u)+fm1_ms*(unsigned)(3000+band*1700+c*900);
        int y=72+band*12-sinus(ph)*(10+a*2-band*3)/127-sinus(ph*3u+fm1_ms*1100u)*(b+2)/127;
        if(x){aa_line((10+x)*16,last*16,(12+x)*16,y*16,band==2?20:36,tint[i][band]);}
        last=y;
      }
    }
    lettering(70,119,timbre_labels[kind-PIANO][0],silver,0);lettering(172,119,timbre_labels[kind-PIANO][1],silver,0);
    return;
  }
  if(kind==PIANO || kind==BRIGHT || (kind>=EVENING && kind<=TIDAL)){
    static const char *const titles[]={"ACOUSTIC PIANO","EVENING GLASS","DUSK CHOIR","TIDAL HAZE"};
    int face=kind>=EVENING?1+kind-EVENING:0;
    panel_text(-7,2,kind==BRIGHT?"BRIGHT PIANO":titles[face],RGB(237,236,228),226,95);
    photo_region(face,0,27,240,104);
    if(kind<=BRIGHT){
      int level=0; for(int i=0;i<4;i++)if(strings[i].active && strings[i].kind<=BRIGHT)level+=strings[i].level/4096;
      if(level)for(int x=104,last=72;x<229;x++){
        int y=72-(x-104)/8+sinus((unsigned)x*120000000u+fm1_ms*9000000u)*bound(level,0,10)/400;
        if(x>104)cv_line(x-1,last,x,y,RGB(218,163,96));
        last=y;
      }
    }else{
      int last=137;
      for(int x=0;x<216;x++){
        unsigned ph=(unsigned)x*(43000000u+a*3000000u);
        int y=137-(sinus(ph)+sinus(ph+fm1_ms*(unsigned)(10000+a*30000)))*(b+2)/420;
        if(kind==DUSK)y=138-absolute(sinus(ph+(unsigned)a*93000000u))*(4+b)/160;
        if(kind==TIDAL)y=136-(sinus(ph)*b+sinus(ph*17u+fm1_ms*1900000u)*a)/300;
        if(x)cv_line(11+x,last,12+x,y,gold);
        last=y;
      }
    }
    return;
  }
  lettering(120,6,kind>=BEATING?drones[kind-BEATING]:kind>=ORGAN?riley_voices[kind-ORGAN]:ambient_voices[kind-PIANO],gold,0);
  if(kind==ORGAN || kind==REED_ORGAN){
    photo_region(4,0,31,240,82);
    for(int i=0;i<2;i++){
      int x=68+104*i,y=37+7*(i?b:a);
      cv_rect(x-14,34,28,74,RGB(48,34,19));cv_rect(x-6,34,12,74,ink);
      cv_rect(x-16,y+2,32,14,metal);cv_rect(x-15,y,30,12,RGB(48,44,34));cv_rect(x-2,y,3,12,gold);
    }
  }else if(kind==HARMONIUM || kind==REED){
    for(int i=0;i<12;i++){int x=24+i*(9+a)+sinus(fm1_ms*600000u)*(strings[0].active?2:0)*i/1536;cv_line(x,92,x+4,46-b,silver);cv_line(x+4,46-b,x+8,92,gold);}
  }else if(kind==PIANO || kind==BRIGHT || kind==SAMPLED){
    for(int i=0;i<7;i++){int x=30+i*27;cv_line(x,94,x+15,52-a,silver);dot_at(x+15,49-a,4+b/3,gold);cv_line(x,38,x+20,38+i,metal);}
  }else{
    int last=78;
    for(int x=0;x<197;x++){unsigned ph=(unsigned)x*60000000u;if(kind>=BEATING)ph+=fm1_ms*80000u;int y=78-(sinus(ph)*5+sinus(ph*2u)*(a-4)+sinus(kind>=BEATING?ph+fm1_ms*(unsigned)(a+1)*17000u:ph*3u)*b/2)/32;
      if(x)cv_line(21+x,last,22+x,y,silver);last=y;}
  }
  lettering(70,119,timbre_labels[kind-PIANO][0],silver,0);lettering(172,119,timbre_labels[kind-PIANO][1],silver,0);
}

static void motion_view(void){
  int kind=voice_kind(),rate=knob[MOTION][0],depth=knob[MOTION][1];
  lettering(120,8,motion_titles[kind-PIANO],gold,0);
  for(int x=0,last=81;x<196;x++){
    unsigned phase=(unsigned)x*(21000000u<<rate);
    int y=81-sinus(phase)*depth/(kind<=BRIGHT?28+x/3:28);
    if(x)cv_line(21+x,last,22+x,y,gold);
    last=y;
  }
  lettering(120,120,kind<=BRIGHT?"BODY RESPONSE":"MODULATION",silver,0);
}

static void air_display(void){
  static int needle;
  lettering(120,2,"FIELD RECEIVER",gold,0);
  uint16_t face=RGB(214,190,138), print=RGB(70,52,30);
  cv_rect(16,24,208,74,face);cv_rect(16,24,208,1,RGB(240,226,190));cv_rect(16,97,208,1,RGB(150,128,88));
  int target=air_level*256+(rnd()&255)*air_noise/2;     /* ballistics: quick rise, slow fall */
  needle+=(target-needle)/(target>needle?3:9);
  for(int i=0;i<=20;i++){                               /* arc scale, -45..+45 degrees */
    unsigned a=0xE0000000u+(unsigned)i*0x03333333u;
    int s=sinus(a),c=sinus(a+0x40000000u),r0=i%5?58:52;
    cv_line(120+s*r0/127,96-c*r0/127,120+s*64/127,96-c*64/127,i>=16?RGB(170,50,30):print);
  }
  { unsigned a=0xE0000000u+(unsigned)(bound(needle/256,0,255))*0x00404040u;
    int s=sinus(a),c=sinus(a+0x40000000u);
    cv_line(120,96,120+s*66/127,96-c*66/127,RGB(150,40,24)); }
  cv_rect(16,88,208,10,RGB(58,44,30));cv_rect(16,88,208,1,RGB(120,96,64));
  lettering(40,26,"RF",print,0);
  for(int ch=1;ch<=13;ch++){                            /* activity per channel, the scanner's place */
    if(air_heat[ch]>0)air_heat[ch]-=1;
    int h=bound(air_heat[ch]*16/60,0,16),x=22+15*(ch-1);
    cv_rect(x,117-h,11,h,ch==(int)air_channel?gold:metal);
    cv_rect(x,118,11,1,RGB(40,42,38));
    if(ch==(int)air_channel)cv_rect(x+3,120,5,2,gold);
  }
  char status[20];
  if(air_started<0)lettering(120,126,"NO RF CALIBRATION",silver,0);
  else if(air_pick>=0 && air_pick<(int)air_count){
    AirStation *s=&air_stations[air_pick];
    lettering(90,126,s->name[0]?s->name:"HIDDEN",silver,0);
    if(fm1_ms-s->last>3000)lettering(190,126,"LOST",silver,0);
    else {status[0]='-';number(status+1,-s->dbm);lettering(190,126,status,gold,0);}
  }else lettering(120,126,air_frozen?"FROZEN":"SCANNING",silver,0);
}
/* 1.22 TOUCH: how velocity shapes tone and level (left), the tremolo (right) */
static void touch_view(void){
  int vt=knob[TOUCH][0],vl=knob[TOUCH][1],depth=knob[TOUCH][2],rate=knob[TOUCH][3];
  lettering(120,4,"TOUCH  /  EVERY ENGINE",silver,0);
  cv_rect(14,30,96,86,RGB(18,24,22));cv_rect(130,30,96,86,RGB(18,24,22));
  for(int x=0;x<95;x++){                         /* velocity 1-127 across: level (gold), tone (silver) */
    int vel=1+x*126/94;
    int g=bound(256+(vl-10)*(vel-100)*256/1270,32,512);
    int lvl=bound(vel*g/256,0,140), tone=bound(16+vel*vt/20,16,140);
    cv_rect(15+x,114-lvl*80/140,1,2,gold);cv_rect(15+x,114-tone*80/140,1,1,silver);
  }
  lettering(62,120,"VELOCITY",metal,0);
  static const unsigned char hz[]={1,2,3,4,5,6,7,8,10};
  for(int x=0;x<95;x++){
    unsigned ph=(unsigned)(x*hz[bound(rate,0,8)])*45210000u+fm1_ms*400000u*hz[bound(rate,0,8)];
    int g=256-depth*(127+sinus(ph))/16;
    cv_rect(131+x,114-g*80/256,1,2,depth?gold:metal);
  }
  lettering(178,120,depth?"TREMOLO":"TREMOLO OFF",metal,0);
}

/* 1.23 GUITAR (FRIPP): where each note lands around the true pitch, and the settle at the pluck */
static void guitar_view(void){
  int drift=knob[GUITAR][0],settle=knob[GUITAR][1];
  lettering(120,4,"GUITAR  /  FRIPP",silver,0);
  cv_rect(14,30,212,44,RGB(18,24,22));
  cv_rect(119,32,2,40,metal);                     /* the true pitch */
  static unsigned seed=12345u;unsigned r=seed;
  for(int i=0;i<12;i++){r=r*1103515245u+12345u;int c=drift?(int)((r>>16)%(unsigned)(2*drift+1))-drift:0;
    cv_rect(119+c*4,36+i*3,3,3,gold);}             /* twelve notes, 4 px per cent */
  if((fm1_ms&2047u)<16u)seed+=7919u;
  lettering(120,78,drift?"EVERY NOTE A LITTLE OFF":"IN TUNE",metal,0);
  for(int x=0;x<96;x++){int y=settle?settle*20*(96-x)/(96*20):0;cv_rect(70+x,114-y,1,2,settle?gold:metal);}
  lettering(120,120,settle?"SETTLES AFTER THE PICK":"NO SETTLE",metal,0);
}
/* 1.23 TAPE CHAR 2: the low end of the tape (loss per pass, head bump), hiss and dropouts */
static void char2_view(void){
  int lf=knob[CHAR2][0],bump=knob[CHAR2][1],hiss=knob[CHAR2][2],drop=knob[CHAR2][3];
  lettering(120,4,"TAPE CHARACTER 2",silver,0);
  cv_rect(14,28,212,60,RGB(18,24,22));
  for(int x=0;x<210;x++){                          /* response from 20 Hz (left) to 20 kHz (right), log */
    int f=x*30/209;                                 /* 0..30 ~ 20 Hz .. 20 kHz in thirds of an octave */
    int y=0;
    if(lf){int fc=lf*6;int fhz=20<<(f/3);y-=fhz<fc?(fc-fhz)*24/(fc+1):0;}
    if(bump){int d=f-6;if(d<0)d=-d;y+=d<4?bump*(4-d)/10:0;}
    cv_rect(15+x,58-bound(y,-28,28),1,2,(lf||bump)?gold:metal);
  }
  lettering(64,92,"LOW END",metal,0);
  for(int i=0;i<hiss*3;i++){unsigned r=(unsigned)i*2654435761u+fm1_ms*40503u;cv_rect(132+(int)(r%94u),100+(int)((r>>8)%14u),1,1,silver);}
  for(int x=0;x<94;x++){int g=drop && ((x*7+(int)(fm1_ms/40))%97)<drop/3+1?6:0;cv_rect(132+x,114+g,1,2,drop?gold:metal);}
  lettering(178,120,"HISS  DROPOUT",metal,0);
}

/* 1.24 LEVELS: four faders, the instrument, the plate, the USB input and the OFF-TAPE echo */
static void levels_view(void){
  static const char *const name[4]={"INSTR","PLATE","EXT","OFF-TAPE"};
  lettering(120,4,"LEVELS",silver,0);
  for(int k=0;k<4;k++){
    int x=30+k*60,v=knob[LEVELS][k],h=v*80/100;
    cv_rect(x-3,30,6,82,RGB(28,30,28));
    cv_rect(x-3,112-h,6,h,k?RGB(150,128,90):gold);
    cv_rect(x-12,108-h,24,5,silver);
    lettering(x,116,name[k],metal,0);
  }
}
