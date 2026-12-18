/* Selector bridge to the headset session shared with TR1 gameplay. */
static void launcher_xr_panel(const TombVrInput *input){
    if(xr.panel_open || !input->head.valid)return;
    const TombVrPose *head=&input->head;double x=head->q[0],y=head->q[1],z=head->q[2],w=head->q[3];
    double yaw=atan2(2*(x*z+w*y),1-2*(x*x+y*y));
    xr.panel=(XrPosef){{0,(float)sin(yaw/2),0,(float)cos(yaw/2)},{(float)(head->p[0]-sin(yaw)*1.8),(float)(head->p[1]-xr.floor_offset),(float)(head->p[2]-cos(yaw)*1.8)}};
    xr.panel_open=1;
}

const char *launcher_xr_open(void){return xr_open()?NULL:xr.error;}
void launcher_xr_close(void){xr_close();}
static TombVrInput selector_input;
unsigned launcher_xr_input(double threshold,int *focused){
    unsigned buttons=0;
    if(!xr.instance)return 0;
    memset(&selector_input,0,sizeof selector_input);
    xr_begin(&selector_input);
    *focused=xr.state==XR_SESSION_STATE_FOCUSED;
    if(selector_input.primary[0] || selector_input.primary[1])buttons|=TOMB_RING_SELECT;
    if(selector_input.secondary[0] || selector_input.secondary[1])buttons|=TOMB_RING_BACK;
    if(selector_input.stick[0][1]>threshold)buttons|=16;
    if(selector_input.stick[0][1]<-threshold)buttons|=32;
    return buttons;
}
int launcher_xr_target(int *width_out,int *height_out){
    if(!xr.begun)return 0;
    launcher_xr_panel(&selector_input);
    if(!xr.frame.shouldRender || !xr.panel_open || !xr_target_begin(2))return 0;
    *width_out=xr.target[2].width;
    *height_out=xr.target[2].height;
    return 1;
}
void launcher_xr_submit(int panel){
    if(!xr.begun)return;
    if(xr.target[2].acquired)xr_target_end(2);
    xr_end(0,panel);
}
