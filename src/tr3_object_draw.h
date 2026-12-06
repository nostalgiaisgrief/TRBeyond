#ifndef TR3_OBJECT_DRAW_H
#define TR3_OBJECT_DRAW_H
/* Owned PC object setup (465307..46574a, 465820..4664a8) installs
   DrawDummyItem 4837c0 for these slots. Their editor meshes are not scenery.
   This affects mesh submission only: controllers, triggers and effects live. */
static inline int tr3_object_draws_mesh(int object){
    switch(object){
    case 24:case 47:case 48:case 74:case 75:case 76:case 77:case 78:case 79:case 80:case 81:case 91:case 92:case 283:case 286:
    case 289:case 290:case 292:case 297:case 304:case 305:case 307:
    case 313:case 319:case 320:case 321:case 322:case 324:case 325:
    case 326:case 327:case 328:case 329:case 330:case 331:case 332:
    case 333:case 334:case 335:case 336:case 337:case 347:case 357:
    case 358:case 363:case 365:case 368:case 369:case 372:return 0;
    default:return 1;
    }
}
#endif
