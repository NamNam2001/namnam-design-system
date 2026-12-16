#ifndef NN_CONNECTION_H
#define NN_CONNECTION_H

#include "nn_model.h"

#define NN_CONNECTION_GRACE_MS UINT64_C(3000)
#define NN_CONNECTION_OFFLINE_MS UINT64_C(30000)

typedef enum {
    NN_CONNECTION_ONLINE,
    NN_CONNECTION_LOST,
    NN_CONNECTION_RECONNECTING,
    NN_CONNECTION_OFFLINE,
} nn_connection_phase_t;

typedef struct {
    nn_connection_phase_t phase;
    nn_model_timestamp_t down_at;
} nn_connection_t;

typedef struct {
    nn_connection_phase_t phase;
    nn_model_timestamp_t down_at;
    bool shown;
    bool locked;
} nn_connection_view_t;

/* NULL link means tick. Device-specific availability never changes the panel link. */
nn_connection_t nn_connection_reduce(nn_connection_t state, const nn_model_availability_event_t *link,
                                     nn_model_timestamp_t tick);
nn_connection_view_t nn_connection_view(nn_connection_t state);
#endif
