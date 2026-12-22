/*
 * display.h - Task 5: results display on the microcontroller (LCD Keypad Shield)
 *
 * Everything for the LCD, the shield buttons and the menu lives in display.c.
 *
 * HOW TO USE IT FROM main.c
 *     Display_Init();                               once at start-up
 *     Display_Poll();                               every pass of the main loop (reads the buttons)
 *     Display_ShowSpeed(speed_mps, freq_hz);        whenever a new measurement arrives
 *     Display_ShowDebug("line one", "line two");    optional: teammates can show debug text
 *
 * BUTTONS (LCD Keypad Shield)
 *     At startup: UP/DOWN choose source, RIGHT confirms, then choose units.
 *     RIGHT = select / open menu      LEFT = back (main screen: reset peak)
 *     UP / DOWN = previous / next item or value (main screen: change unit)
 *     (the SELECT button is not used - on a 3.3 V board it cannot be told apart from "no button")
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/* ===================== SETTINGS YOU MAY WANT TO CHANGE ===================== */
#define DISPLAY_DEBUG_HOLD_MS       2000u   /* how long Display_ShowDebug text stays on screen */
#define DISPLAY_TEST_FIXED_SPEED_MPS 0.0f   /* > 0 = ignore real readings and show this fixed
                                               speed (handy for showing the unit menu working) */

/* Shield button ladder on A0 (PA0). ADC is 12 bit: 0..4095 = 0..3.3 V.
 * If a button is not recognised, send 'k' in the Serial Monitor to see the raw
 * number while holding it, then adjust these limits.                             */
#define DISPLAY_KEY_LIMIT_RIGHT     440u    /* below this = RIGHT                  */
#define DISPLAY_KEY_LIMIT_UP        1440u   /* below this = UP                     */
#define DISPLAY_KEY_LIMIT_DOWN      2530u   /* below this = DOWN                   */
#define DISPLAY_KEY_LIMIT_LEFT      3580u   /* below this = LEFT, above = nothing  */

#ifdef PROTEUS_F401
/* F401 (Proteus) LCD wiring: LM016L on port B, RW to GND */
#define DISPLAY_RS_PORT GPIOB
#define DISPLAY_RS_PIN  GPIO_PIN_0
#define DISPLAY_E_PORT  GPIOB
#define DISPLAY_E_PIN   GPIO_PIN_1
#define DISPLAY_D4_PORT GPIOB
#define DISPLAY_D4_PIN  GPIO_PIN_12
#define DISPLAY_D5_PORT GPIOB
#define DISPLAY_D5_PIN  GPIO_PIN_13
#define DISPLAY_D6_PORT GPIOB
#define DISPLAY_D6_PIN  GPIO_PIN_14
#define DISPLAY_D7_PORT GPIOB
#define DISPLAY_D7_PIN  GPIO_PIN_15
/* F401 (Proteus) buttons to GND: PB5 UP, PB6 DOWN, PB7 RIGHT (select), PB8 LEFT (back) */
#else
/* LCD wiring (standard shield on the Nucleo Arduino pins) */
#define DISPLAY_RS_PORT GPIOA
#define DISPLAY_RS_PIN  GPIO_PIN_9    /* D8  */
#define DISPLAY_E_PORT  GPIOC
#define DISPLAY_E_PIN   GPIO_PIN_7    /* D9  */
#define DISPLAY_D4_PORT GPIOB
#define DISPLAY_D4_PIN  GPIO_PIN_5    /* D4  */
#define DISPLAY_D5_PORT GPIOB
#define DISPLAY_D5_PIN  GPIO_PIN_4    /* D5  */
#define DISPLAY_D6_PORT GPIOB
#define DISPLAY_D6_PIN  GPIO_PIN_10   /* D6  */
#define DISPLAY_D7_PORT GPIOA
#define DISPLAY_D7_PIN  GPIO_PIN_8    /* D7  */
#define DISPLAY_BL_PORT GPIOB
#define DISPLAY_BL_PIN  GPIO_PIN_6    /* D10 backlight */
#endif /* PROTEUS_F401 */
/* =========================================================================== */

typedef enum { DISPLAY_UNIT_MPS = 0, DISPLAY_UNIT_KMH, DISPLAY_UNIT_MPH, DISPLAY_UNIT_COUNT } DisplayUnit_t;
typedef enum { DISPLAY_KEY_NONE = 0, DISPLAY_KEY_NEXT, DISPLAY_KEY_PREV,
               DISPLAY_KEY_SELECT, DISPLAY_KEY_BACK } DisplayKey_t;

typedef enum { DISPLAY_SOURCE_ADC = 0, DISPLAY_SOURCE_COMPARATOR,
               DISPLAY_SOURCE_COUNT } DisplaySource_t;

/* ---- the functions other tasks call ---- */
DisplaySource_t Display_GetSource(void);
const char *Display_SourceName(DisplaySource_t source);
uint8_t Display_IsReady(void); /* source AND units confirmed */
void  Display_Init(void);
void  Display_Poll(void);
void  Display_ShowSpeed(float speed_mps, float freq_hz);   /* speed in m/s IN, shown in the chosen unit */
void  Display_ShowDebug(const char *line1, const char *line2); /* up to 16 characters per line */

/* ---- helpers (also used by the PC test) ---- */
float         Display_ConvertSpeed(float speed_mps, DisplayUnit_t unit);   /* m/s -> chosen unit */
const char   *Display_UnitName(DisplayUnit_t unit);
DisplayUnit_t Display_GetUnit(void);
void          Display_SetUnit(DisplayUnit_t unit);
void          Display_HandleKey(DisplayKey_t key);          /* what a button press does */
void          Display_RenderLines(char line1[17], char line2[17]);  /* the text for the 2 rows */
void          Display_FormatLog(char *out, int n, float freq_hz, float speed_mps);
void          Display_ResetState(void);                     /* defaults (used by Display_Init) */
#endif
