#ifndef GAME21SAVE
#define GAME21SAVE
#include "game.h"
#define SAVEFORMAT 2
#define SAVENAMECAP 32
#define EXTENTION ".save"
#define SAVE_DIR "saves/"
#define SAVEPATHCAP (sizeof SAVE_DIR -1 + SAVENAMECAP + sizeof EXTENTION)


int saveMakePath(char *name, char *path, char cap);
char *saveWrite(char *path, game *game);
int saveList(void);
char *saveLoad(char *path, game *game);



#endif
