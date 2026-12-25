// LoPHarp · CipherSort
#pragma once
#include "samples.h"
#include "stage.h"
#include "translator.h"

class AppController;

// A short film about the whole program. The frames go to ffmpeg, no screen is recorded.
int film(Stage &stage, AppController &app, const Translator &t, const QString &language, const QString &folder, const Samples &names);
