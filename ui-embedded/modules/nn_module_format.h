#ifndef NN_MODULE_FORMAT_H
#define NN_MODULE_FORMAT_H

#include "nn_model.h"
#include <stdio.h>

static inline const char *nn_module_text(nn_model_localized_text_t text, bool vi)
{
    if(vi && text.vi) return text.vi;
    return text.en ? text.en : "";
}

static inline void nn_module_hm(char *buffer, size_t capacity, nn_model_timestamp_t at)
{
    const unsigned minutes = (unsigned)((at / 60000) % (24 * 60));
    snprintf(buffer, capacity, "%02u:%02u", minutes / 60, minutes % 60);
}
#endif
