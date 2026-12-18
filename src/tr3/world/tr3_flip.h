/* TestTriggers 421b3f..421c5d. Requests are combined and applied after
   the entire action list, so subsequent actions observe the old map. */
static int tr3_flip_request(unsigned *state,int flipped,int op,int type,unsigned flags){
 if(op==3){
  if(*state&0x100)return 0;
  if(type==2)*state^=flags&0x3e00;else *state|=flags&0x3e00;
  if((*state&0x3e00)==0x3e00){if(flags&0x100)*state|=0x100;return !flipped;}
  return flipped;
 }
 return (*state&0x3e00)==0x3e00 && (op==4?!flipped:op==5?flipped:0);
}
