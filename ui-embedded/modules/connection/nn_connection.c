#include "nn_connection.h"

nn_connection_t nn_connection_reduce(nn_connection_t state, const nn_model_availability_event_t *link,
                                     nn_model_timestamp_t tick)
{
    if(link) {
        if(link->has_device_id) return state;
        if(link->available) return (nn_connection_t){ .phase = NN_CONNECTION_ONLINE };
        if(state.phase == NN_CONNECTION_ONLINE) return (nn_connection_t){ NN_CONNECTION_LOST, link->at };
        return state;
    }
    if(state.phase == NN_CONNECTION_ONLINE || state.phase == NN_CONNECTION_OFFLINE || tick < state.down_at)
        return state;
    const nn_model_timestamp_t elapsed = tick - state.down_at;
    state.phase = elapsed >= NN_CONNECTION_OFFLINE_MS ? NN_CONNECTION_OFFLINE :
                  elapsed >= NN_CONNECTION_GRACE_MS ? NN_CONNECTION_RECONNECTING : NN_CONNECTION_LOST;
    return state;
}

nn_connection_view_t nn_connection_view(nn_connection_t state)
{
    const bool locked = state.phase == NN_CONNECTION_RECONNECTING || state.phase == NN_CONNECTION_OFFLINE;
    return (nn_connection_view_t){ state.phase, state.down_at, locked, locked };
}
