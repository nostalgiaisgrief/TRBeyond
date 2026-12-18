/* Original AddActiveItem / RemoveActiveItem (43af60 / 43ae40).
   Removal deliberately retains the removed node's successor: ControlPhase
   caches next before invoking a controller. */
#ifndef TR3_ACTIVE_LIST_H
#define TR3_ACTIVE_LIST_H
#define TR3_ACTIVE_CAPACITY 1024
typedef struct {int head,next[TR3_ACTIVE_CAPACITY];uint8_t linked[TR3_ACTIVE_CAPACITY];} Tr3ActiveList;
static void tr3_active_init(Tr3ActiveList *list){memset(list,0,sizeof *list);list->head=-1;for(int i=0;i<TR3_ACTIVE_CAPACITY;i++)list->next[i]=-1;}
static void tr3_active_add(Tr3ActiveList *list,int index){if(list->linked[index])return;list->next[index]=list->head;list->head=index;list->linked[index]=1;}
static void tr3_active_remove(Tr3ActiveList *list,int index){
    if(!list->linked[index])return;
    int *link=&list->head;while(*link!=-1 && *link!=index)link=&list->next[*link];
    if(*link==index)*link=list->next[index];list->linked[index]=0;
}
#endif
