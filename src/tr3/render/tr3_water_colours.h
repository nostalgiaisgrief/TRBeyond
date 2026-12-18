/* Underwater RGB555 channel maps extracted from both CLUT banks in the owned
   PS1 levels. Applied to PC texels; no PS1 assets are needed at runtime.
   Original loader 69334..69534; palette selection 8b16c. */
static const unsigned char tr3_water_colours[][3][32]={
 {
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18},
  {0,0,1,2,3,4,4,5,6,7,8,8,9,10,11,12,12,13,14,15,16,16,17,18,19,20,20,21,22,23,24,24},
  {0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13,14,14,15}
 },
 {
  {0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13,14,14,15},
  {0,0,1,2,3,4,4,5,6,7,8,8,9,10,11,12,12,13,14,15,16,16,17,18,19,20,20,21,22,23,24,24},
  {0,0,1,2,3,4,4,5,6,7,8,8,9,10,11,12,12,13,14,15,16,16,17,18,19,20,20,21,22,23,24,24}
 },
 {
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31},
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31},
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31}
 },
 {
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18},
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18},
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18}
 },
 {
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18},
  {0,0,1,1,2,3,3,4,4,5,6,6,7,7,8,9,9,10,10,11,12,12,13,13,14,15,15,16,16,17,18,18},
  {0,0,0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3,4,4,4,4,4,5,5,5,5,5,6,6}
 },
 {
  {0,0,0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3,4,4,4,4,4,5,5,5,5,5,6,6},
  {0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13,14,14,15},
  {0,0,0,1,1,2,2,2,3,3,4,4,4,5,5,6,6,6,7,7,8,8,8,9,9,10,10,10,11,11,12,12}
 }
};
static int tr3_water_profile(const char *file){
 const char *name=file;for(const char *p=file;*p;p++)if(*p=='/' || *p=='\\')name=p+1;
 if(!_stricmp(name,"HOUSE.TR2"))return 0;
 if(!_stricmp(name,"JUNGLE.TR2"))return 0;
 if(!_stricmp(name,"TEMPLE.TR2"))return 0;
 if(!_stricmp(name,"QUADCHAS.TR2"))return 0;
 if(!_stricmp(name,"TONYBOSS.TR2"))return 0;
 if(!_stricmp(name,"SHORE.TR2"))return 1;
 if(!_stricmp(name,"CRASH.TR2"))return 2;
 if(!_stricmp(name,"RAPIDS.TR2"))return 3;
 if(!_stricmp(name,"TRIBOSS.TR2"))return 2;
 if(!_stricmp(name,"ROOFS.TR2"))return 2;
 if(!_stricmp(name,"SEWER.TR2"))return 4;
 if(!_stricmp(name,"TOWER.TR2"))return 4;
 if(!_stricmp(name,"OFFICE.TR2"))return 4;
 if(!_stricmp(name,"NEVADA.TR2"))return 2;
 if(!_stricmp(name,"COMPOUND.TR2"))return 2;
 if(!_stricmp(name,"AREA51.TR2"))return 2;
 if(!_stricmp(name,"ANTARC.TR2"))return 5;
 if(!_stricmp(name,"MINES.TR2"))return 5;
 if(!_stricmp(name,"CITY.TR2"))return 5;
 if(!_stricmp(name,"CHAMBER.TR2"))return 5;
 if(!_stricmp(name,"STPAUL.TR2"))return 4;
 return 2; /* Unknown levels retain their authored colours. */
}
static unsigned tr3_water_channel(int profile,int channel,unsigned value){return tr3_water_colours[profile][channel][value&31]*255u/31u;}
