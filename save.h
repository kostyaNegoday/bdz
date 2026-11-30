#ifndef GAME21SAVE
#define GAME21SAVE
#include "game.h"
#define SAVEFORMAT 2
#define SAVENAMECAP 32
#define EXTENTION ".save"
#define SAVEPATHCAP (SAVENAMECAP+ sizeof EXTENTION)

int saveMakePath(char *name, char *path, char cap);
int saveWrite(char *path, game *game);
int saceLoad(char *path, game *game);



#endif
