#ifndef EXTRA_MENU_H
#define EXTRA_MENU_H
#include "CircularQueue.h"
#include "MessageHistory.h"
#include "UndoRedo.h"

struct Session { UndoManager undo; MessageHistory history; CircularQueue queue; };
void extraMenu(EncoderDecoder& app, Session& s);   // console version
#endif
