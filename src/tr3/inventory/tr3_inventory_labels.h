/* Owned PC TOMBPC.DAT: game strings, 41 PC strings, then four puzzle,
   two pickup and four key tables. Preserve authored spelling/capitalisation. */
static char inventory_game_labels[256][128];
static char inventory_level_labels[10][32][128];
static int inventory_label_table(FILE *f,unsigned count,char (*out)[128]){
 unsigned char offsets[512],length[2];
 if(count>256 || fread(offsets,2,count,f)!=count || fread(length,1,2,f)!=2)return 0;
 unsigned bytes=tr3_u16(length);unsigned char *data=malloc(bytes?bytes:1);
 if(!data || fread(data,1,bytes,f)!=bytes){free(data);return 0;}
 for(unsigned i=0;i<bytes;i++)data[i]^=166;
 int ok=1;for(unsigned i=0;i<count;i++){
  unsigned offset=tr3_u16(offsets+2*i);if(offset>=bytes){ok=0;break;}
  const unsigned char *end=memchr(data+offset,0,bytes-offset);
  if(!end || end-data-offset>=128){ok=0;break;}
  if(out)strcpy(out[i],(const char*)data+offset);
 }
 free(data);return ok;
}
static int inventory_labels_read(FILE *f,unsigned levels,unsigned demos){
 memset(inventory_game_labels,0,sizeof inventory_game_labels);
 memset(inventory_level_labels,0,sizeof inventory_level_labels);
 unsigned char count[2];
 if(levels>32 || fseek(f,(long)demos*2,SEEK_CUR) || fread(count,1,2,f)!=2)return 0;
 unsigned strings=tr3_u16(count);
 if(strings<85 || !inventory_label_table(f,strings,inventory_game_labels) || !inventory_label_table(f,41,NULL))return 0;
 for(int i=0;i<10;i++)if(!inventory_label_table(f,levels,inventory_level_labels[i]))return 0;
 return 1;
}
static const char *inventory_label(int level,int object){
 if(object>=244 && object<=247)object-=4;
 if(object==238 || object==239)object-=21;
 if(level>=0 && level<32){
  if(object>=209 && object<=212)return inventory_level_labels[object-209][level];
  if(object>=217 && object<=218)return inventory_level_labels[4+object-217][level];
  if(object>=228 && object<=231)return inventory_level_labels[6+object-228][level];
 }
 int label=55;
 if(object>=185 && object<=192)label=36+object-185;
 else if(object>=193 && object<=200)label=45+object-193;
 else switch(object){case 146:label=35;break;case 201:label=53;break;case 202:label=54;break;case 203:label=44;break;case 240:label=80;break;case 241:label=83;break;case 242:label=82;break;case 243:label=81;break;case 180:label=84;break;}
 return inventory_game_labels[label];
}
