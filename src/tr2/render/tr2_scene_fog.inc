static int fog_depth(int x,int y,int z){
    if(!world_fog || draw_distance_setting==DRAW_NO_FOG)return 0;
    double dx=x-eye[0],dy=y-eye[1],dz=z-eye[2];
    if(draw_distance_setting==DRAW_SMOOTH_FOG)return tomb_camera_distance(dx,dy,dz);
    return (int)floor(dx*fog_forward[0]+dy*fog_forward[1]+dz*fog_forward[2]);
}
static int fog_shade(int shade,int depth){
    if(draw_distance_setting>=DRAW_MAX_FOG)return tomb_render_fog_shade(shade,depth);
    if(!draw_distance_setting && depth>12288)shade+=depth-12288;
    return shade<0?0:shade>8191?8191:shade;
}
