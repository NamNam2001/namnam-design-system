#pragma once
#include "nn_specimen.h"

void sim_game_tile(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_opening(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_pressed(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_pressed_en(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_diagonal(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_hold(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_hold_en(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_no_memory(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_busy(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_no_file(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_stopped(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_game_stopped_en(lv_obj_t *screen, const nn_specimen_config_t *config);
