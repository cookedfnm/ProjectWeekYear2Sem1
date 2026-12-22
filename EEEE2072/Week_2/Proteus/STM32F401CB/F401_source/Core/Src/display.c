/*
 * display.c - Task 5: results display on the microcontroller
 *
 * Contents (top to bottom):
 *   1. LCD driver      - talks to the 16x2 HD44780 screen, 4-bit mode
 *   2. Keypad          - reads the 5 shield buttons through ADC2 on PA0
 *   3. Menu / format   - units, peak hold, limit alarm, smoothing, text for the screen
 *   4. Public functions - Display_Init / Display_Poll / Display_ShowSpeed / Display_ShowDebug
 *
 * ADC2 is used for the buttons on purpose, so ADC1 stays free for the ADC task.
 */
#include "display.h"
#ifndef DISPLAY_HOST_TEST
#include "main.h"
#endif
#include <stdio.h>
#include <string.h>

#ifndef DISPLAY_HOST_TEST
extern UART_HandleTypeDef huart2;   /* USB serial port, made by CubeMX */

/* ======================================================================= */
/* 1. LCD driver                                                           */
/* ======================================================================= */

/* microsecond wait using the CPU cycle counter */
static void wait_us(uint32_t us)
{
#ifdef PROTEUS_F401
    uint32_t start = Port_Now();             /* F401 (Proteus): TIM2 at 1 MHz */
    while ((Port_Now() - start) < us) { }
#else
    uint32_t start = DWT->CYCCNT, ticks = us * (SystemCoreClock / 1000000u);
    while ((DWT->CYCCNT - start) < ticks) { }
#endif
}

static void pin(GPIO_TypeDef *p, uint16_t n, int v)
{
    HAL_GPIO_WritePin(p, n, v ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void lcd_pulse_e(void)
{
    pin(DISPLAY_E_PORT, DISPLAY_E_PIN, 1); wait_us(2);
    pin(DISPLAY_E_PORT, DISPLAY_E_PIN, 0); wait_us(60);
}

static void lcd_write4(uint8_t v)
{
    pin(DISPLAY_D4_PORT, DISPLAY_D4_PIN, v & 1);
    pin(DISPLAY_D5_PORT, DISPLAY_D5_PIN, v & 2);
    pin(DISPLAY_D6_PORT, DISPLAY_D6_PIN, v & 4);
    pin(DISPLAY_D7_PORT, DISPLAY_D7_PIN, v & 8);
    lcd_pulse_e();
}

static void lcd_send(uint8_t v, int is_data)
{
    pin(DISPLAY_RS_PORT, DISPLAY_RS_PIN, is_data);
    lcd_write4(v >> 4);
    lcd_write4(v & 0x0F);
}

static void lcd_clear(void) { lcd_send(0x01, 0); HAL_Delay(3); }

static void lcd_set_cursor(uint8_t row, uint8_t col)
{
    lcd_send((uint8_t)(0x80 | ((row ? 0x40 : 0x00) + col)), 0);
    wait_us(50);
}

static void lcd_print(const char *s) { while (*s) { lcd_send((uint8_t)*s++, 1); } }

/* write both rows, but only the rows that changed (less flicker) */
static void lcd_show_lines(const char *l1, const char *l2)
{
    static char old1[17], old2[17];
    if (strncmp(l1, old1, 16)) { lcd_set_cursor(0, 0); lcd_print(l1); strncpy(old1, l1, 16); }
    if (strncmp(l2, old2, 16)) { lcd_set_cursor(1, 0); lcd_print(l2); strncpy(old2, l2, 16); }
}

static void lcd_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOB_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE();
#ifndef PROTEUS_F401
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* make sure the cycle counter runs */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif

    g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL; g.Speed = GPIO_SPEED_FREQ_LOW;
#ifdef PROTEUS_F401
    g.Pin = DISPLAY_RS_PIN | DISPLAY_E_PIN | DISPLAY_D4_PIN | DISPLAY_D5_PIN |
            DISPLAY_D6_PIN | DISPLAY_D7_PIN;                                  HAL_GPIO_Init(GPIOB, &g);
#else
    g.Pin = DISPLAY_RS_PIN | DISPLAY_D7_PIN;                                  HAL_GPIO_Init(GPIOA, &g);
    g.Pin = DISPLAY_D4_PIN | DISPLAY_D5_PIN | DISPLAY_D6_PIN | DISPLAY_BL_PIN; HAL_GPIO_Init(GPIOB, &g);
    g.Pin = DISPLAY_E_PIN;                                                    HAL_GPIO_Init(GPIOC, &g);
    pin(DISPLAY_BL_PORT, DISPLAY_BL_PIN, 1);          /* backlight on */
#endif
    pin(DISPLAY_E_PORT, DISPLAY_E_PIN, 0);

    HAL_Delay(50);                 /* the LCD needs time after power-up */
    pin(DISPLAY_RS_PORT, DISPLAY_RS_PIN, 0);
    lcd_write4(0x3); HAL_Delay(5); /* wake-up sequence from the datasheet */
    lcd_write4(0x3); wait_us(150);
    lcd_write4(0x3); wait_us(150);
    lcd_write4(0x2); wait_us(150); /* switch to 4-bit mode */
    lcd_send(0x28, 0);             /* 2 lines, 5x8 font */
    lcd_send(0x0C, 0);             /* display on, no cursor */
    lcd_send(0x06, 0);             /* move cursor right when writing */
    lcd_clear();
}

/* ======================================================================= */
/* 2. Keypad (shield buttons on PA0 through ADC2)                          */
/* ======================================================================= */

#ifdef PROTEUS_F401
/* F401 (Proteus): four push buttons to GND instead of the shield's resistor
 * ladder. keypad_read_raw() returns the number the ladder would give, so
 * keypad_decode() and keypad_poll() below are unchanged.                    */
static void keypad_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    g.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
    g.Mode = GPIO_MODE_INPUT; g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &g);
}

static uint16_t keypad_read_raw(void)
{
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7) == GPIO_PIN_RESET) return 200u;   /* RIGHT */
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5) == GPIO_PIN_RESET) return 1000u;  /* UP    */
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_6) == GPIO_PIN_RESET) return 2000u;  /* DOWN  */
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8) == GPIO_PIN_RESET) return 3000u;  /* LEFT  */
    return 4095u;                                                            /* none  */
}
#else
static void keypad_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    g.Pin = GPIO_PIN_0; g.Mode = GPIO_MODE_ANALOG_ADC_CONTROL; g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);

    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;                     /* clock for the ADCs */
    (void)RCC->AHB2ENR;
    ADC123_COMMON->CCR = (ADC123_COMMON->CCR & ~ADC_CCR_CKMODE) | ADC_CCR_CKMODE; /* HCLK/4 */

    ADC2->CR &= ~ADC_CR_DEEPPWD;                           /* wake up */
    ADC2->CR |= ADC_CR_ADVREGEN;                           /* voltage regulator on */
    wait_us(30);
    ADC2->CR &= ~ADC_CR_ADCALDIF;
    ADC2->CR |= ADC_CR_ADCAL;                              /* self-calibrate */
    while (ADC2->CR & ADC_CR_ADCAL) { }
    ADC2->ISR |= ADC_ISR_ADRDY;
    ADC2->CR |= ADC_CR_ADEN;                               /* switch on */
    while (!(ADC2->ISR & ADC_ISR_ADRDY)) { }

    ADC2->SMPR1 |= (7u << ADC_SMPR1_SMP5_Pos);             /* slow sample: buttons are high impedance */
    ADC2->SQR1 = (5u << ADC_SQR1_SQ1_Pos);                 /* one conversion: channel 5 = PA0 */
}

static uint16_t keypad_read_raw(void)
{
    ADC2->CR |= ADC_CR_ADSTART;
    while (!(ADC2->ISR & ADC_ISR_EOC)) { }
    return (uint16_t)ADC2->DR;
}
#endif /* PROTEUS_F401 */

static DisplayKey_t keypad_decode(uint16_t v)
{
    if (v < DISPLAY_KEY_LIMIT_RIGHT) return DISPLAY_KEY_SELECT;   /* Right */
    if (v < DISPLAY_KEY_LIMIT_UP)    return DISPLAY_KEY_PREV;     /* Up    */
    if (v < DISPLAY_KEY_LIMIT_DOWN)  return DISPLAY_KEY_NEXT;     /* Down  */
    if (v < DISPLAY_KEY_LIMIT_LEFT)  return DISPLAY_KEY_BACK;     /* Left  */
    return DISPLAY_KEY_NONE;
}

/* returns a key ONCE per press (30 ms debounce), otherwise DISPLAY_KEY_NONE */
static DisplayKey_t keypad_poll(void)
{
    static DisplayKey_t stable = DISPLAY_KEY_NONE, candidate = DISPLAY_KEY_NONE;
    static uint32_t since;
    uint32_t now = HAL_GetTick();
    DisplayKey_t k = keypad_decode(keypad_read_raw());

    if (k != candidate) { candidate = k; since = now; return DISPLAY_KEY_NONE; }
    if ((now - since) < 30u || candidate == stable) return DISPLAY_KEY_NONE;
    stable = candidate;
    return stable;
}

/* ======================================================================= */
/* 3. Menu, unit conversion and the text shown on the screen               */
/* ======================================================================= */

#endif /* !DISPLAY_HOST_TEST: LCD and keypad hardware */

typedef enum { SCR_SOURCE, SCR_UNITS, SCR_MAIN, SCR_MENU, SCR_EDIT } Screen_t;
enum { IT_SOURCE, IT_UNITS, IT_PEAK, IT_LIMIT, IT_EXIT, IT_COUNT };

static const char *const k_unit_name[DISPLAY_UNIT_COUNT] = { "m/s", "km/h", "mph" };
static const float       k_unit_scale[DISPLAY_UNIT_COUNT] = { 1.0f, 3.6f, 2.2369363f };
static const char *const k_item_name[IT_COUNT] =
    { "Source", "Units", "Peak hold", "Limit alarm", "Exit menu" };
static const uint8_t k_limits[] = { 0, 10, 15, 20, 25 };    /* km/h, 0 = alarm off */
#define N_LIMITS (sizeof(k_limits) / sizeof(k_limits[0]))

static Screen_t screen;
static DisplaySource_t source, pending_source;
static uint8_t setup_complete;
static const char *const k_source_name[DISPLAY_SOURCE_COUNT] = { "ADC", "Comparator" };

DisplaySource_t Display_GetSource(void) { return source; }
const char *Display_SourceName(DisplaySource_t s)
{
    return ((unsigned)s < DISPLAY_SOURCE_COUNT) ? k_source_name[s] : "?";
}
uint8_t Display_IsReady(void)
{
    return setup_complete && screen != SCR_SOURCE && screen != SCR_UNITS;
}
static uint8_t item, unit, peak_on, limit_idx, verbose, show_raw;
static float freq, speed, peak_mps;
static char     dbg1[17], dbg2[17];
static uint32_t dbg_until;                 /* HAL tick when the debug text expires (0 = none) */

/* "12.34" from a float, no printf-float needed */
static void fmt2(char *o, int n, float x)
{
    if (x < 0) x = 0;
    uint32_t t = (uint32_t)(x * 100.0f + 0.5f);
    snprintf(o, (size_t)n, "%lu.%02lu", (unsigned long)(t / 100), (unsigned long)(t % 100));
}
static void fmt1(char *o, int n, float x)
{
    if (x < 0) x = 0;
    uint32_t t = (uint32_t)(x * 10.0f + 0.5f);
    snprintf(o, (size_t)n, "%lu.%lu", (unsigned long)(t / 10), (unsigned long)(t % 10));
}

float Display_ConvertSpeed(float speed_mps, DisplayUnit_t u)
{
    return (u < DISPLAY_UNIT_COUNT) ? speed_mps * k_unit_scale[u] : speed_mps;
}
const char *Display_UnitName(DisplayUnit_t u) { return (u < DISPLAY_UNIT_COUNT) ? k_unit_name[u] : "?"; }
DisplayUnit_t Display_GetUnit(void)           { return (DisplayUnit_t)unit; }
void Display_SetUnit(DisplayUnit_t u)         { if (u < DISPLAY_UNIT_COUNT) unit = (uint8_t)u; }

void Display_ResetState(void)
{
    screen = SCR_SOURCE; source = pending_source = DISPLAY_SOURCE_ADC; setup_complete = 0;
    show_raw = 0; item = 0; unit = DISPLAY_UNIT_MPS; peak_on = 0; limit_idx = 0;
    verbose = 0; freq = 0; speed = 0; peak_mps = 0; dbg_until = 0;
}

/* take a new measurement into account (smoothing, peak) */
static void take_reading(float f, float v)
{
    freq = f;

    if (f <= 0.0f) {
        speed = 0;
        return;
    }

    speed = v;  // Use the latest speed directly

    if (speed > peak_mps) {
        peak_mps = speed;
    }
}

static void edit_value(int dir)   /* dir = +1 (next) or -1 (previous) */
{
    switch (item) {
    case IT_UNITS:  unit = (uint8_t)((unit + DISPLAY_UNIT_COUNT + dir) % DISPLAY_UNIT_COUNT); break;
    case IT_PEAK:   peak_on = !peak_on; peak_mps = 0; break;
    case IT_LIMIT:  limit_idx = (uint8_t)((limit_idx + N_LIMITS + dir) % N_LIMITS); break;
    default: break;
    }
}

void Display_HandleKey(DisplayKey_t k)
{
    int dir = (k == DISPLAY_KEY_PREV) ? -1 : 1;
    if (k == DISPLAY_KEY_NONE) return;
    switch (screen) {
    case SCR_SOURCE:
        if (k == DISPLAY_KEY_NEXT || k == DISPLAY_KEY_PREV)
            pending_source = (DisplaySource_t)((pending_source + DISPLAY_SOURCE_COUNT + dir) % DISPLAY_SOURCE_COUNT);
        else if (k == DISPLAY_KEY_SELECT) {
            if (source != pending_source) {
                source = pending_source;
                freq = speed = peak_mps = 0.0f;

            }
            screen = SCR_UNITS;
        } else if (k == DISPLAY_KEY_BACK && setup_complete) screen = SCR_MENU;
        break;
    case SCR_UNITS:
        if (k == DISPLAY_KEY_NEXT || k == DISPLAY_KEY_PREV)
            unit = (uint8_t)((unit + DISPLAY_UNIT_COUNT + dir) % DISPLAY_UNIT_COUNT);
        else if (k == DISPLAY_KEY_SELECT) { setup_complete = 1; screen = SCR_MAIN; }
        else if (k == DISPLAY_KEY_BACK) { pending_source = source; screen = SCR_SOURCE; }
        break;
    case SCR_MAIN:
        if (k == DISPLAY_KEY_SELECT) { screen = SCR_MENU; item = 0; }          /* Right: open menu */
        else if (k == DISPLAY_KEY_NEXT || k == DISPLAY_KEY_PREV)               /* Up/Down: change unit */
            unit = (uint8_t)((unit + DISPLAY_UNIT_COUNT + dir) % DISPLAY_UNIT_COUNT);
        else if (k == DISPLAY_KEY_BACK) peak_mps = 0;                          /* Left: reset peak */
        break;
    case SCR_MENU:
        if (k == DISPLAY_KEY_NEXT || k == DISPLAY_KEY_PREV) item = (uint8_t)((item + IT_COUNT + dir) % IT_COUNT);
        else if (k == DISPLAY_KEY_BACK) screen = SCR_MAIN;
        else if (item == IT_SOURCE) { pending_source = source; screen = SCR_SOURCE; }
        else if (item == IT_EXIT) screen = SCR_MAIN;
        else screen = SCR_EDIT;
        break;
    case SCR_EDIT:
        if (k == DISPLAY_KEY_NEXT || k == DISPLAY_KEY_PREV) edit_value(dir);
        else screen = SCR_MENU;                                                /* select/back = done */
        break;
    }
}

static const char *value_text(char *b, int n)
{
    switch (item) {
    case IT_UNITS:  return k_unit_name[unit];
    case IT_PEAK:   return peak_on ? "On" : "Off";
    case IT_LIMIT:
        if (k_limits[limit_idx] == 0) return "Off";
        snprintf(b, (size_t)n, "%u km/h", k_limits[limit_idx]); return b;
    default: return "?";
    }
}

void Display_RenderLines(char l1[17], char l2[17])
{
    char a[20], v[16], reading[64];
    int n;
    if (screen == SCR_SOURCE) {
        snprintf(l1, 17, "Choose source:");
        snprintf(l2, 17, "< %s >", Display_SourceName(pending_source));
    } else if (screen == SCR_UNITS) {
        snprintf(l1, 17, "Choose units:");
        snprintf(l2, 17, "< %s >", k_unit_name[unit]);
    } else if (screen == SCR_MENU) {
        snprintf(l1, 17, "MENU %u/%u", item + 1u, (unsigned)IT_COUNT);
        snprintf(l2, 17, ">%s", k_item_name[item]);
    } else if (screen == SCR_EDIT) {
        snprintf(l1, 17, "%s:", k_item_name[item]);
        snprintf(l2, 17, "< %s >", value_text(v, sizeof v));
    } else {
        float sc = k_unit_scale[unit];
        const char *label = source == DISPLAY_SOURCE_ADC ? "ADC" : "COMP";
        if (freq <= 0.0f) snprintf(l1, 17, "%s --.-- %s", label, k_unit_name[unit]);
        else { fmt2(a, sizeof a, speed * sc); snprintf(reading, sizeof reading, "%s %s %s", label, a, k_unit_name[unit]); snprintf(l1, 17, "%.16s", reading); }
        uint8_t lim = k_limits[limit_idx];
        uint8_t over = (lim && freq > 0.0f && speed * 3.6f > (float)lim);
#ifdef PROTEUS_F401
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, over ? GPIO_PIN_SET : GPIO_PIN_RESET);  /* LED = over-speed warning */
#endif
        if (over) snprintf(l2, 17, "OVER %u km/h!", lim);
        else if (peak_on) { fmt2(a, sizeof a, peak_mps * sc); snprintf(reading, sizeof reading, "Max %s %s", a, k_unit_name[unit]); snprintf(l2, 17, "%.16s", reading); }
        else if (freq <= 0.0f) snprintf(l2, 17, "No target  %s", k_unit_name[unit]);
        else {
            fmt1(a, sizeof a, freq);
            snprintf(reading, sizeof reading, "f=%sHz", a);
            snprintf(l2, 17, "%.16s", reading);
        }
    }
    for (n = (int)strlen(l1); n < 16; n++) { l1[n] = ' '; }
    l1[16] = 0;
    for (n = (int)strlen(l2); n < 16; n++) { l2[n] = ' '; }
    l2[16] = 0;
}

void Display_FormatLog(char *out, int n, float f, float v)
{
    char a[16], b[16];
    fmt1(a, sizeof a, f); fmt2(b, sizeof b, v);
    snprintf(out, (size_t)n, "[%s] f=%s Hz v=%s m/s\r\n", Display_SourceName(source), a, b);
}

/* ======================================================================= */
/* 4. Public functions                                                     */
/* ======================================================================= */

#ifndef DISPLAY_HOST_TEST
static void redraw(void)
{
    char a[17], b[17];
    if (dbg_until != 0u && (int32_t)(HAL_GetTick() - dbg_until) < 0) {   /* debug text still showing */
        lcd_show_lines(dbg1, dbg2);
        return;
    }
    dbg_until = 0;
    Display_RenderLines(a, b);
    lcd_show_lines(a, b);
}

void Display_Init(void)
{
    lcd_init();
    keypad_init();
    Display_ResetState();
    lcd_show_lines("Doppler radar   ", "speed sensor    ");
    HAL_Delay(1000);
    redraw();
}

/* speed_mps in, shown in whichever unit the user chose in the menu */
void Display_ShowSpeed(float speed_mps, float freq_hz)
{
    if (DISPLAY_TEST_FIXED_SPEED_MPS > 0.0f) {            /* test mode: pretend a fixed speed */
        speed_mps = DISPLAY_TEST_FIXED_SPEED_MPS;
        freq_hz = 1.0f;
    }
    take_reading(freq_hz, speed_mps);
    if (verbose) {
        char line[64];
        Display_FormatLog(line, sizeof line, freq_hz, speed_mps);
        HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)strlen(line), 50);
    }
    redraw();
}

/* other tasks can use this to print debug text (max 16 characters per line) */
void Display_ShowDebug(const char *line1, const char *line2)
{
    snprintf(dbg1, sizeof dbg1, "%-16.16s", line1 ? line1 : "");
    snprintf(dbg2, sizeof dbg2, "%-16.16s", line2 ? line2 : "");
    dbg_until = HAL_GetTick() + DISPLAY_DEBUG_HOLD_MS;
    if (dbg_until == 0u) dbg_until = 1u;
    redraw();
}

/* call every pass of the main loop: reads the buttons and the serial keys */
void Display_Poll(void)
{
    DisplayKey_t key = keypad_poll();

    if (dbg_until != 0u && (int32_t)(HAL_GetTick() - dbg_until) >= 0) redraw();   /* debug text expired */

    if (show_raw) {                                        /* tuning aid: raw ADC number */
        static uint32_t last;
        if ((HAL_GetTick() - last) > 200u) {
            char line[24];
            last = HAL_GetTick();
            snprintf(line, sizeof line, "keypad=%u\r\n", (unsigned)keypad_read_raw());
            HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)strlen(line), 50);
        }
    }

    uint8_t c;                                             /* keys typed in the Serial Monitor */
    if (HAL_UART_Receive(&huart2, &c, 1, 0) == HAL_OK) {
        if (c == 0x1Bu) {                                  /* arrow key: ESC [ A/B/C/D */
            uint8_t seq[2] = {0, 0};
            if (HAL_UART_Receive(&huart2, seq, 2, 20) == HAL_OK && (seq[0] == '[' || seq[0] == 'O')) {
                switch (seq[1]) {
                case 'A': c = 'w'; break;                      /* Up    = previous */
                case 'B': c = 's'; break;                      /* Down  = next     */
                case 'C': c = 'e'; break;                      /* Right = select   */
                case 'D': c = 'q'; break;                      /* Left  = back     */
                default: break;
                }
            }
        }
        switch (c) {
        case 's': key = DISPLAY_KEY_NEXT; break;
        case 'w': key = DISPLAY_KEY_PREV; break;
        case 'e': case '\r': key = DISPLAY_KEY_SELECT; break;
        case 'q': key = DISPLAY_KEY_BACK; break;
        case 'u': if (!Display_IsReady()) break; unit = (uint8_t)((unit + 1) % DISPLAY_UNIT_COUNT); redraw(); break;
        case 'm': if (screen == SCR_MAIN) { screen = SCR_MENU; item = 0; } redraw(); break;
        case 'v': verbose = !verbose; break;
        case 'k': show_raw = !show_raw; break;
        default: break;
        }
    }
    if (key != DISPLAY_KEY_NONE) { Display_HandleKey(key); redraw(); }
}

#endif /* !DISPLAY_HOST_TEST */
