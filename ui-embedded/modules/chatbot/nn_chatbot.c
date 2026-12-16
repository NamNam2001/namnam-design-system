#include "nn_chatbot.h"
#include <string.h>

void nn_chat_init(nn_chatbot_t *s, bool vi, uint32_t idle_ms, uint32_t request_ms)
{
    memset(s, 0, sizeof *s);
    s->vi = vi;
    s->idle_ms = idle_ms;
    s->request_ms = request_ms;
    s->max = 100;
    s->step = 1;
}
bool nn_chat_active(const nn_chatbot_t *s)
{
    return s->voice >= NN_CHAT_CONNECTING && s->voice <= NN_CHAT_SPEAKING;
}
bool nn_chat_available(const nn_chatbot_t *s) { return s->wifi == NN_CHAT_CONNECTED && s->online; }
bool nn_chat_locked(const nn_chatbot_t *s)
{
    return s->confirm || s->operation || s->route == NN_CHAT_SETUP || nn_chat_active(s);
}
bool nn_chat_can_cancel(const nn_chatbot_t *s)
{
    return s->route == NN_CHAT_SETUP && !s->operation && !s->first && s->setup.cancelable &&
           (s->setup.phase == NN_CHAT_WAIT || s->setup.phase == NN_CHAT_FAILURE);
}
static bool idle(const nn_chatbot_t *s)
{
    return s->route == NN_CHAT_CHAT && s->voice == NN_CHAT_IDLE && nn_chat_available(s) && !nn_chat_locked(s);
}
static void finish(nn_chatbot_t *s, nn_chat_voice_t voice)
{
    s->closed = s->turn;
    s->voice = voice;
    s->pending[NN_CHAT_STOP].id = 0;
    s->stop_error = false;
    for (unsigned i = 0; i < s->count; i++)
        if (!s->lines[i].final) s->lines[i].incomplete = true;
}
static uint32_t next_id(nn_chatbot_t *s)
{
    if (!++s->seq) ++s->seq;
    return s->seq;
}
static nn_chat_request_t begin(nn_chatbot_t *s, bool bluetooth)
{
    s->route = NN_CHAT_SETUP;
    s->setup = (nn_chat_setup_t){.id = next_id(s), .bluetooth = bluetooth, .percent = -1};
    return (nn_chat_request_t){.id = s->setup.id, .kind = NN_CHAT_BEGIN, .value = bluetooth};
}
static bool present(const char *s) { return s && *s; }
static void provision(nn_chatbot_t *s, const nn_chat_setup_t *p)
{
    nn_chat_phase_t old = s->setup.phase;
    if (s->route != NN_CHAT_SETUP || s->setup.id != p->id || old == NN_CHAT_SUCCESS || old == NN_CHAT_FAILURE)
        return;
    if (old == NN_CHAT_TEARDOWN && p->phase == NN_CHAT_CANCELED) {
        s->route = s->origin;
        s->setup = (nn_chat_setup_t){0};
        return;
    }
    if (p->phase != NN_CHAT_FAILURE && (old == NN_CHAT_TEARDOWN || p->phase < old || p->phase > old + 1)) return;
    if (p->phase == NN_CHAT_WAIT) {
        if (p->bluetooth ? !present(p->app) || !present(p->device)
                         : !present(p->payload) || !present(p->ssid) || !present(p->url))
            return;
        s->setup = *p;
        return;
    }
    if (p->phase == NN_CHAT_SUCCESS) {
        if (!p->joined || !p->saved || !present(p->ssid)) return;
        s->wifi = NN_CHAT_CONNECTED;
        s->saved = s->ssid = p->ssid;
    }
    s->setup = (nn_chat_setup_t){.id = p->id,
                                 .phase = p->phase,
                                 .bluetooth = s->setup.bluetooth,
                                 .percent = p->percent,
                                 .reason = p->reason,
                                 .cancelable = p->cancelable,
                                 .switchable = p->switchable};
}

static void message(nn_chatbot_t *s, const nn_chat_event_t *e)
{
    if (!nn_chat_active(s) || e->data.message.session != s->session || e->data.message.turn != s->turn || !e->data.message.text)
        return;
    nn_chat_line_t *line = NULL;
    for (unsigned i = 0; i < s->count; i++)
        if (s->lines[i].id == e->data.message.id) line = &s->lines[i];
    if (line) {
        if (line->final || line->incomplete || e->data.message.rev <= line->rev ||
            line->assistant != e->data.message.assistant)
            return;
    } else {
        if (e->data.message.id <= s->last_message) return;
        if (s->count == NN_CHAT_LINES) {
            memmove(s->lines, s->lines + 1, sizeof(s->lines[0]) * (NN_CHAT_LINES - 1));
            s->count--;
        }
        s->last_message = e->data.message.id;
        line = &s->lines[s->count++];
    }
    *line = (nn_chat_line_t){
        .id = e->data.message.id, .assistant = e->data.message.assistant, .rev = e->data.message.rev, .final = e->data.message.final};
    nn_chat_text(line->text, e->data.message.text);
}

static void preference(nn_chatbot_t *s, nn_chat_intent_t k, int v)
{
    if (k == NN_CHAT_VOLUME) {
        s->volume = v;
        s->volume_ready = true;
    }
    if (k == NN_CHAT_LANGUAGE) {
        s->vi = v != 0;
        s->language_ready = true;
    }
}
/* Open-Meteo current weather_code and is_day. */
static nn_chat_sky_t weather_sky(int16_t code, bool is_day)
{
    switch (code) {
    case 0:
    case 1:
        return is_day ? NN_CHAT_CLEAR : NN_CHAT_CLEAR_NIGHT;
    case 2:
        return NN_CHAT_PARTLY;
    case 3:
        return NN_CHAT_CLOUD;
    case 45:
    case 48:
        return NN_CHAT_FOG;
    case 51:
    case 53:
    case 55:
    case 56:
    case 57:
    case 61:
    case 63:
    case 66:
    case 80:
    case 81:
        return NN_CHAT_RAIN;
    case 65:
    case 67:
    case 82:
        return NN_CHAT_HEAVY_RAIN;
    case 71:
    case 73:
    case 75:
    case 77:
    case 85:
    case 86:
        return NN_CHAT_SNOW;
    case 95:
    case 96:
    case 97:
    case 99:
        return NN_CHAT_STORM;
    default:
        return NN_CHAT_UNKNOWN;
    }
}

nn_chat_request_t nn_chat_reduce(nn_chatbot_t *s, const nn_chat_event_t *e, uint32_t now)
{
    bool was_idle = idle(s);
    nn_chat_request_t out = {0};
    switch (e->kind) {
    case NN_CHAT_NETWORK:
        s->wifi = e->data.network.wifi;
        s->online = e->data.network.online;
        s->ssid = e->data.network.ssid;
        s->saved = e->data.network.saved;
        if (!nn_chat_available(s) && nn_chat_active(s)) finish(s, NN_CHAT_IDLE);
        break;
    case NN_CHAT_OPERATION:
        s->operation = e->data.operation;
        if (s->operation) s->confirm = false;
        break;
    case NN_CHAT_CLOCK:
        s->lunar = e->data.lunar;
        break;
    case NN_CHAT_WEATHER:
        s->weather = e->data.weather;
        if (s->weather.has_wmo) s->weather.sky = weather_sky(s->weather.wmo_code, s->weather.is_day);
        break;
    case NN_CHAT_ABOUT:
        s->metadata = true;
        s->model = e->data.about.model;
        s->version = e->data.about.version;
        break;
    case NN_CHAT_NAV:
        if (!nn_chat_locked(s) && e->data.route <= NN_CHAT_SETTINGS)
            s->route = e->data.route;
        else if (e->data.route == NN_CHAT_SETTINGS && nn_chat_can_cancel(s))
            goto cancel;
        break;
    case NN_CHAT_PHASE: {
        nn_chat_voice_t v = e->data.phase.voice;
        if (v == NN_CHAT_IDLE || v == NN_CHAT_RETRY || v == NN_CHAT_FATAL) {
            if (e->data.phase.session == s->session && e->data.phase.turn == s->turn &&
                (nn_chat_active(s) || v != NN_CHAT_RETRY))
                finish(s, v);
            break;
        }
        if (s->operation || s->route == NN_CHAT_SETUP || !nn_chat_available(s) || e->data.phase.session < s->session)
            break;
        if (e->data.phase.session > s->session) {
            finish(s, NN_CHAT_IDLE);
            s->session = e->data.phase.session;
            s->turn = s->closed = s->count = s->last_message = 0;
        }
        if (e->data.phase.turn <= s->closed || e->data.phase.turn < s->turn) break;
        if (e->data.phase.turn > s->turn) finish(s, NN_CHAT_IDLE);
        s->turn = e->data.phase.turn;
        s->voice = v;
        s->confirm = false;
        s->route = NN_CHAT_CHAT;
        break;
    }
    case NN_CHAT_MESSAGE:
        message(s, e);
        break;
    case NN_CHAT_REPORT: {
        nn_chat_intent_t k = e->data.preference.key;
        if (k > NN_CHAT_LANGUAGE) break;
        if (k == NN_CHAT_VOLUME && e->data.preference.step > 0 && e->data.preference.max > e->data.preference.min) {
            s->min = e->data.preference.min;
            s->max = e->data.preference.max;
            s->step = e->data.preference.step;
        }
        preference(s, k, e->data.preference.value);
        if (s->pending[k].desired == e->data.preference.value) s->pending[k].id = 0;
        break;
    }
    case NN_CHAT_SAVE: {
        nn_chat_intent_t k = e->data.preference.key;
        int value = e->data.preference.value;
        if (k > NN_CHAT_LANGUAGE || s->route != NN_CHAT_SETTINGS || nn_chat_locked(s) || s->pending[k].id) break;
        if (k == NN_CHAT_LANGUAGE ? (!s->language_ready || value == s->vi || value < 0 || value > 1)
                                  : (!s->volume_ready || value == s->volume || value < s->min || value > s->max))
            break;
        s->save_error = false;
        s->pending[k] = (nn_chat_pending_t){next_id(s), now, value};
        out = (nn_chat_request_t){.kind = k, .id = s->seq, .value = value};
        break;
    }
    case NN_CHAT_INTERRUPT:
        if (s->operation || !nn_chat_active(s) || s->voice == NN_CHAT_CONNECTING || s->pending[NN_CHAT_STOP].id)
            break;
        s->stop_error = false;
        s->pending[NN_CHAT_STOP] = (nn_chat_pending_t){next_id(s), now, 0};
        out = (nn_chat_request_t){.kind = NN_CHAT_STOP, .id = s->seq, .session = s->session, .turn = s->turn};
        break;
    case NN_CHAT_RESULT:
        for (int k = 0; k <= NN_CHAT_STOP; k++) {
            if (!e->data.result.id || s->pending[k].id != e->data.result.id) continue;
            s->pending[k].id = 0;
            if (k == NN_CHAT_STOP) {
                if (e->data.result.ok)
                    finish(s, NN_CHAT_IDLE);
                else
                    s->stop_error = true;
            } else if (e->data.result.ok)
                preference(s, (nn_chat_intent_t)k, e->data.result.value);
            else
                s->save_error = true;
        }
        break;
    case NN_CHAT_ASK:
        if (!nn_chat_locked(s)) s->confirm = true;
        break;
    case NN_CHAT_DECLINE:
        s->confirm = false;
        break;
    case NN_CHAT_CONFIRM:
        if (s->confirm && !s->operation) {
            s->confirm = false;
            s->first = false;
            s->origin = s->route;
            out = begin(s, false);
        }
        break;
    case NN_CHAT_FIRST:
        if (s->route != NN_CHAT_SETUP && !s->operation) {
            finish(s, NN_CHAT_IDLE);
            s->confirm = false;
            s->first = true;
            out = begin(s, false);
        }
        break;
    case NN_CHAT_METHOD:
        if (s->route == NN_CHAT_SETUP && !s->operation && s->setup.switchable &&
            (s->setup.phase == NN_CHAT_WAIT || s->setup.phase == NN_CHAT_FAILURE))
            out = begin(s, !s->setup.bluetooth);
        break;
    case NN_CHAT_AGAIN:
        if (s->route == NN_CHAT_SETUP && !s->operation && s->setup.phase == NN_CHAT_FAILURE)
            out = begin(s, s->setup.bluetooth);
        break;
    case NN_CHAT_BACK:
    cancel:
        if (nn_chat_can_cancel(s)) {
            out = (nn_chat_request_t){.kind = NN_CHAT_CANCEL, .id = s->setup.id};
            s->setup = (nn_chat_setup_t){
                .phase = NN_CHAT_TEARDOWN, .id = out.id, .bluetooth = s->setup.bluetooth, .percent = -1};
        }
        break;
    case NN_CHAT_PROVISION:
        provision(s, &e->data.setup);
        break;
    case NN_CHAT_CONTINUE:
        if (!s->operation && s->route == NN_CHAT_SETUP && s->setup.phase == NN_CHAT_SUCCESS) {
            s->route = s->first ? NN_CHAT_HOME : NN_CHAT_SETTINGS;
            s->setup = (nn_chat_setup_t){0};
        }
        break;
    case NN_CHAT_TICK:
        for (int k = 0; k <= NN_CHAT_STOP; k++)
            if (s->pending[k].id && now - s->pending[k].at >= s->request_ms) {
                s->pending[k].id = 0;
                if (k == NN_CHAT_STOP)
                    s->stop_error = true;
                else
                    s->save_error = true;
            }
        if (idle(s) && s->idle_ms && now - s->last >= s->idle_ms) s->route = NN_CHAT_HOME;
        break;
    case NN_CHAT_ACTIVITY:
        break;
    }
    if (idle(s) &&
        (!was_idle || e->kind == NN_CHAT_ACTIVITY || e->kind == NN_CHAT_NAV || e->kind == NN_CHAT_PHASE))
        s->last = now;
    return out;
}
