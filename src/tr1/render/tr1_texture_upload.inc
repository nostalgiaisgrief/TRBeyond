static int make_tiles(void) {
    shadow_palette=NULL;
    if(!lighting_program()){MessageBoxA(NULL,"Lighting requires OpenGL 2.0 support. Check the graphics driver. See stderr for shader diagnostics.","Renderer initialization",MB_ICONERROR);return 0;}
    tiles=calloc(visual->tile_count*2+2,sizeof *tiles); unsigned char *rgba=malloc(65536*4);
    if(!tiles || !rgba){free(tiles);free(rgba);tiles=NULL;return 0;}
    glGenTextures((GLsizei)(visual->tile_count*2+2),tiles);
    lighting_textures();
    for(size_t i=0;i<visual->tile_count;i++) {
        for(size_t j=0;j<65536;j++) {
            if(visual->rgba_tiles){memcpy(rgba+j*4,visual->rgba_tiles+(i*65536+j)*4,4);continue;}
            unsigned index=visual->tiles[i*65536+j];
            for(int c=0;c<3;c++) rgba[j*4+c]=(unsigned char)(visual->palette[index*3+c]*255/63);
            rgba[j*4+3]=index?255:0;
        }
        glBindTexture(GL_TEXTURE_2D,tiles[i]); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    }
    font_tiles=calloc(visual->tile_count,sizeof *font_tiles);if(!font_tiles){free(rgba);return 0;}
    /* DOS screen sprites use shade 0x1000: light-map row 16. Index zero
       remains transparent even when the palette's black entry differs. */
    const unsigned char *light=level->file_data+level->item_parsed_bytes+4096;
    for(unsigned tile=0;tile<visual->tile_count;tile++) {
        glGenTextures(1,font_tiles+tile);
        for(size_t j=0;j<65536;j++) {
            if(visual->rgba_tiles){memcpy(rgba+j*4,visual->rgba_tiles+((size_t)tile*65536+j)*4,4);continue;}
            unsigned index=visual->tiles[tile*65536+j],mapped=light[index];
            for(int c=0;c<3;c++)rgba[j*4+c]=(unsigned char)(visual->palette[mapped*3+c]*255/63);
            rgba[j*4+3]=index?255:0;
        }
        glBindTexture(GL_TEXTURE_2D,font_tiles[tile]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    }
    free(rgba);
    return 1;
}
