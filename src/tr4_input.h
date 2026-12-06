#ifndef TR4_INPUT_H
#define TR4_INPUT_H
/* Root EXE default DIK table 4b2bac; key aliases 4776c0; input assembly
   47794d..477b6e and movement combinations 477e53..477eb7.
   Physical scan codes preserve punctuation and keypad identity across layouts. */
static int tr4g_scan_down(const unsigned char keys[256],unsigned scan){
 int down=keys[scan];if(scan==54)down|=keys[42];else if(scan==42)down|=keys[54];else if(scan==184)down|=keys[56];else if(scan==56)down|=keys[184];else if(scan==157)down|=keys[29];else if(scan==29)down|=keys[157];return down;
}
static int tr4g_control_down(const unsigned char keys[256],const unsigned char custom[18],unsigned row){
 static const unsigned char defaults[]={200,208,203,205,52,53,54,184,157,57,51,82,207,1,211,209,25,28};
 if(custom){
  unsigned scan=custom[row];if(keys[scan])return 1;
  /* 4776fd returns immediately for a modifier, even when its alias is up. */
  if(scan==54||scan==42||scan==184||scan==56||scan==157||scan==29)return tr4g_scan_down(keys,scan)!=0;
  for(unsigned k=0;k<18;k++)if(custom[k]==defaults[row])return 0;
 }
 return tr4g_scan_down(keys,defaults[row])!=0;
}
static unsigned tr4g_bound_input(const unsigned char keys[256],const unsigned char custom[18]){
 static const unsigned bits[]={1,2,4,8,0x20000000,0x40000000,128,16,0x100040,32,0x80000,512,4096,256,132,136,8192,0x100000};
 unsigned input=0;
 for(unsigned j=0;j<18;j++)if(tr4g_control_down(keys,custom,j))input|=bits[j];
 if((input&128)&&!(input&3)){if(input&4)input=(input&~4u)|1024;else if(input&8)input=(input&~8u)|2048;}
 if((input&3)==3)input|=4096;
 if((input&12)==12)input&=~12u;
 return input;
}
static inline unsigned tr4g_default_input(const unsigned char keys[256]){return tr4g_bound_input(keys,0);}
#endif
