#pragma once
#ifdef UI_ENGLISH
#define UI_TEXT(es, en) en
#include "home_ui_en.h"
#include "web_ui_en.h"
#else
#define UI_TEXT(es, en) es
#include "home_ui.h"
#include "web_ui.h"
#endif
