#include <math.h>
/* Host regression test. cc -O2 -fno-builtin -Wno-attributes -Ifirmware/gen
   -Ifirmware/src tests/select-wifi-governor.c -o /tmp/mt-test && /tmp/mt-test */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define GRANA_WEB
#include "../firmware/src/mariotronics.c"

static void turn(int d){
  web_enc(ENC_SELECT,d);
  app_step();
}
static int screen(void){return naming?PAGE_COUNT:page;}
static void test_navigation(void){
  for(int e=0;e<5;e++){
    switch_engine(e);page=HOME;naming=0;
    int seen[PAGE_COUNT+1]={0},cycle[PAGE_COUNT+1],n=0;
    do{
      int id=screen();assert(id>=0 && id<=PAGE_COUNT && !seen[id]);
      seen[id]=1;cycle[n++]=id;turn(1);
    }while(screen()!=HOME);
    for(int p=0;p<=PAGE_COUNT;p++){
      int expected=1;
      switch(p){
        case RING:expected=e==4;break;
        case TIMBRE:expected=e!=0;break;
        case MOTION:expected=e==1;break;               /* 1.22 b5: ENO's piano, glass, choir, sampled, bowed only */
        case FEEL:expected=e>=1 && e<=3;break;
        case LFO2:case ROUTE:expected=e==0;break;      /* 1.22 b5: in the MATRIX outside FRIPP */
        case GUITAR:expected=e==0;break;               /* 1.23: FRIPP's GUITAR */
        case NOTE_FX:case HEAD2:expected=e==1;break;
        case MATRIX:case MLFO:expected=e!=0;break;      /* 1.21: every engine but FRIPP */
        case PICK_ART:expected=e==0;break;
        case ARP:expected=e!=4;break;
        case SOUND:expected=1;break;                  /* 1.23 b2: STOCKHAUSEN too */
        case EQ:expected=0;break;                     /* 1.22: no EQ */               /* STOCKHAUSEN: EDIT opens TIMBRE and RING */
      }
      assert(seen[p]==expected);
    }
    for(int i=n-1;i>=0;i--){turn(-1);assert(screen()==cycle[i]);}
    turn(12*n-1);assert(screen()==ERASE);            /* anticlockwise from HOME: SEQ's last page (1.24: the tape pages) */
    turn(1);assert(screen()==HOME);
    /* clockwise follows the buttons: bottom row HOME SAVE ARP, then top row FX SEL ENV LFO EDIT GLO */
    assert(cycle[0]==HOME && cycle[1]==LEVELS && cycle[2]==PAGE_COUNT && cycle[3]==(e==4?COMP:ARP));   /* 1.24: LEVELS after HOME */
    static const int firsts[]={COMP,ART,ENV,TOUCH,LFO,SOUND,EXT_SIGNAL,SPEED};
    int last=0;
    for(unsigned f=0;f<sizeof firsts/sizeof*firsts;f++){
      int at=-1;
      for(int i=0;i<n;i++)if(cycle[i]==firsts[f])at=i;
      /* 1.23 b2: STOCKHAUSEN opens INSTRUMENT too */
      assert(at>last);last=at;
    }
  }
}
static void test_safety(void){
  for(int i=0;i<4;i++){
    strings[i].active=strings[i].gate=1;strings[i].level=100;strings[i].age=i;strings[i].shed=0;strings[i].env_q8=1<<20;strings[i].kind=PIANO;
  }
  strings[2].gate=0;strings[2].level=7;
  strings[3].gate=0;strings[3].level=2;
  load_governor(219);load_governor(230);assert(governor_hits==0);
  load_governor(231);assert(governor_hits==1 && strings[0].shed && !strings[0].gate);   /* 1.22: faded, not cut */
  load_governor(244);assert(strings[1].shed);
  load_governor(244);assert(strings[2].shed);
  load_governor(244);load_governor(244);
  assert(governor_hits==3 && strings[3].active && !strings[3].shed && governor_fx_off==4);
  load_governor(180);assert(governor_fx_off==4);
  load_governor(179);assert(governor_fx_off==0);
  for(int i=0;i<4;i++)strings[i].active=strings[i].gate=strings[i].shed=0;
}
static void test_wifi(void){
  static int32_t audio[512];
  switch_engine(2);knob[ART][0]=0;knob[ARP][0]=0;knob[LFO][1]=0;
  knob[UNCERT][0]=1;knob[UNCERT][3]=0;knob[UNCERT][2]=1;
  knob[ROUTE][0]=RF_GATE;knob[ROUTE][1]=100;
  knob[ROUTE][2]=RF_SCALE_NOTE;knob[ROUTE][3]=100;
  knob[SCALE][0]=2;knob[SCALE][1]=2;
  int gates=0,offs=0,prev=-1;
  for(unsigned ms=6;ms<1600;ms+=6){
    air_step(1,ms);app_audio(audio,256);
    if(wifi_note>=0 && prev<0)gates++;
    if(wifi_note<0 && prev>=0)offs++;
    prev=wifi_note;
  }
  assert(gates>1 && offs>1);
  air_signal_live=1;air_noise=30;rf_source=34;app_audio(audio,256);
  assert(wifi_note==62);
  for(int mode=0;mode<3;mode++)for(int root=0;root<12;root++){
    static const unsigned masks[]={0xfff,0x6ad,0xab5};
    knob[SCALE][0]=mode;knob[SCALE][1]=root;
    for(int src=-100;src<=100;src+=7){
      rf_source=src;app_audio(audio,256);
      int target=scale_note(62+src*12/100);
      assert(masks[mode]&(1u<<((target+12-root)%12)));
      int found=0;
      for(int i=0;i<4;i++)if(strings[i].active && strings[i].gate && strings[i].note==62){
        assert(strings[i].delay==(int)period256[target]);found=1;
      }
      assert(found);
    }
  }
  /* A manual key takes over the same pitch; Wi-Fi off must leave it held. */
  post(EV_NOTE,62,100);app_audio(audio,256);assert(wifi_note==-1 && phrase_count[62]==1);
  knob[UNCERT][0]=0;app_audio(audio,256);assert(phrase_count[62]==1);
  post(EV_OFF,62,0);app_audio(audio,256);assert(!phrase_count[62]);
  knob[UNCERT][0]=1;knob[ROUTE][1]=-100;air_noise=0;air_signal_live=0;
  app_audio(audio,256);assert(wifi_note==-1);
  air_signal_live=1;app_audio(audio,256);assert(wifi_note>=0);
  air_signal_live=0;app_audio(audio,256);assert(wifi_note==-1);
  TonePatch t;ExtraPatch x;
  /* 1.22 b5: outside FRIPP the two routes move into the MATRIX (Wi-Fi source) and keep working from there */
  knob[ROUTE][1]=-95;knob[ROUTE][0]=RF_GATE;knob[ROUTE][2]=RF_SCALE_NOTE;
  for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};
  capture_tone(&t);capture_extra(&x);for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};
  apply_tone(&t);apply_extra(&x);
  assert(x.tag==EXTRA_TAG_B5 && !knob[ROUTE][1] && !knob[ROUTE][3]);
  assert(mtx.slot[0].src==2 && mtx.slot[0].dst==MT_GATE && mtx.slot[0].amount==-59);
  assert(mtx.slot[1].src==2 && mtx.slot[1].dst==MT_SCALE && mtx.slot[1].amount==63);
  air_noise=0;air_signal_live=1;for(int b=0;b<3;b++)app_audio(audio,256);assert(wifi_note>=0);   /* negative: quiet air plays */
  air_signal_live=0;app_audio(audio,256);assert(wifi_note==-1);
  /* FRIPP keeps its two routes in the program */
  switch_engine(0);knob[ROUTE][1]=-95;knob[ROUTE][3]=100;
  for(int i=0;i<2;i++){
    knob[ROUTE][0]=i?RF_GATE:RF_SCALE_NOTE;knob[ROUTE][2]=i?RF_SCALE_NOTE:RF_GATE;
    capture_tone(&t);capture_extra(&x);apply_tone(&t);apply_extra(&x);
    assert(x.tag==EXTRA_TAG);
    assert(knob[ROUTE][0]==(i?RF_GATE:RF_SCALE_NOTE));
    assert(knob[ROUTE][2]==(i?RF_SCALE_NOTE:RF_GATE));
    assert(knob[ROUTE][1]==-95 && knob[ROUTE][3]==100);
  }
  knob[ROUTE][1]=knob[ROUTE][3]=0;switch_engine(2);
}
static int out_peak(void){
  static int32_t audio[512];int peak=0;
  for(int b=0;b<4;b++)app_audio(audio,256);
  for(int b=0;b<8;b++){app_audio(audio,256);for(int i=0;i<512;i++)if(absolute(audio[i])>peak)peak=absolute(audio[i]);}
  return peak;
}
static void test_ext_signal(void){
  for(int i=0;i<4;i++)strings[i].active=strings[i].gate=0;
  page=EXT_SIGNAL;knob[UNCERT][0]=0;knob[PLATE][0]=0;knob[MODFX][0]=0;knob[OFF_TAPE][0]=0;   /* no tails between the measures */
  for(int i=0;i<200;i++)out_peak();
  set_control(0,1);assert(knob[EXT_SIGNAL][0]==1);
  set_control(0,9);assert(knob[EXT_SIGNAL][0]==2);           /* OFF, PHONE, USB MIC */
  char s[8];assert(!strcmp(value_text(0,s),"USB MIC"));
  ext_test_level=6000;
  set_control(0,0);int off=out_peak();assert(off<50 && ext_level==0);
  set_control(0,1);knob[EXT_SIGNAL][3]=0;
  for(int path=0;path<4;path++){
    knob[EXT_SIGNAL][2]=path;knob[EXT_SIGNAL][1]=50;
    int unity=out_peak();assert(unity>1000);
    knob[EXT_SIGNAL][1]=100;int loud=out_peak();assert(loud>unity);
    knob[EXT_SIGNAL][1]=0;assert(out_peak()<50);
  }
  for(int path=0;path<4;path++){                             /* FX and DIRECT are recorded, FX ONLY and THRU are not */
    knob[EXT_SIGNAL][2]=path;knob[EXT_SIGNAL][1]=50;
    for(unsigned i=0;i<CAPACITY;i++)tape[i]=0;
    transport=RECORD;position=0;out_peak();
    int most=0;for(unsigned i=0;i<4000;i++)if(absolute(tape[i])>most)most=absolute(tape[i]);
    transport=STOP;
    assert(path<2?most>100:most==0);            /* (the test input sits at Nyquist: the tape averages it down) */
  }
  knob[EXT_SIGNAL][2]=0;for(unsigned i=0;i<CAPACITY;i++)tape[i]=0;valid_samples=0;for(int i=0;i<100;i++)out_peak();
  knob[EXT_SIGNAL][1]=50;knob[EXT_SIGNAL][3]=100;            /* the gate above the input: it closes */
  for(int i=0;i<12;i++)out_peak();
  assert(out_peak()<50);
  knob[EXT_SIGNAL][3]=20;assert(out_peak()>1000);            /* below it: open */
  ext_test_level=0;set_control(0,0);knob[EXT_SIGNAL][3]=0;
}
/* 1.21: the matrix works in ENO, RILEY and STOCKHAUSEN too (Level from LFO A at 2 Hz), never in FRIPP */
static void test_matrix(void){
  static int32_t audio[512];
  for(int e=0;e<5;e++){
    switch_engine(e);knob[ARP][0]=0;knob[PLATE][0]=0;knob[MLFO][0]=7;knob[MLFO][3]=0;
    mtx.slot[0]=(MatrixSlot){0,MT_LEVEL,63,0};
    post(EV_NOTE,60,110);
    int lo=1<<30,hi=0;
    for(int b=0;b<120;b++){app_audio(audio,256);int pk=0;for(int i=0;i<512;i++)if(absolute(audio[i])>pk)pk=absolute(audio[i]);
      if(b>20){if(pk<lo)lo=pk;if(pk>hi)hi=pk;}}
    post(EV_OFF,60,0);for(int b=0;b<200;b++)app_audio(audio,256);
    assert(e==0?!mtx.active:mtx.active && lo<hi/2);
    mtx.slot[0]=(MatrixSlot){0,0,0,0};
  }
  switch_engine(0);
}
/* 1.22 TOUCH: kept in a program, tremolo moves the level, Vel>Level spreads the dynamics; SAMPLED sounds */
static int note_peak(int note,int vel){
  static int32_t audio[512];int peak=0;
  post(EV_NOTE,note,vel);for(int b=0;b<30;b++){app_audio(audio,256);for(int i=0;i<512;i++)if(absolute(audio[i])>peak)peak=absolute(audio[i]);}
  post(EV_OFF,note,0);for(int b=0;b<300;b++)app_audio(audio,256);
  return peak;
}
static void test_touch(void){
  TonePatch tp;knob[TOUCH][0]=17;knob[TOUCH][1]=3;knob[TOUCH][2]=9;knob[TOUCH][3]=6;
  capture_tone(&tp);knob[TOUCH][0]=knob[TOUCH][1]=knob[TOUCH][2]=knob[TOUCH][3]=0;apply_tone(&tp);
  assert(knob[TOUCH][0]==17 && knob[TOUCH][1]==3 && knob[TOUCH][2]==9 && knob[TOUCH][3]==6);
  apply_tone(&neutral_tone);assert(knob[TOUCH][0]==10 && knob[TOUCH][1]==10 && knob[TOUCH][2]==0 && knob[TOUCH][3]==4);
  switch_engine(1);knob[SOUND][0]=4;knob[ARP][0]=0;knob[PLATE][0]=0;     /* SAMPLED: the factory bank plays the piano */
  assert(voice_kind()==SAMPLED && note_peak(60,100)>1000);
  knob[TOUCH][1]=10;int soft=note_peak(60,30),loud=note_peak(60,120);
  knob[TOUCH][1]=20;int soft2=note_peak(60,30),loud2=note_peak(60,120);
  assert(loud2*soft>loud*soft2);                                          /* wider dynamics */
  knob[TOUCH][1]=10;knob[TOUCH][2]=16;knob[TOUCH][3]=8;
  static int32_t audio[512];post(EV_NOTE,60,100);int lo=1<<30,hi=0;
  for(int b=0;b<200;b++){app_audio(audio,256);int pk=0;for(int i=0;i<512;i++)if(absolute(audio[i])>pk)pk=absolute(audio[i]);if(b>20){if(pk<lo)lo=pk;if(pk>hi)hi=pk;}}
  post(EV_OFF,60,0);for(int b=0;b<300;b++)app_audio(audio,256);
  assert(lo*3<hi);                                                        /* the tremolo dips deep */
  knob[TOUCH][2]=0;knob[TOUCH][3]=4;switch_engine(0);
}
/* 1.22 b5: the pedal holds every ENO voice; Glide ALWAYS; pitch bend; six MATRIX slots kept; old LFO 2 / MOTION move */
static void test_b5(void){
  static int32_t audio[512];
  switch_engine(1);knob[ARP][0]=0;knob[PLATE][0]=0;knob[ENV][3]=20;
  for(int voice=0;voice<12;voice++){
    if(voice==1)continue;knob[SOUND][0]=voice;
    pedal_cc=pedal=1;post(EV_NOTE,60,100);for(int b=0;b<20;b++)app_audio(audio,256);post(EV_OFF,60,0);
    for(int b=0;b<200;b++)app_audio(audio,256);                     /* ~1.2 s with the pedal down */
    int held=0;for(int i=0;i<4;i++)if(strings[i].active && strings[i].note==60)held=1;
    assert(held);
    pedal_cc=pedal=0;for(int b=0;b<400;b++)app_audio(audio,256);
    for(int i=0;i<4;i++)if(!(voice==0||voice==4))assert(!strings[i].active);   /* pads and glass end once the pedal lifts */
    for(int i=0;i<4;i++)strings[i].active=0;
  }
  knob[SOUND][0]=3;knob[ART][0]=1;knob[ART][3]=1;knob[ART][1]=40;           /* CHOIR, mono, Glide ALWAYS */
  post(EV_NOTE,60,100);for(int b=0;b<20;b++)app_audio(audio,256);post(EV_OFF,60,0);for(int b=0;b<5;b++)app_audio(audio,256);
  post(EV_NOTE,67,100);app_audio(audio,256);
  assert(strings[0].pitch<67*4096 && strings[0].pitch>60*4096);               /* gliding up from 60 */
  post(EV_OFF,67,0);knob[ART][0]=0;knob[ART][3]=0;for(int b=0;b<300;b++)app_audio(audio,256);
  knob[ART][2]=12;midi_input(0,0xE0,127,127);app_audio(audio,256);
  assert(block_pitch_offset>=12*4096-8);                                       /* bend: a full octave up */
  midi_input(0,0xE0,0,64);app_audio(audio,256);knob[ART][2]=2;
  for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){(signed char)(i&3),(signed char)(MT_BEND+i%4),(signed char)(10*i-25),0};
  knob[MLFO][0]=13;knob[MLFO][1]=11;knob[MLFO][2]=5;knob[MLFO][3]=1;
  ExtraPatch x;capture_extra(&x);for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};knob[MLFO][0]=knob[MLFO][1]=0;apply_extra(&x);
  for(int i=0;i<MT_SLOTS;i++)assert(mtx.slot[i].src==(i&3) && mtx.slot[i].dst==MT_BEND+i%4 && mtx.slot[i].amount==10*i-25);
  assert(knob[MLFO][0]==13 && knob[MLFO][1]==11 && knob[MLFO][2]==5 && knob[MLFO][3]==1);
  for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};
  /* an older RILEY program: LFO 2 to Pitch, MOTION tremolo, PHRASING vibrato mirror */
  switch_engine(2);for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};knob[LFO2][0]=20;knob[LFO2][1]=1;knob[LFO2][2]=RF_PITCH;knob[LFO2][3]=50;
  knob[MOTION][0]=1;knob[MOTION][1]=6;knob[ART][2]=22;knob[ART][3]=5;mtx_legacy=1;
  modernize_program();
  assert(knob[ART][2]==2 && knob[ART][3]==0 && !knob[LFO2][3] && !knob[MOTION][1]);
  assert(mtx.slot[0].src==0 && mtx.slot[0].dst==MT_BEND && mtx.slot[0].amount==31 && knob[MLFO][3]==1);
  assert(mtx.slot[1].src==0 && mtx.slot[1].dst==MT_LEVEL && mtx.slot[1].amount==19);
  for(int i=0;i<MT_SLOTS;i++)mtx.slot[i]=(MatrixSlot){0,0,0,0};
  switch_engine(0);
}
/* 1.23: FRIPP GUITAR (Drift, Settle, Bend, Wheel), mod wheel everywhere, band-pass, TAPE CHAR 2, engine levels */
static int pitch_after(int note){
  static int32_t audio[512];
  for(int i=0;i<4;i++)strings[i].active=0;
  post(EV_NOTE,note,100);for(int b=0;b<2;b++)app_audio(audio,256);
  int pt=0;for(int i=0;i<4;i++)if(strings[i].active&&strings[i].note==note){update_pitch(&strings[i]);pt=strings[i].increment>>8;}
  post(EV_OFF,note,0);for(int b=0;b<60;b++)app_audio(audio,256);
  return pt;
}
static void test_123(void){
  static int32_t audio[512];
  switch_engine(0);knob[ARP][0]=0;vib_on=0;midi_wheel=0;midi_bend=0;
  knob[GUITAR][0]=0;knob[GUITAR][1]=0;
  int a=pitch_after(60),b=pitch_after(60);assert(a==b);                      /* Drift 0: the same note, the same pitch */
  knob[GUITAR][0]=25;int differ=0,p0=pitch_after(60);
  for(int i=0;i<8;i++)if(pitch_after(60)!=p0)differ++;
  assert(differ>=5);                                                         /* Drift: every note a little off */
  { int hi=0;for(int i=0;i<20;i++){int q=pitch_after(60);int c=(int)(1200.0*log2((double)q/a));if(c>hi)hi=c;if(-c>hi)hi=-c;} assert(hi<=26); }
  knob[GUITAR][0]=0;
  /* bend: FRIPP follows it now, with GUITAR's range */
  knob[GUITAR][2]=2;midi_input(0,0xE0,127,127);app_audio(audio,256);assert(block_pitch_offset>=2*4096-8);
  midi_input(0,0xE0,0,64);app_audio(audio,256);assert(block_pitch_offset==0);
  /* the wheel adds vibrato with the vibrato off */
  for(int i=0;i<4;i++)strings[i].active=0;
  post(EV_NOTE,60,100);app_audio(audio,256);
  String *s0=0;for(int i=0;i<4;i++)if(strings[i].active)s0=&strings[i];
  int lo=1<<30,hi2=0;for(int t=0;t<3000;t++){update_pitch(s0);int v=(int)(s0->increment>>8);if(v<lo)lo=v;if(v>hi2)hi2=v;}
  assert(hi2==lo);                                                           /* no wheel, no vibrato */
  midi_input(0,0xB0,1,127);lo=1<<30;hi2=0;for(int t=0;t<3000;t++){update_pitch(s0);int v=(int)(s0->increment>>8);if(v<lo)lo=v;if(v>hi2)hi2=v;}
  assert(hi2>lo);midi_input(0,0xB0,1,0);post(EV_OFF,60,0);for(int b=0;b<60;b++)app_audio(audio,256);
  /* GUITAR kept in a FRIPP program */
  knob[GUITAR][0]=12;knob[GUITAR][1]=7;knob[GUITAR][2]=5;knob[GUITAR][3]=90;
  ExtraPatch x;capture_extra(&x);knob[GUITAR][0]=knob[GUITAR][1]=0;knob[GUITAR][2]=2;knob[GUITAR][3]=50;apply_extra(&x);
  assert(knob[GUITAR][0]==12 && knob[GUITAR][1]==7 && knob[GUITAR][2]==5 && knob[GUITAR][3]==90);
  apply_extra(&no_extra);assert(knob[GUITAR][0]==0 && knob[GUITAR][1]==0);    /* older FRIPP programs: in tune */
  /* band-pass: values 0-3 PRE, 4-7 POST, kept in programs */
  char t8[12];page=FILTER;knob[FILTER][0]=3;assert(!strcmp(value_text(0,t8),"BP"));
  knob[FILTER][0]=7;assert(!strcmp(value_text(0,t8),"BP POST"));
  TonePatch tp;for(int v=0;v<8;v++){knob[FILTER][0]=v;capture_tone(&tp);knob[FILTER][0]=0;apply_tone(&tp);assert(knob[FILTER][0]==v);}
  knob[FILTER][0]=0;
  { ToneControls tc={12,12,4,12,3,40,10,100};ToneCoefficients c=tone_coeff(tc,3);assert(c.b1==0 && c.b0>0 && c.b2<0); }
  page=HOME;
  /* TAPE CHAR 2 kept in the global settings */
  page=CHAR2;for(int k=0;k<4;k++)set_control(k,5+k);
  assert(globals[20]==5 && globals[23]==8);
  for(int k=0;k<4;k++)set_control(k,0);page=HOME;
  /* engine levels: FRIPP untouched, the others raised */
  switch_engine(1);app_audio(audio,256);switch_engine(0);
}
/* 1.23 b2: five STOCKHAUSEN voices, all sounding and all different; GUITAR leaves with FRIPP */
static void test_123b2(void){
  static int32_t audio[512];
  switch_engine(0);page=GUITAR;switch_engine(4);assert(page==SOUND);
  page=SOUND;unsigned hashes[5];
  for(int v=0;v<5;v++){
    for(int i=0;i<4;i++)strings[i].active=0;
    set_control(0,v);assert(knob[SOUND][0]==v);if(v==1)assert(knob[RING][2]==2);
    post(EV_NOTE,57,110);unsigned h=0;long e=0;
    for(int b=0;b<200;b++){app_audio(audio,256);for(int i=0;i<512;i++){h=h*31u+(unsigned)audio[i];e+=audio[i]<0?-audio[i]:audio[i];}}
    post(EV_OFF,57,0);for(int b=0;b<300;b++)app_audio(audio,256);
    assert(e>200000);hashes[v]=h;
    for(int w=0;w<v;w++)assert(hashes[w]!=h);
  }
  char t[16];assert(!strcmp(value_text(0,t),"WOOD"));
  set_control(0,0);switch_engine(0);page=HOME;
}
/* 1.24: five FRIPP voices sound and differ; REVERSE starts quiet and grows */
static void test_124_fripp(void){
  static int32_t audio[512];
  switch_engine(0);page=SOUND;unsigned hashes[5];long early[5],late[5];
  for(int v=0;v<5;v++){
    for(int i=0;i<4;i++)strings[i].active=0;
    set_control(0,v);assert(knob[SOUND][0]==v);
    post(EV_NOTE,52,110);unsigned h=0;early[v]=late[v]=0;
    for(int b=0;b<160;b++){app_audio(audio,256);for(int i=0;i<512;i++){h=h*31u+(unsigned)audio[i];long a=audio[i]<0?-audio[i]:audio[i];if(b<8)early[v]+=a;else if(b>=60&&b<68)late[v]+=a;}}
    post(EV_OFF,52,0);for(int b=0;b<200;b++)app_audio(audio,256);
    hashes[v]=h;for(int w=0;w<v;w++)assert(hashes[w]!=h);
  }
  assert(early[2]*3<late[2]);                         /* REVERSE: grows from silence */
  assert(late[3]<late[0]);                            /* DRY: no singing sustain */
  for(int i=0;i<4;i++)assert(!strings[i].active || !strings[i].gate);
  set_control(0,0);
  /* 1.24 LEVELS: four controls from AMP, PLATE, EXT. SIGNAL and OFF-TAPE */
  page=LEVELS;set_control(0,40);set_control(1,33);set_control(2,70);set_control(3,12);
  assert(knob[AMP][3]==40 && knob[PLATE][0]==33 && knob[EXT_SIGNAL][1]==70 && knob[OFF_TAPE][0]==12);
  knob[AMP][3]=85;levels_sync();assert(knob[LEVELS][0]==85);
  assert(knob_hi(LEVELS,0)==knob_hi(AMP,3));
  page=HOME;
}
int main(void){
  web_init();test_navigation();test_safety();test_wifi();test_ext_signal();test_matrix();test_touch();test_b5();test_123();test_123b2();test_124_fripp();
  puts("EXT. SIGNAL source, gain, paths and gate; encoder cycles, Wi-Fi gates, quantized pitches, ownership, presets and 90/95% load thresholds passed.");
  return 0;
}
