/* Pair native imported PS1 faces with PC faces at level load.
   No copied lighting or geometry; mappings belong to surfaces, not PC atlas IDs. */
typedef struct {uint16_t texture,uv[4][2];uint8_t corner[4],fixed_uv;} Tr3HybridFace;
typedef struct {Tr3HybridFace *quads,*triangles;} Tr3HybridRoom;
static Tr3Level *hybrid_level;
static Tr3HybridRoom *hybrid_rooms;
static uint16_t *hybrid_texture_map;
static GLuint hybrid_tiles[2][256];
static unsigned hybrid_room_count,hybrid_face_count,hybrid_crop_count;
static void hybrid_water_clear(void){
 if(hybrid_rooms)for(unsigned i=0;i<hybrid_room_count;i++){free(hybrid_rooms[i].quads);free(hybrid_rooms[i].triangles);}
 free(hybrid_rooms);hybrid_rooms=NULL;free(hybrid_texture_map);hybrid_texture_map=NULL;
 if(hybrid_level){for(int b=0;b<2;b++)glDeleteTextures((GLsizei)hybrid_level->tile_count,hybrid_tiles[b]);tr3_free(hybrid_level);}
 hybrid_level=NULL;hybrid_room_count=hybrid_face_count=hybrid_crop_count=0;memset(hybrid_tiles,0,sizeof hybrid_tiles);
}
static void hybrid_water_filter(void){
 if(!hybrid_level)return;
 for(int b=0;b<2;b++)for(unsigned i=0;i<hybrid_level->tile_count;i++){
  glBindTexture(GL_TEXTURE_2D,hybrid_tiles[b][i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,detail_filtering?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,detail_filtering?GL_LINEAR:GL_NEAREST);
 }
}
static int hybrid_face_match(const Tr3Room *pc,const uint8_t *a,const Tr3Room *ps,const uint8_t *b,int n,uint8_t corners[4]){
 for(int shift=0;shift<n;shift++){
  int ok=1;
  for(int j=0;j<n;j++){
   int k=(j+shift)%n;const uint8_t *v=pc->vertices.data+12*tr3_u16(a+2*j),*w=ps->vertices.data+12*tr3_u16(b+2*k);
   if(pc->x+tr3_i16(v)!=ps->x+tr3_i16(w) || tr3_i16(v+2)!=tr3_i16(w+2) || pc->z+tr3_i16(v+4)!=ps->z+tr3_i16(w+4)){ok=0;break;}
   corners[j]=(uint8_t)k;
  }
  if(ok)return 1;
 }
 return 0;
}
static int hybrid_map_faces(const Tr3Room *pc,const Tr3Room *ps,int n,Tr3HybridFace **result){
 Tr3Span a=n==4?pc->quads:pc->triangles,b=n==4?ps->quads:ps->triangles;
 *result=calloc(a.count?a.count:1,sizeof **result);if(!*result)return 0;
 for(unsigned i=0;i<a.count;i++){
  const uint8_t *face=a.data+i*2*(n+1);Tr3HybridFace *out=*result+i;int found=0;
  for(unsigned j=0;j<b.count;j++){
   const uint8_t *other=b.data+j*2*(n+1);uint8_t corners[4]={0};
   if(!hybrid_face_match(pc,face,ps,other,n,corners))continue;
   unsigned material=tr3_u16(other+2*n)&32767;
   if(found && (material!=out->texture || memcmp(corners,out->corner,(size_t)n)))return 0;
   out->texture=(uint16_t)material;memcpy(out->corner,corners,sizeof corners);found=1;
  }
  if(!found)out->texture=UINT16_MAX;else hybrid_face_count++;
 }
 return 1;
}
/* Jungle's changed-height faces use crops of five known full materials.
   Anchors are PC descriptor IDs; the imported PS1 atlas ID is discovered from
   an exact matched face, so atlas repacking does not invalidate these rules.
   The four rock materials include the seven separately audited references. */
static int hybrid_jungle_crops(void){
 static const unsigned anchors[]={1543,1538,1565,1547,1597};
 Tr3HybridFace *parents[5]={0};int px[5]={0},py[5]={0},sx[5]={0},sy[5]={0};
 for(unsigned room=0;room<level->room_count;room++)if(level->rooms[room].flags&1)for(int n=3;n<=4;n++){
  Tr3Span faces=n==4?level->rooms[room].quads:level->rooms[room].triangles;
  Tr3HybridFace *maps=n==4?hybrid_rooms[room].quads:hybrid_rooms[room].triangles;
  for(unsigned f=0;f<faces.count;f++)if(maps[f].texture!=UINT16_MAX){
   unsigned id=tr3_u16(faces.data+f*2*(n+1)+2*n)&32767;
   for(unsigned a=0;a<5;a++)if(id==anchors[a] && !parents[a]){
    const uint8_t *pc=level->textures.data+id*20,*ps=hybrid_level->textures.data+maps[f].texture*20;
    int xmin=255,ymin=255,xmax=0,ymax=0,u=255,v=255,umax=0,vmax=0;
    for(int j=0;j<n;j++){
     int x=tr3_u16(pc+4+4*j)>>8,y=tr3_u16(pc+6+4*j)>>8;
     int tx=tr3_u16(ps+4+4*maps[f].corner[j])>>8,ty=tr3_u16(ps+6+4*maps[f].corner[j])>>8;
     if(x<xmin)xmin=x;if(x>xmax)xmax=x;if(y<ymin)ymin=y;if(y>ymax)ymax=y;
     if(tx<u)u=tx;if(tx>umax)umax=tx;if(ty<v)v=ty;if(ty>vmax)vmax=ty;
    }
    if(tr3_u16(pc+2)!=0 || xmax-xmin!=63 || ymax-ymin!=63 || umax-u!=63 || vmax-v!=63)continue;
    int translation=1;for(int j=0;j<n;j++)if((int)(tr3_u16(pc+4+4*j)>>8)-xmin!=(int)(tr3_u16(ps+4+4*maps[f].corner[j])>>8)-u || (int)(tr3_u16(pc+6+4*j)>>8)-ymin!=(int)(tr3_u16(ps+6+4*maps[f].corner[j])>>8)-v)translation=0;
    if(translation){parents[a]=maps+f;px[a]=xmin;py[a]=ymin;sx[a]=u;sy[a]=v;}
   }
  }
 }
 for(unsigned room=0;room<level->room_count;room++)if(level->rooms[room].flags&1)for(int n=3;n<=4;n++){
  Tr3Span faces=n==4?level->rooms[room].quads:level->rooms[room].triangles;
  Tr3HybridFace *maps=n==4?hybrid_rooms[room].quads:hybrid_rooms[room].triangles;
  for(unsigned f=0;f<faces.count;f++)if(maps[f].texture==UINT16_MAX){
   unsigned id=tr3_u16(faces.data+f*2*(n+1)+2*n)&32767;const uint8_t *pc=level->textures.data+id*20;
   if(tr3_u16(pc+2)!=0)return 0;
   for(unsigned a=0;a<5;a++)if(parents[a]){
    int inside=1;for(int j=0;j<n;j++){int x=tr3_u16(pc+4+4*j)>>8,y=tr3_u16(pc+6+4*j)>>8;if(x<px[a] || x>px[a]+63 || y<py[a] || y>py[a]+63)inside=0;}
    if(!inside)continue;
    maps[f].texture=parents[a]->texture;maps[f].fixed_uv=1;
    for(int j=0;j<n;j++){maps[f].uv[j][0]=(uint16_t)(((tr3_u16(pc+4+4*j)>>8)-px[a]+sx[a])*256+128);maps[f].uv[j][1]=(uint16_t)(((tr3_u16(pc+6+4*j)>>8)-py[a]+sy[a])*256+128);}
    hybrid_face_count++;hybrid_crop_count++;break;
   }
   if(maps[f].texture==UINT16_MAX)return 0;
  }
 }
 return 1;
}
static void hybrid_water_load(const char *file){
 hybrid_water_clear();
 if(!level || level->ps1_water_tiles || !tr3_source_ready[0])return;
 unsigned expected=0;for(unsigned i=0;i<level->room_count;i++)if(level->rooms[i].flags&1)expected+=level->rooms[i].quads.count+level->rooms[i].triangles.count;
 if(!expected)return;
 char path[MAX_PATH],error[200];snprintf(path,sizeof path,"%s/%s",tr3_ps1_root,file);
 hybrid_level=tr3_load(path,error,sizeof error);
 if(!hybrid_level || !hybrid_level->ps1_water_tiles || hybrid_level->room_count!=level->room_count)goto fail;
 hybrid_room_count=level->room_count;hybrid_rooms=calloc(hybrid_room_count,sizeof *hybrid_rooms);
 hybrid_texture_map=malloc(hybrid_level->textures.count*sizeof *hybrid_texture_map);
 if(!hybrid_rooms || !hybrid_texture_map)goto fail;
 for(unsigned i=0;i<hybrid_level->textures.count;i++)hybrid_texture_map[i]=(uint16_t)i;
 for(unsigned i=0;i<level->room_count;i++)if(level->rooms[i].flags&1){
  if(!(hybrid_level->rooms[i].flags&1) || !hybrid_map_faces(level->rooms+i,hybrid_level->rooms+i,4,&hybrid_rooms[i].quads) || !hybrid_map_faces(level->rooms+i,hybrid_level->rooms+i,3,&hybrid_rooms[i].triangles))goto fail;
 }
 if(hybrid_face_count!=expected){
  if((_stricmp(file,"data/JUNGLE.TR2") && _stricmp(file,"data\\JUNGLE.TR2")) || !hybrid_jungle_crops() || hybrid_face_count!=expected)goto fail;
 }
 for(int bank=0;bank<2;bank++){
  glGenTextures((GLsizei)hybrid_level->tile_count,hybrid_tiles[bank]);
  uint8_t pixels[256*256*4];const uint8_t *tiles=bank?hybrid_level->ps1_water_tiles:hybrid_level->tiles16;
  for(unsigned tile=0;tile<hybrid_level->tile_count;tile++){
   for(unsigned i=0;i<65536;i++){
    unsigned c=tr3_u16(tiles+tile*131072+i*2);
    for(int k=0;k<3;k++)pixels[4*i+k]=(uint8_t)(((c>>(10-5*k))&31)*255/31);
    pixels[4*i+3]=(c&32768)?255:0;
   }
   glBindTexture(GL_TEXTURE_2D,hybrid_tiles[bank][tile]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  }
 }
 hybrid_water_filter();fprintf(stderr,"TR3 hybrid water: %s mapped %u submerged faces (%u explicit crops)\n",file,hybrid_face_count,hybrid_crop_count);return;
fail:
 fprintf(stderr,"TR3 hybrid water: %s mapping unavailable; retaining PC textures\n",file);hybrid_water_clear();
}
static const Tr3HybridFace *hybrid_water_face(const Tr3Room *r,int n,unsigned face){
 if(!detail_water || !hybrid_rooms || !(r->flags&1))return NULL;
 ptrdiff_t room=r-level->rooms;if(room<0 || (unsigned)room>=hybrid_room_count)return NULL;
 return (n==4?hybrid_rooms[room].quads:hybrid_rooms[room].triangles)+face;
}
static void hybrid_water_bind(const Tr3HybridFace *face,int camera_water){
 const uint8_t *p=hybrid_level->textures.data+hybrid_texture_map[face->texture]*20;
 glBindTexture(GL_TEXTURE_2D,hybrid_tiles[camera_water!=0][tr3_u16(p+2)&32767]);
}
static void hybrid_water_uv(const Tr3HybridFace *face,int corner){
 if(face->fixed_uv){glTexCoord2f(face->uv[corner][0]/65536.f,face->uv[corner][1]/65536.f);return;}
 const uint8_t *p=hybrid_level->textures.data+hybrid_texture_map[face->texture]*20+4+4*face->corner[corner];
 glTexCoord2f(tr3_u16(p)/65536.f,tr3_u16(p+2)/65536.f);
}
