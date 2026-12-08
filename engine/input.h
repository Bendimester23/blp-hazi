//
// Created by csgor on 2026. 12. 02..
//

#ifndef BLP_HAZI_INPUT_H
#define BLP_HAZI_INPUT_H
#include "error.h"
#include "raylib.h"
#include "stdint.h"

// #define INPUT_MAX_KEYS (4)
#define BAUD_RATE (B9600)
#define MESSAGE_LENGTH (8)
#define PORT_NAME "/dev/ttyACM0"
#define RX_BUF_SIZE (256)
#define PACKET_SIZE (6)
#define CMD_KEYCHANGE (0x01)

// az értékek megegyeznek a mikrokontroller által küldött kódokkal
typedef enum {
    INPUT_NONE = 0,
    INPUT_UP = 1,
    INPUT_DOWN = 2,
    INPUT_LEFT = 3,
    INPUT_RIGHT = 4,
    INPUT_SHOOT = 5
} input_t;

// ezt lehet, hogy semmire nem fogom használni, és csak benne felejtem a kódban
static struct {
    KeyboardKey keyboard_key;
    uint8_t cmd;
    input_t input;
} keymap[] = {
    {.keyboard_key = KEY_A, .cmd = 0x03, .input = INPUT_LEFT},
    {.keyboard_key = KEY_D, .cmd = 0x04, .input = INPUT_RIGHT},
    {.keyboard_key = KEY_W, .cmd = 0x01, .input = INPUT_UP},
    {.keyboard_key = KEY_S, .cmd = 0x02, .input = INPUT_DOWN},
    {.keyboard_key = KEY_J, .cmd = 0x05, .input = INPUT_SHOOT}
};

typedef enum: uint8_t {
    KE_UP = 0,
    KE_DOWN,
    KE_CHANGE,
    MISSING
} key_event_type_t;


err_t input_init();

err_t input_close();

bool input_is_down(input_t input);


#endif //BLP_HAZI_INPUT_H
