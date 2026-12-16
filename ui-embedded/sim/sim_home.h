#ifndef SIM_HOME_H
#define SIM_HOME_H

#include "lvgl.h"

enum { SIM_HOME_SCENE_COUNT = 8 };
const char *sim_home_name(size_t index);
bool sim_home_build(lv_obj_t *screen, size_t index);
void sim_home_poll(uint32_t elapsed);
int sim_home_measure(const char *path, const uint16_t *frame, int32_t width, int32_t height);
#endif
