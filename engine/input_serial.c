//
// Created by csgor on 2026. 12. 02..
//
#include "input.h"
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <linux/limits.h>

static int fd;

static void handle_packet(uint8_t *buf, input_t *input) {
    if (buf[0] == CMD_KEYCHANGE) {
        const key_event_type_t event_type = buf[1];
        const uint8_t key = buf[2];

        input_t input_change = INPUT_NONE;
        for (size_t i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++) {
            if (keymap[i].cmd == key) {
                input_change = keymap[i].input;
            }
        }
        if (event_type == KE_DOWN) {
            for (size_t i = 0; i < INPUT_MAX_KEYS; i++) {
                if (input[i] == INPUT_NONE) {
                    input[i] = input_change;
                    break;
                }
            }
        } else if (event_type == KE_UP) {
            for (size_t i = 0; i < INPUT_MAX_KEYS; i++) {
                if (input[i] == input_change) {
                    input[i] = INPUT_NONE;
                    break;
                }
            }
        }
    }
}

err_t input_init() {
    fd = open(PORT_NAME, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd == -1) {
        perror("open");
        return ERR_OTHER;
    }

    struct termios term = {0};
    if (tcgetattr(fd, &term) != 0) {
        close(fd);
        return ERR_OTHER;
    }

    cfsetispeed(&term, BAUD_RATE);
    cfsetospeed(&term, BAUD_RATE);

    term.c_cflag |= (CLOCAL | CREAD);
    term.c_cflag &= ~(CSTOPB | CRTSCTS);
    term.c_cc[VMIN] = 0;
    term.c_cc[VTIME] = 0;

    tcflush(fd, TCIFLUSH);
    if (tcsetattr(fd, TCSANOW, &term) != 0) {
        close(fd);
        return ERR_OTHER;
    };
    return ERR_OK;
}

err_t input_get(input_t *input) {
    static uint8_t buf[RX_BUF_SIZE];
    static size_t len = 0;

    while (len < RX_BUF_SIZE) {
        ssize_t n = read(fd, buf + len, sizeof(buf) - len);
        if (n > 0) {
            len += (size_t) n;
        } else if (n < 0) {
            return ERR_OTHER;
        } else {
            break;
        }
    }

    while (len >= PACKET_SIZE) {
        uint8_t sum = 0;
        for (size_t i = 0; i < PACKET_SIZE; i++) {
            sum += buf[i];
        }

        //TODO checksum ellenőrzés
        if (1) {
            handle_packet(buf, input);
            memmove(buf, buf + PACKET_SIZE, len - PACKET_SIZE);
            len -= PACKET_SIZE;
        } else {
        }
    }
    return ERR_OK;
}

err_t input_close() {
    close(fd);
}
