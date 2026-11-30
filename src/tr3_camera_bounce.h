#ifndef TR3_CAMERA_BOUNCE_H
#define TR3_CAMERA_BOUNCE_H
/* MoveCamera 4176d4/417705. The X jitter also modifies target Y in the EXE. */
static void tr3_camera_bounce(int eye[3],int target[3],int *bounce,uint32_t *random){
 if(*bounce>0){eye[1]+=*bounce;target[1]+=*bounce;*bounce=0;}
 else if(*bounce<0){
  int x=((tr3_nav_random(random)-16384)*(*bounce))/32767;
  int y=((tr3_nav_random(random)-16384)*(*bounce))/32767;
  int z=((tr3_nav_random(random)-16384)*(*bounce))/32767;
  eye[0]+=x;target[1]+=x;eye[1]+=y;target[1]+=y;eye[2]+=z;target[2]+=z;*bounce+=5;
 }
}
#endif
