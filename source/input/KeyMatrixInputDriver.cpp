#ifdef INPUTDRIVER_MATRIX_TYPE

#include "input/KeyMatrixInputDriver.h"
#include "Arduino.h"
#include "util/ILog.h"

// PICOmputer S3 keyboard matrix
#if INPUTDRIVER_MATRIX_TYPE == 1

constexpr byte keys_cols[] = { 11, 12, 13, 14, 15, 17, 16, 18, 33, 10, 7, 5 };
constexpr byte keys_rows[] = { 34, 6, 8, 9 };

#define KEY_SHIFT 0x1a
#define KEY_SYM   0x16

constexpr unsigned char KeyMap[4][sizeof(keys_rows)][sizeof(keys_cols)] = {
    {
        { LV_KEY_ESC,   'q',  'w',  'e',  'r', 't', 'y', 'u', 'i', 'o',         'p',         LV_KEY_BACKSPACE  },
        { LV_KEY_NEXT,  'a',  's',  'd',  'f', 'g', 'h', 'j', 'k', 'l',         '\'',        LV_KEY_ENTER      },
        { KEY_SHIFT,    'z',  'x',  'c',  'v', 'b', 'n', 'm', '.', '/',         LV_KEY_UP,   KEY_SHIFT         },
        { KEY_SYM,      0x00, 0x00, 0x00, ' ', ' ', ' ', ' ', ' ', LV_KEY_LEFT, LV_KEY_DOWN, LV_KEY_RIGHT      }
    },
    { // SHIFT

        { LV_KEY_ESC,   'Q',  'W',  'E',  'R', 'T', 'Y', 'U', 'I', 'O',         'P',         LV_KEY_BACKSPACE  },
        { LV_KEY_NEXT,  'A',  'S',  'D',  'F', 'G', 'H', 'J', 'K', 'L',         '"',         LV_KEY_ENTER      },
        { KEY_SHIFT,    'Z',  'X',  'C',  'V', 'B', 'N', 'M', '>', '?',         LV_KEY_UP,   KEY_SHIFT         },
        { KEY_SYM,      0x00, 0x00, 0x00, ' ', ' ', ' ', ' ', ' ', LV_KEY_LEFT, LV_KEY_DOWN, LV_KEY_RIGHT      }
    },
    { // SYM

        { '`',          '1',  '2',  '3',  'R', 'T', 'Y', '-', '=',  '[',         ']',         LV_KEY_BACKSPACE },
        { LV_KEY_NEXT,  '4',  '5',  '6',  'F', 'G', 'H', 'J', '\\', ';',         '\'',        LV_KEY_ENTER     },
        { KEY_SHIFT,    '7',  '8',  '9',  '0', 'B', 'N', ',', '.',  '/',         LV_KEY_UP,   KEY_SHIFT        },
        { KEY_SYM,      0x00, 0x00, 0x00, ' ', ' ', ' ', ' ', ' ',  LV_KEY_LEFT, LV_KEY_DOWN, LV_KEY_RIGHT     }
    },
    { // SYM + SHIFT

        { '~',          '!',  '@',  '#',  'R', 'T', 'Y', '_', '+', '{',         '}',         LV_KEY_BACKSPACE  },
        { LV_KEY_NEXT,  '$',  '%',  '^',  'F', 'G', 'H', 'J', '|', ':',         '"',         LV_KEY_ENTER      },
        { KEY_SHIFT,    '&',  '*',  '(',  ')', 'B', 'N', '<', '>', '?',         LV_KEY_UP,   KEY_SHIFT         },
        { KEY_SYM,      0x00, 0x00, 0x00, ' ', ' ', ' ', ' ', ' ', LV_KEY_LEFT, LV_KEY_DOWN, LV_KEY_RIGHT      }
    },
};
#endif

KeyMatrixInputDriver::KeyMatrixInputDriver(void) {}

void KeyMatrixInputDriver::init(void)
{
    for (byte i = 0; i < sizeof(keys_rows); i++) {
        pinMode(keys_rows[i], OUTPUT);
        digitalWrite(keys_rows[i], HIGH);
    }
    for (byte i = 0; i < sizeof(keys_cols); i++) {
        pinMode(keys_cols[i], INPUT_PULLUP);
    }

    keyboard = lv_indev_create();
    lv_indev_set_type(keyboard, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(keyboard, keyboard_read);

    if (!inputGroup) {
        inputGroup = lv_group_create();
        lv_group_set_default(inputGroup);
    }
    lv_indev_set_group(keyboard, inputGroup);
}

/******************************************************************
    LV_KEY_NEXT: Focus on the next object
    LV_KEY_PREV: Focus on the previous object
    LV_KEY_ENTER: Triggers LV_EVENT_PRESSED, LV_EVENT_CLICKED, or LV_EVENT_LONG_PRESSED etc. events
    LV_KEY_UP: Increase value or move upwards
    LV_KEY_DOWN: Decrease value or move downwards
    LV_KEY_RIGHT: Increase value or move to the right
    LV_KEY_LEFT: Decrease value or move to the left
    LV_KEY_ESC: Close or exit (E.g. close a Drop down list)
    LV_KEY_DEL: Delete (E.g. a character on the right in a Text area)
    LV_KEY_BACKSPACE: Delete a character on the left (E.g. in a Text area)
    LV_KEY_HOME: Go to the beginning/top (E.g. in a Text area)
    LV_KEY_END: Go to the end (E.g. in a Text area)

    LV_KEY_UP        = 17,  // 0x11
    LV_KEY_DOWN      = 18,  // 0x12
    LV_KEY_RIGHT     = 19,  // 0x13
    LV_KEY_LEFT      = 20,  // 0x14
    LV_KEY_ESC       = 27,  // 0x1B
    LV_KEY_DEL       = 127, // 0x7F
    LV_KEY_BACKSPACE = 8,   // 0x08
    LV_KEY_ENTER     = 10,  // 0x0A, '\n'
    LV_KEY_NEXT      = 9,   // 0x09, '\t'
    LV_KEY_PREV      = 11,  // 0x0B, '
    LV_KEY_HOME      = 2,   // 0x02, STX
    LV_KEY_END       = 3,   // 0x03, ETX
*******************************************************************/

void KeyMatrixInputDriver::keyboard_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    static int layer = 0;
    static bool symOn = false;
    static uint32_t prevkey = 0;

    data->key = 0;
    data->state = LV_INDEV_STATE_RELEASED;

    if (INPUTDRIVER_MATRIX_TYPE == 1) {
        // scan for keypresses
        for (byte i = 0; i < sizeof(keys_rows); i++) {
            digitalWrite(keys_rows[i], LOW);
            for (byte j = 0; j < sizeof(keys_cols); j++) {
                if (digitalRead(keys_cols[j]) == LOW) {
                    data->key = (uint32_t)KeyMap[layer][i][j];
                    break;
                }
            }
            digitalWrite(keys_rows[i], HIGH);
        }

        // suppress repeating key, only repeat five times/s
        // the enter key is an exception for LONG_PRESSED monitoring
        static uint32_t lastPressed = millis();
        if (data->key != 0 && (data->key == LV_KEY_ENTER || (millis() > lastPressed + 200))) {
            lastPressed = millis();
            prevkey = data->key;

            switch (data->key) {
            case KEY_SHIFT: // Shift
                if (++layer > 2) {
                    layer = 0;
                }
                data->key = 0;
                return; // don't process shift as key input
            default:
                break;
            }
            data->state = LV_INDEV_STATE_PRESSED;
            ILOG_DEBUG("Key 0x%x pressed", data->key);
        } else {
            if (prevkey != 0) {
                data->state = LV_INDEV_STATE_RELEASED;
                data->key = prevkey; // must provide released key here!
                // ILOG_DEBUG("Key 0x%x released", prevkey);
                prevkey = 0;
            }
        }
    }
}

#endif