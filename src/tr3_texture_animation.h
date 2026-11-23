/* S_AnimateTextures 48aa00 accumulates 60 Hz ticks, rotating only when >5. */
static void tr3_texture_animation(const Tr3Level *l,unsigned tick,uint16_t *map){
    if(!map || !l->animated_textures.count)return;
    const uint8_t *p=l->animated_textures.data,*end=p+l->animated_textures.count*2;unsigned ranges=tr3_u16(p);p+=2;
    unsigned step=tick?(tick*2-1)/5:0;
    for(unsigned i=0;i<ranges && p+2<=end;i++){
        unsigned count=tr3_u16(p)+1;p+=2;if(p+count*2>end)return;
        for(unsigned j=0;j<count;j++){unsigned from=tr3_u16(p+j*2),to=tr3_u16(p+((j+step)%count)*2);if(from<l->textures.count && to<l->textures.count)map[from]=(uint16_t)to;}p+=count*2;
    }
}
