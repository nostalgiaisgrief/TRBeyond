/* Owned PC 481d0a finds the black palette entry; 401e22 patches the lower
   horizon's coloured triangles before submission. Home uses level index 0. */
static unsigned tr3_sky_black(const uint8_t *palette){
    for(unsigned i=0;i<256;i++)if(!palette[i*4] && !palette[i*4+1] && !palette[i*4+2])return i;
    return 0;
}
static unsigned tr3_sky_triangle_material(unsigned material,int face,int count,int level_index,unsigned black){
    int first=level_index==19?0:16;
    return face>=first && face<first+count-16?black<<8:material;
}
