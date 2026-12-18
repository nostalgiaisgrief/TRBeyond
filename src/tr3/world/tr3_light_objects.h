/* Flickering lamp controller 459ce0. Random calls and phase changes retain
   their original order, including the early jump to the steady phase. */
static int tr3_flicker_light(int *phase,int active,unsigned wibble,Tr3Hair *rng,int rgb[3]){
    if(!active){*phase=0;return 0;}
    int s,t;
    if(*phase<16){s=(tr3_hair_random(rng)&7)*4;t=s+(tr3_hair_random(rng)&3);++*phase;}
    else if(*phase<96){
        if((wibble&63) && (tr3_hair_random(rng)&7))s=tr3_hair_random(rng)&7;
        else s=24-(tr3_hair_random(rng)&7);
        t=s+(tr3_hair_random(rng)&3);++*phase;
    }else if(*phase<160){
        s=12-(tr3_hair_random(rng)&3);t=s+(tr3_hair_random(rng)&3);
        if(!(tr3_hair_random(rng)&31) && *phase>128)*phase=160;else ++*phase;
    }else{s=31-(tr3_hair_random(rng)&3);t=31-(tr3_hair_random(rng)&1);}
    rgb[0]=rgb[1]=s;rgb[2]=t;return 1;
}
