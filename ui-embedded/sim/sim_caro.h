#pragma once
#include "nn_specimen.h"

void sim_caro_new(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_aim(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_thinking(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_won(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_lost(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_loading(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_failed(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_aim_en(lv_obj_t *screen, const nn_specimen_config_t *config);
void sim_caro_won_en(lv_obj_t *screen, const nn_specimen_config_t *config);
