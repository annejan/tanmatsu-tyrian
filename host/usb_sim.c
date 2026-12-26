// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// A USB pad on the PC, below the badge's own code: the kit's badge_hid,
// badgeteam/hid-host, usb_mouse.c and ty_input.c run as they are, on threads.
// Here is what they stand on: FreeRTOS's queues and tasks, and the calls of
// Espressif's HID host driver, with devices that a script plugs in and out.
//
//   <ms> plug <device>            stadia, ds4, xbox (its HID mode), xinput, mouse
//   <ms> unplug <device>
//   <ms> pad <TYP_PAD_* bits>     a report with these buttons
//   <ms> stick <x> <y>            the left stick, -127 to 127

#include "usb_sim.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "badge_hid_host.h"
#include "bsp/input.h"
#include "bsp/power.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "test_descriptors.h"
#include "tpk_audio.h"
#include "ty_input.h"
#include "usb/hid_host.h"
#include "usb_mouse.h"

// FreeRTOS

static pthread_mutex_t critical = PTHREAD_MUTEX_INITIALIZER;
void                   sim_lock(void) { pthread_mutex_lock(&critical); }
void                   sim_unlock(void) { pthread_mutex_unlock(&critical); }

#if !defined(__GLIBC__) || __GLIBC__ < 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 38)
size_t strlcpy(char* to, const char* from, size_t size) {
    snprintf(to, size, "%s", from);
    return strlen(from);
}
#endif

static struct timespec deadline(uint32_t ms) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += ms / 1000;
    t.tv_nsec += (long)(ms % 1000) * 1000000;
    if (t.tv_nsec >= 1000000000) {
        t.tv_nsec -= 1000000000;
        t.tv_sec++;
    }
    return t;
}

struct sim_queue {
    pthread_mutex_t lock;
    pthread_cond_t  filled;
    unsigned        length, item, count, head;
    uint8_t*        data;
};

QueueHandle_t xQueueCreate(unsigned length, unsigned item) {
    QueueHandle_t q = calloc(1, sizeof(*q));
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->filled, NULL);
    q->length = length;
    q->item   = item;
    q->data   = calloc(length, item);
    return q;
}

BaseType_t xQueueSend(QueueHandle_t q, const void* item, TickType_t wait) {
    (void)wait;
    pthread_mutex_lock(&q->lock);
    const bool room = q->count < q->length;
    if (room) {
        memcpy(q->data + (size_t)((q->head + q->count++) % q->length) * q->item, item, q->item);
        pthread_cond_signal(&q->filled);
    }
    pthread_mutex_unlock(&q->lock);
    return room;
}

BaseType_t xQueueReceive(QueueHandle_t q, void* item, TickType_t wait) {
    const struct timespec until = deadline(wait == portMAX_DELAY ? 1000000 : wait);
    pthread_mutex_lock(&q->lock);
    while (q->count == 0 && wait != 0 && pthread_cond_timedwait(&q->filled, &q->lock, &until) == 0) {
    }
    const bool got = q->count > 0;
    if (got) {
        memcpy(item, q->data + (size_t)q->head * q->item, q->item);
        q->head = (q->head + 1) % q->length;
        q->count--;
    }
    pthread_mutex_unlock(&q->lock);
    return got;
}

struct sim_task {
    void (*code)(void*);
    void*           arg;
    pthread_mutex_t lock;
    pthread_cond_t  told;
    uint32_t        value;
};
static _Thread_local struct sim_task* self;

static void* task_main(void* arg) {
    self = arg;
    self->code(self->arg);
    return NULL;
}

BaseType_t xTaskCreatePinnedToCore(void (*code)(void*), const char* name, uint32_t stack, void* arg, unsigned priority,
                                   TaskHandle_t* handle, int core) {
    (void)name, (void)stack, (void)priority, (void)core;
    struct sim_task* t = calloc(1, sizeof(*t));
    t->code            = code;
    t->arg             = arg;
    pthread_mutex_init(&t->lock, NULL);
    pthread_cond_init(&t->told, NULL);
    pthread_t thread;
    pthread_create(&thread, NULL, task_main, t);
    pthread_detach(thread);
    if (handle != NULL) {
        *handle = t;
    }
    return pdPASS;
}

void vTaskDelete(TaskHandle_t task) {
    if (task == NULL) {
        pthread_exit(NULL);
    }
}
void         vTaskDelay(TickType_t ticks) { usleep(ticks * 1000); }
TaskHandle_t xTaskGetCurrentTaskHandle(void) { return self; }

BaseType_t xTaskNotify(TaskHandle_t t, uint32_t value, eNotifyAction action) {
    (void)action;
    pthread_mutex_lock(&t->lock);
    t->value = value;
    pthread_cond_signal(&t->told);
    pthread_mutex_unlock(&t->lock);
    return pdPASS;
}

uint32_t ulTaskNotifyTake(BaseType_t clear, TickType_t wait) {
    (void)clear, (void)wait;
    pthread_mutex_lock(&self->lock);
    while (self->value == 0) {
        pthread_cond_wait(&self->told, &self->lock);
    }
    const uint32_t v = self->value;
    self->value      = 0;
    pthread_mutex_unlock(&self->lock);
    return v;
}

// The board

static QueueHandle_t bsp_queue;

esp_err_t bsp_input_get_queue(QueueHandle_t* out) {
    *out = bsp_queue;
    return ESP_OK;
}
esp_err_t bsp_power_set_usb_host_boost_enabled(bool enable) {
    (void)enable;
    return ESP_OK;
}
const char* esp_err_to_name(esp_err_t err) { return err == ESP_OK ? "ESP_OK" : "an error"; }
static int  volume = 100;
void        tpk_audio_set_volume(int percent) { volume = percent; }
int         tpk_audio_get_volume(void) { return volume; }
void        ty_tanmatsu_leave(void) { printf("usb_sim: leave\n"); }

// The USB host library and the HID class driver

typedef enum { STADIA, DS4, XBOX, XINPUT, MOUSE } kind_t;

struct hid_interface {
    const char*              name;
    const char*              plugs;  // the device it belongs to
    kind_t                   kind;
    uint16_t                 vid, pid;
    uint8_t                  sub_class, proto;
    const uint8_t*           desc;
    size_t                   desc_len;
    bool                     in, started;
    hid_host_device_config_t config;
    uint8_t                  report[64];
    size_t                   length;
};
typedef struct hid_interface interface_t;

static interface_t interfaces[] = {
    {"Stadia pad", "stadia", STADIA, 0x18d1, 0x9400, 0, 0, gamepad1_desc, sizeof(gamepad1_desc)},
    {"DualShock 4 clone", "ds4", DS4, 0x054c, 0x05c4, 0, 0, gamepad2_desc, sizeof(gamepad2_desc)},
    {"Xbox pad with HID", "xbox", XBOX, 0x045e, 0x0b13, 0, 0, gamepad5_desc, sizeof(gamepad5_desc)},
    // Its interface is of the vendor's class (FF/5D/01): the HID driver never
    // tells of it, so there is no descriptor and no report to give.
    {"Xbox 360 pad", "xinput", XINPUT, 0x045e, 0x028e, 0, 0, NULL, 0},
    {"mouse", "mouse", MOUSE, 0x145f, 0x01ac, 1, 2, mouse2_desc, sizeof(mouse2_desc)},
};
#define INTERFACES (sizeof(interfaces) / sizeof(interfaces[0]))

static hid_host_driver_config_t driver;
static volatile bool            installed;

esp_err_t usb_host_install(const usb_host_config_t* config) {
    (void)config;
    return ESP_OK;
}
esp_err_t usb_host_uninstall(void) { return ESP_OK; }
esp_err_t usb_host_device_free_all(void) { return ESP_OK; }
esp_err_t usb_host_lib_info(usb_host_lib_info_t* info) {
    info->num_devices = 0;
    for (size_t i = 0; i < INTERFACES; i++) {
        info->num_devices += interfaces[i].in;
    }
    return ESP_OK;
}
esp_err_t usb_host_lib_handle_events(uint32_t wait, uint32_t* flags) {
    (void)wait;
    *flags = 0;
    sleep(1);
    return ESP_OK;
}
esp_err_t hid_host_install(const hid_host_driver_config_t* config) {
    driver    = *config;
    installed = true;
    return ESP_OK;
}
esp_err_t hid_host_uninstall(void) { return ESP_OK; }
esp_err_t hid_host_device_open(hid_host_device_handle_t h, const hid_host_device_config_t* config) {
    h->config = *config;
    return ESP_OK;
}
esp_err_t hid_host_device_close(hid_host_device_handle_t h) {
    h->started = false;
    return ESP_OK;
}
esp_err_t hid_host_device_start(hid_host_device_handle_t h) {
    h->started = true;
    return ESP_OK;
}
esp_err_t hid_host_device_get_params(hid_host_device_handle_t h, hid_host_dev_params_t* p) {
    *p = (hid_host_dev_params_t){.addr = 1, .iface_num = 0, .sub_class = h->sub_class, .proto = h->proto};
    return ESP_OK;
}
esp_err_t hid_host_get_device_info(hid_host_device_handle_t h, hid_host_dev_info_t* info) {
    memset(info, 0, sizeof(*info));
    info->VID = h->vid;
    info->PID = h->pid;
    for (size_t i = 0; h->name[i] != '\0' && i < HID_STR_DESC_MAX_LENGTH - 1; i++) {
        info->iProduct[i] = (wchar_t)h->name[i];
    }
    return ESP_OK;
}
uint8_t* hid_host_get_report_descriptor(hid_host_device_handle_t h, size_t* length) {
    *length = h->desc_len;
    return (uint8_t*)(uintptr_t)h->desc;
}
esp_err_t hid_host_device_get_raw_input_report_data(hid_host_device_handle_t h, uint8_t* data, size_t size,
                                                    size_t* length) {
    *length = h->length < size ? h->length : size;
    memcpy(data, h->report, *length);
    return ESP_OK;
}
esp_err_t hid_class_request_set_idle(hid_host_device_handle_t h, uint8_t duration, uint8_t id) {
    (void)h, (void)duration, (void)id;
    return ESP_OK;
}
esp_err_t hid_class_request_set_protocol(hid_host_device_handle_t h, hid_report_protocol_t protocol) {
    (void)h, (void)protocol;
    return ESP_OK;
}
esp_err_t hid_class_request_set_report(hid_host_device_handle_t h, uint8_t type, uint8_t id, uint8_t* report,
                                       size_t length) {
    (void)h, (void)type, (void)id, (void)report, (void)length;
    return ESP_OK;
}

// The devices

static uint32_t buttons;
static int      stick_x, stick_y;

static uint8_t hat(uint8_t centred) {
    static const uint8_t around[16] = {
        [1] = 0, [1 | 8] = 1, [8] = 2, [8 | 2] = 3, [2] = 4, [2 | 4] = 5, [4] = 6, [4 | 1] = 7};
    const unsigned at = (buttons / TYP_PAD_UP) & 15;  // up, down, left, right
    return at == 0 ? centred : around[at];
}

static bool down(uint32_t bit) { return (buttons & bit) != 0; }

// The bytes as the real pads send them.
static void make_report(interface_t* h) {
    uint8_t* r = h->report;
    memset(r, 0, sizeof(h->report));
    switch (h->kind) {
        case STADIA:
            r[0] = 3;
            r[1] = hat(8);
            // from bit 4 of the second byte: usages 18 17 20 19, 13 12 11 15, 14 8 7 5, 4 2 1
            r[2] = (uint8_t)((down(TYP_PAD_RT) ? 0x04 : 0) | (down(TYP_PAD_LT) ? 0x08 : 0) |
                             (down(TYP_PAD_START) ? 0x20 : 0) | (down(TYP_PAD_BACK) ? 0x40 : 0));
            r[3] = (uint8_t)((down(TYP_PAD_RB) ? 0x02 : 0) | (down(TYP_PAD_LB) ? 0x04 : 0) |
                             (down(TYP_PAD_Y) ? 0x08 : 0) | (down(TYP_PAD_X) ? 0x10 : 0) |
                             (down(TYP_PAD_B) ? 0x20 : 0) | (down(TYP_PAD_A) ? 0x40 : 0));
            r[4] = (uint8_t)(128 + stick_x);
            r[5] = (uint8_t)(128 + stick_y);
            r[6] = r[7] = 128;
            r[8]        = down(TYP_PAD_LT) ? 255 : 0;
            r[9]        = down(TYP_PAD_RT) ? 255 : 0;
            h->length   = 11;
            break;
        case DS4:
            r[0] = 1;
            r[1] = (uint8_t)(128 + stick_x);
            r[2] = (uint8_t)(128 + stick_y);
            r[3] = r[4] = 128;
            r[5]        = (uint8_t)(hat(8) | (down(TYP_PAD_X) ? 0x10 : 0) | (down(TYP_PAD_A) ? 0x20 : 0) |
                             (down(TYP_PAD_B) ? 0x40 : 0) | (down(TYP_PAD_Y) ? 0x80 : 0));
            r[6]        = (uint8_t)((down(TYP_PAD_LB) ? 1 : 0) | (down(TYP_PAD_RB) ? 2 : 0) | (down(TYP_PAD_LT) ? 4 : 0) |
                             (down(TYP_PAD_RT) ? 8 : 0) | (down(TYP_PAD_BACK) ? 16 : 0) | (down(TYP_PAD_START) ? 32 : 0));
            r[8]        = down(TYP_PAD_LT) ? 255 : 0;
            r[9]        = down(TYP_PAD_RT) ? 255 : 0;
            h->length   = 64;
            break;
        case XBOX: {
            // sixteen bit sticks, ten bit triggers, a hat from 1 with 0 at rest, buttons 1 to 15
            const uint16_t v[6] = {(uint16_t)(32768 + stick_x * 256), (uint16_t)(32768 + stick_y * 256), 32768, 32768,
                                   down(TYP_PAD_LT) ? 1023 : 0, down(TYP_PAD_RT) ? 1023 : 0};
            r[0]                = 1;
            memcpy(r + 1, v, sizeof(v));
            r[13]     = (uint8_t)((hat(255) + 1) & 15);
            r[14]     = (uint8_t)((down(TYP_PAD_A) ? 1 : 0) | (down(TYP_PAD_B) ? 2 : 0) | (down(TYP_PAD_X) ? 8 : 0) |
                             (down(TYP_PAD_Y) ? 16 : 0) | (down(TYP_PAD_LB) ? 64 : 0) | (down(TYP_PAD_RB) ? 128 : 0));
            r[15]     = (uint8_t)((down(TYP_PAD_BACK) ? 4 : 0) | (down(TYP_PAD_START) ? 8 : 0));
            h->length = 17;
            break;
        }
        case XINPUT:
            break;
        case MOUSE:
            r[0]      = 1;
            h->length = 5;
            break;
    }
}

static void send(interface_t* h) {
    if (h->in && h->started) {
        make_report(h);
        h->config.callback(h, HID_HOST_INTERFACE_EVENT_INPUT_REPORT, h->config.callback_arg);
    }
}

typedef struct {
    unsigned ms;
    char     what[8], name[12];
    int      a, b;
} step_t;
static step_t   steps[512];
static size_t   step_count, step_next;
static uint32_t (*clock_ms)(void);

static void* devices_main(void* arg) {
    (void)arg;
    bool announced[INTERFACES] = {0};
    for (;;) {
        bool changed = false;
        while (step_next < step_count && steps[step_next].ms <= clock_ms()) {
            const step_t* s = &steps[step_next++];
            if (strcmp(s->what, "pad") == 0) {
                buttons = (uint32_t)s->a;
            } else if (strcmp(s->what, "stick") == 0) {
                stick_x = s->a;
                stick_y = s->b;
            }
            for (size_t i = 0; i < INTERFACES; i++) {
                if (strcmp(interfaces[i].plugs, s->name) == 0) {
                    interfaces[i].in = strcmp(s->what, "plug") == 0;
                }
            }
            changed = true;
        }
        for (size_t i = 0; installed && i < INTERFACES; i++) {
            interface_t* h = &interfaces[i];
            if (h->kind == XINPUT) {
                continue;
            }
            if (h->in && !announced[i]) {
                printf("usb_sim: %u ms: %s in\n", clock_ms(), h->name);
                driver.callback(h, HID_HOST_DRIVER_EVENT_CONNECTED, driver.callback_arg);
            } else if (!h->in && announced[i]) {
                printf("usb_sim: %u ms: %s out\n", clock_ms(), h->name);
                h->config.callback(h, HID_HOST_INTERFACE_EVENT_DISCONNECTED, h->config.callback_arg);
            }
            announced[i] = h->in;
            // A Stadia pad reports a change; the DualShock 4 reports all the time.
            if (h->kind == DS4 || changed) {
                send(h);
            }
        }
        usleep(4000);
    }
    return NULL;
}

bool usb_sim_start(const char* path, uint32_t (*now_ms)(void)) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char line[160];
    while (fgets(line, sizeof(line), f) != NULL && step_count < sizeof(steps) / sizeof(steps[0])) {
        step_t s = {0};
        if (line[0] == '#' || sscanf(line, "%u %7s", &s.ms, s.what) != 2) {
            continue;
        }
        if (strcmp(s.what, "plug") == 0 || strcmp(s.what, "unplug") == 0) {
            sscanf(line, "%*u %*s %11s", s.name);
        } else if (strcmp(s.what, "pad") == 0 || strcmp(s.what, "stick") == 0) {
            sscanf(line, "%*u %*s %d %d", &s.a, &s.b);
        } else {
            continue;
        }
        steps[step_count++] = s;
    }
    fclose(f);
    clock_ms  = now_ms;
    bsp_queue = xQueueCreate(32, sizeof(bsp_input_event_t));
    usb_mouse_start();
    ty_input_start();
    pthread_t thread;
    pthread_create(&thread, NULL, devices_main, NULL);
    pthread_detach(thread);
    return true;
}
