#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mongoose.h"

#define MAX_EVENTS 200
#define FILE_NAME "events.dat"

typedef struct {
    int id;
    char name[50];
    char venue[30];
    char date[11];   // YYYY-MM-DD
    int start;       // HHMM
    int end;
} Event;

Event events[MAX_EVENTS];
int count = 0;

int hasClash(Event e) {
    for (int i = 0; i < count; i++) {
        if (strcmp(events[i].venue, e.venue) == 0 &&
            strcmp(events[i].date, e.date) == 0 &&
            e.start < events[i].end && events[i].start < e.end)
            return 1;
    }
    return 0;
}

void saveEvents() {
    FILE *f = fopen(FILE_NAME, "wb");
    if (!f) return;
    fwrite(&count, sizeof(int), 1, f);
    fwrite(events, sizeof(Event), count, f);
    fclose(f);
}

void loadEvents() {
    FILE *f = fopen(FILE_NAME, "rb");
    if (!f) return;
    fread(&count, sizeof(int), 1, f);
    fread(events, sizeof(Event), count, f);
    fclose(f);
}

int nextId() {
    int max = 0;
    for (int i = 0; i < count; i++)
        if (events[i].id > max) max = events[i].id;
    return max + 1;
}

int compareEvents(const void *a, const void *b) {
    const Event *x = (const Event *)a;
    const Event *y = (const Event *)b;
    int d = strcmp(x->date, y->date);
    if (d != 0) return d;
    return x->start - y->start;
}

// remove quotes/backslashes so the JSON output stays valid
static void clean(char *s) {
    for (; *s; s++)
        if (*s == '"' || *s == '\\' || *s == '\n' || *s == '\r') *s = ' ';
}

// 0 = ok, 1 = full, 2 = invalid time, 3 = clash
static int addEventData(Event e) {
    if (count >= MAX_EVENTS) return 1;
    if (e.end <= e.start) return 2;
    if (hasClash(e)) return 3;
    e.id = nextId();
    events[count++] = e;
    qsort(events, count, sizeof(Event), compareEvents);
    saveEvents();
    return 0;
}

static void handler(struct mg_connection *c, int ev, void *ev_data) {
    if (ev != MG_EV_HTTP_MSG) return;
    struct mg_http_message *hm = (struct mg_http_message *) ev_data;
    const char *json = "Content-Type: application/json\r\n";

    if (mg_strcmp(hm->uri, mg_str("/api/events")) == 0) {
        static char out[MAX_EVENTS * 256 + 8];
        int n = snprintf(out, sizeof out, "[");
        for (int i = 0; i < count; i++) {
            n += snprintf(out + n, sizeof out - n,
                "%s{\"id\":%d,\"name\":\"%s\",\"venue\":\"%s\",\"date\":\"%s\",\"start\":%d,\"end\":%d}",
                i ? "," : "", events[i].id, events[i].name, events[i].venue,
                events[i].date, events[i].start, events[i].end);
        }
        snprintf(out + n, sizeof out - n, "]");
        mg_http_reply(c, 200, json, "%s", out);

    } else if (mg_strcmp(hm->uri, mg_str("/api/add")) == 0) {
        Event e;
        char tmp[16] = "0";
        memset(&e, 0, sizeof e);
        mg_http_get_var(&hm->body, "name", e.name, sizeof e.name);
        mg_http_get_var(&hm->body, "venue", e.venue, sizeof e.venue);
        mg_http_get_var(&hm->body, "date", e.date, sizeof e.date);
        mg_http_get_var(&hm->body, "start", tmp, sizeof tmp);
        e.start = atoi(tmp);
        strcpy(tmp, "0");
        mg_http_get_var(&hm->body, "end", tmp, sizeof tmp);
        e.end = atoi(tmp);
        clean(e.name); clean(e.venue); clean(e.date);

        if (e.name[0] == '\0' || e.venue[0] == '\0' || e.date[0] == '\0') {
            mg_http_reply(c, 400, json, "{\"error\":\"Please fill all fields\"}");
            return;
        }
        int r = addEventData(e);
        if (r == 0)      mg_http_reply(c, 200, json, "{\"ok\":true}");
        else if (r == 1) mg_http_reply(c, 400, json, "{\"error\":\"Event list is full\"}");
        else if (r == 2) mg_http_reply(c, 400, json, "{\"error\":\"End time must be after start time\"}");
        else             mg_http_reply(c, 400, json, "{\"error\":\"Clash! Another event is booked at this venue and time\"}");

    } else if (mg_strcmp(hm->uri, mg_str("/api/delete")) == 0) {
        char tmp[16] = "0";
        mg_http_get_var(&hm->body, "id", tmp, sizeof tmp);
        int id = atoi(tmp), found = -1;
        for (int i = 0; i < count; i++)
            if (events[i].id == id) { found = i; break; }
        if (found == -1) {
            mg_http_reply(c, 404, json, "{\"error\":\"Event not found\"}");
            return;
        }
        for (int i = found; i < count - 1; i++) events[i] = events[i + 1];
        count--;
        saveEvents();
        mg_http_reply(c, 200, json, "{\"ok\":true}");

    } else {
        struct mg_http_serve_opts opts = {.root_dir = "web"};
        mg_http_serve_dir(c, hm, &opts);
    }
}

int main(void) {
    loadEvents();
    struct mg_mgr mgr;
    mg_mgr_init(&mgr);
    mg_http_listen(&mgr, "http://localhost:8000", handler, NULL);
    printf("Server running at http://localhost:8000\n");
#ifdef _WIN32
    system("start http://localhost:8000");
#endif
    for (;;) mg_mgr_poll(&mgr, 1000);
    return 0;
}
