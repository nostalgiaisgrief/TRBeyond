/* TriggerCDTrack 423140: ambient changes wait for a one-shot cue to finish. */
typedef struct {unsigned char flags[128];int ambient,ambient_playing;} Tr3Music;
static int tr3_music_ambient(int track){return (track>=26 && track<=36) || (track>=73 && track<=78) || track==117;}
static int tr3_music_trigger(Tr3Music *m,int track,unsigned flags,int home){
 if(track<=1 || track>=128)return 0;
 if(tr3_music_ambient(track)){
  if(m->ambient==track)return 0;
  m->ambient=track;return m->ambient_playing?track:0;
 }
 unsigned mask=(flags>>8)&63;
 if(!(track==2 && home)){
  if((m->flags[track]&mask)==mask)return 0;
  m->flags[track]|=(unsigned char)mask;
 }
 m->ambient_playing=0;return track;
}
