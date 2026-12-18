/* ControlPhase 42034b..420384. Returns the original health-bar flash request. */
static int tr3_poison_tick(int *health,int *poison,int wibble){
 if(*poison<16 || (wibble&255))return 0;
 if(*poison>256)*poison=256;
 *health=(int16_t)(*health-(*poison>>4));return 16;
}
