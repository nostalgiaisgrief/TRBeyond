/* TR3 PC Inv_InsertItem 438279 compares the descriptor priority at +0x3a.
   Ammo and its weapon share a position. The keys ring starts at 100. */
static const Tr3TitleItem home_inventory_items[]={
    {146,4352,-1536,0,0,-170,320},
    {185,3200,2848,0,-32768,38,352},
    {186,3200,5120,0,30720,0,228},
    {194,3200,-3808,0,0,0,296},
    {187,3200,3360,0,-32768,0,362},
    {195,3200,-3808,0,0,0,296},
    {188,3200,2336,0,-32768,56,322},
    {196,3200,-3808,0,0,0,296},
    {190,3200,-224,0,-18432,84,296},
    {198,3200,-3808,0,0,0,296},
    {191,3200,-224,0,14336,56,296},
    {199,3200,-3808,0,0,0,296},
    {192,3200,-224,0,14336,56,296},
    {200,3200,-3808,0,0,0,296},
    {189,3200,-736,0,-19456,58,296},
    {197,3200,-3808,0,0,0,296},
    {203,3200,0,0,-8192,0,296},
    {202,3616,-8160,0,-4096,0,352},
    {201,4032,-7296,0,-4096,0,216},
    {228,7200,-4352,0,0,0,256},
    {229,7200,-4352,0,0,0,256},
    {230,7200,-4352,0,0,0,256},
    {231,7200,-4352,0,0,0,256},
    {212,7200,-4352,0,0,0,256},
    {211,7200,-4352,0,0,0,256},
    {210,7200,-4352,0,0,0,256},
    {209,7200,-4352,0,0,0,256},
    {239,7200,-4352,0,0,0,256},
    {238,7200,7200,0,-32768,0,256},
    {244,7200,-4352,0,0,0,256},
    {245,7200,-4352,0,0,0,256},
    {246,7200,-4352,0,0,0,256},
    {247,7200,-4352,0,0,0,256},
};
/* Descriptor goal-frame fields in owned table 4c5e70..4c6410. */
static int inventory_frame_goal(int object){
 switch(object){case 185:case 187:case 189:case 190:case 191:case 192:return 11;
 case 186:case 188:return 12;case 203:return 30;case 201:return 25;case 202:return 19;default:return 0;}
}

static int inventory_owned(int object){
    if(object>=244 && object<=247){
        if(!tr3_model(level,object))return 0;
        static const unsigned regions[]={32,256,128,64};
        return start_level==19?tr3_home_inventory_count(&home,object-4):
            (tr3_home_regions(&home)&regions[object-244])!=0;
    }
    return tr3_home_inventory_count(&home,object);
}
static int home_inventory_list(int keys,int entries[32]){
    int count=0;
    for(unsigned i=0;i<sizeof home_inventory_items/sizeof *home_inventory_items;i++){
        int object=home_inventory_items[i].object;
        if((object>204)==keys && inventory_owned(object))entries[count++]=i;
    }
    return count;
}
