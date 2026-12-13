//
// Created by csgor on 2026. 12. 02..
//
#include "input.h"
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include <poll.h>
#include "../opts.h"


static int fd = -1;
static pthread_t serial_thread;
static atomic_bool running = false;
static atomic_uint keymask = 0;
static atomic_uint pressmask = 0;
static atomic_uint temp_pressmask = 0;

//Align to 1 byte(no padding)
#pragma pack(push, 1)

typedef union {
    struct {
        uint8_t magic;
        uint8_t id;

        union {
            struct {
                key_event_type_t type;
                hw_key_t key;
                uint8_t intensity;
            } key_event;

            struct {
                uint8_t version;
                uint8_t num_buttons;
                uint8_t flags;
            } info;

            uint8_t raw_data[3];
        };

        int8_t crc;
    };
    uint8_t raw[6];
} outbound_packet_t;

#pragma pack(pop)

static int8_t calculate_packet_checksum(outbound_packet_t pck) {
    return ((int8_t)0x7f) - pck.id - pck.raw_data[0] - pck.raw_data[1] - pck.raw_data[2];
}

static void* serial_worker(void* arg) {
    (void)arg;
    struct pollfd pfd = {
        .fd = fd,
        .events = POLLIN
    };

    while (running) {
        const int ret = poll(&pfd, 1, 100);
        if (ret > 0 && pfd.revents & POLLIN) {
            static uint8_t buf[RX_BUF_SIZE];
            static size_t len = 0;

            while (len < RX_BUF_SIZE) {
                const ssize_t n = read(fd, buf + len, sizeof(buf) - len);
                if (n > 0) {
                    len += (size_t) n;
                } else if (n < 0) {
                    perror("Serial read failed");
                    keymask = 0;
                    running = false;
                    return NULL;
                } else {
                    break;
                }
            }

            while (len >= PACKET_SIZE) {
                outbound_packet_t pck = {0};
                for (size_t i = 0; i < PACKET_SIZE; i++) {
                    pck.raw[i] = buf[i];
                }
                uint8_t sum = 0;
                for (size_t i = 0; i < PACKET_SIZE; i++) {
                    sum += buf[i];
                }

                //TODO checksum ellenőrzés
                if (1) {
                    switch (pck.key_event.type) {
                    case KE_DOWN: {
                        keymask |= (1u << pck.key_event.key);
                        temp_pressmask |= (1u << pck.key_event.key);
                        break;
                    }
                    case KE_UP: {
                        keymask &= ~(1u << pck.key_event.key);
                        break;
                    }
                    default:
                    }
                    memmove(buf, buf + PACKET_SIZE, len - PACKET_SIZE);
                    len -= PACKET_SIZE;
                } else {
                }
            }
        }
    }
    return NULL;
}

extern config_t cfg;

err_t input_init() {
    // majd lehet, kéne egy serial_init függvény az olvashatóság kedvéért
    fd = open(cfg.device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd == -1) {
        perror("open");
        return ERR_OTHER;
    }

    struct termios term = {0};
    if (tcgetattr(fd, &term) != 0) {
        close(fd);
        fd = -1;
        return ERR_OTHER;
    }

    term.c_ispeed = BAUD_RATE;
    term.c_ospeed = BAUD_RATE;

    term.c_cflag |= (CLOCAL | CREAD);
    term.c_cflag &= ~(CSTOPB | CRTSCTS);
    term.c_cc[VMIN] = 0;
    term.c_cc[VTIME] = 0;

    tcflush(fd, TCIFLUSH);
    if (tcsetattr(fd, TCSANOW, &term) != 0) {
        close(fd);
        fd = -1;
        return ERR_OTHER;
    };

    running = true;
    if (pthread_create(&serial_thread, nullptr, &serial_worker, nullptr) != 0) {
        close(fd);
        fd = -1;
        return ERR_OTHER;
    }

    return ERR_OK;
}

bool input_is_down(const input_t input) {
    return (keymask & (1u << input)) != 0;
}

bool input_is_pressed(const input_t input) {
    return (pressmask & (1u << input)) != 0;
}

void input_begin_frame() {
    pressmask = temp_pressmask;
    temp_pressmask = 0;
}

void input_end_frame() {
    pressmask = 0;
}

// nem tom ebbe kell-e egyáltalán hibakezelés
err_t input_close() {
    if (fd < 0) {
        return ERR_OK;
    }
    running = false;
    pthread_join(serial_thread, nullptr);
    close(fd);
    fd = -1;
    return ERR_OK;
}
