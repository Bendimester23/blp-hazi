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
    INPUT_SHOOT = 5,
    INPUT_BACK = 6
} input_t;

typedef enum: uint8_t {
    HWK_NONE = 0,
    HWK_UP,
    HWK_DOWN,
    HWK_LEFT,
    HWK_RIGHT,
    HWK_B,
    HWK_A
} hw_key_t;

// ezt lehet, hogy semmire nem fogom használni, és csak benne felejtem a kódban
static struct {
    KeyboardKey keyboard_key;
    uint8_t keypad_btn;
    input_t input;
} keymap[] = {
    {.keyboard_key = KEY_A, .keypad_btn = HWK_LEFT, .input = INPUT_LEFT},
    {.keyboard_key = KEY_D, .keypad_btn = HWK_RIGHT, .input = INPUT_RIGHT},
    {.keyboard_key = KEY_W, .keypad_btn = HWK_UP, .input = INPUT_UP},
    {.keyboard_key = KEY_S, .keypad_btn = HWK_DOWN, .input = INPUT_DOWN},
    {.keyboard_key = KEY_J, .keypad_btn = HWK_A, .input = INPUT_SHOOT},
    // L random ass billentyű
    {.keyboard_key = KEY_L, .keypad_btn = HWK_B, .input = INPUT_BACK}
};

typedef enum: uint8_t {
    KE_UP = 0,
    KE_DOWN,
    KE_CHANGE,
    MISSING
} key_event_type_t;


err_t input_init();

err_t input_close();

///Input is held down
///
/// @param input input to check
/// @return true if the specified input is held down
bool input_is_down(input_t input);

/// Input pressed down right in this frame
///
/// @param input input to check
/// @return true if the specified input has just been pressed
bool input_is_pressed(input_t input);

void input_begin_frame();

void input_end_frame();

#endif //BLP_HAZI_INPUT_H
