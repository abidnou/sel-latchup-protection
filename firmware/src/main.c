/* main.c - SEL protection board firmware (simple super-loop)
 *
 * The fast path is pure hardware: shunt -> INA240 -> comparator -> latch -> AND gate -> P-MOSFET OFF (~1-2 us).
 * The firmware only does the slow, "smart" part, like the on-board computer of a satellite would:
 *   - sets the trip threshold with the DAC,
 *   - time-stamps and counts every latch-up event,
 *   - waits OFF_TIME (the latch-up needs the supply removed to clear), clears the latch and powers the load again,
 *   - gives up after 3 events in 10 s (a permanent short is not a latch-up),
 *   - can inject a simulated latch-up (10 ohm load) from the INJECT button or the "inject" command.
 * Console on the USB-C port (115200 8N1):
 *   status | on | off | thr <mA> | inject <ms> | auto on | auto off | reset | help
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "board.h"

static uint16_t thr_ma = 300;          /* trip threshold */
static uint16_t off_time_ms = 100;     /* time without power before re-enabling */
static bool     auto_restart = true;
static bool     want_on = true;
static uint32_t events, recent[3];
static bool     locked_out;

int _write(int fd, const char *buf, int len)
{
    (void)fd;
    char c[2] = { 0, 0 };
    for (int i = 0; i < len; i++) { c[0] = buf[i]; uart_puts(c); }
    return len;
}

static uint16_t current_ma(void) { return (uint16_t)((uint32_t)adc_read_mv(5) * 1000U / MV_PER_A); }
static uint16_t vout_mv(void)    { return (uint16_t)(adc_read_mv(10) * 2U); }

static void set_threshold(uint16_t ma)
{
    thr_ma = ma;
    dac_set_mv((uint16_t)((uint32_t)ma * MV_PER_A / 1000U));
}

/* clear the latch: output gate is disabled first, so the AND gate can never pass a glitch */
static void clear_latch(void)
{
    pin_set(PIN_OUT_EN, false);
    pin_set(PIN_CLR_N, false);
    for (volatile int i = 0; i < 20; i++) { }
    pin_set(PIN_CLR_N, true);
    g_trip_flag = false;
}

static void output(bool on)
{
    if (on) { clear_latch(); pin_set(PIN_OUT_EN, true); }
    else    { pin_set(PIN_OUT_EN, false); }
    pin_set(PIN_LED_ON, on && !pin_get(PIN_TRIP));
}

static void status(void)
{
    printf("output %s | I=%umA V=%umV | threshold %umA | events %lu | auto-restart %s%s\r\n",
           pin_get(PIN_OUT_EN) && !pin_get(PIN_TRIP) ? "ON" : "OFF", current_ma(), vout_mv(), thr_ma,
           (unsigned long)events, auto_restart ? "on" : "off", locked_out ? " | LOCKED OUT (3 events in 10 s)" : "");
}

static void inject(uint16_t ms)
{
    printf("injecting a simulated latch-up (10 ohm load, %u ms)\r\n", ms);
    pin_set(PIN_INJ, true);
    uint32_t t0 = millis();
    while (millis() - t0 < ms && !g_trip_flag) { }
    pin_set(PIN_INJ, false);
}

static void handle_event(void)
{
    uint32_t t = g_trip_time_ms;
    events++;
    pin_set(PIN_LED_TRIP, true); pin_set(PIN_LED_ON, false);
    pin_set(PIN_OUT_EN, false);
    printf("SEL #%lu at t=%lu ms: over-current > %u mA, output cut by hardware\r\n",
           (unsigned long)events, (unsigned long)t, thr_ma);

    recent[0] = recent[1]; recent[1] = recent[2]; recent[2] = t;     /* last 3 events */
    if (events >= 3 && recent[2] - recent[0] < 10000U) {
        locked_out = true;
        printf("3 events in 10 s: persistent fault, output stays OFF (type 'reset')\r\n");
        g_trip_flag = false;
        return;
    }
    if (auto_restart && want_on) {
        delay_ms(off_time_ms);                                      /* remove power long enough to clear the latch-up */
        output(true);
        delay_ms(2);
        printf("power-cycled after %u ms: output %s, I=%umA\r\n", off_time_ms,
               pin_get(PIN_TRIP) ? "tripped again" : "ON", current_ma());
    }
    g_trip_flag = false;
    pin_set(PIN_LED_TRIP, false);
}

static void command(char *s)
{
    if (!strcmp(s, "status"))         status();
    else if (!strcmp(s, "on"))        { want_on = true; locked_out = false; output(true); status(); }
    else if (!strcmp(s, "off"))       { want_on = false; output(false); status(); }
    else if (!strncmp(s, "thr ", 4))  { int v = atoi(s + 4); if (v >= 20 && v <= 1200) set_threshold((uint16_t)v); status(); }
    else if (!strncmp(s, "inject", 6)){ int v = atoi(s + 6); inject((uint16_t)(v > 0 && v <= 200 ? v : 50)); }
    else if (!strcmp(s, "auto on"))   { auto_restart = true; status(); }
    else if (!strcmp(s, "auto off"))  { auto_restart = false; status(); }
    else if (!strcmp(s, "reset"))     { events = 0; locked_out = false; memset(recent, 0, sizeof recent); if (want_on) output(true); status(); }
    else printf("commands: status | on | off | thr <20..1200 mA> | inject <ms> | auto on | auto off | reset\r\n");
}

int main(void)
{
    bsp_init();
    set_threshold(thr_ma);
    delay_ms(5);                       /* DAC and comparator settle before the output is allowed ON */
    printf("\r\nSEL protection board v1.0 - type 'help'\r\n");
    output(true);
    status();

    char line[24]; unsigned n = 0;
    bool btn_prev = true;
    uint32_t next_log = 0;
    for (;;) {
        if (g_trip_flag && !locked_out) handle_event();

        bool btn = pin_get(PIN_BTN);
        if (!btn && btn_prev) inject(50);                         /* falling edge = button pressed */
        btn_prev = btn;

        int c = uart_getc();
        if (c == '\r' || c == '\n') { if (n) { line[n] = 0; command(line); n = 0; } }
        else if (c > 0 && n < sizeof line - 1) line[n++] = (char)c;

        if ((int32_t)(millis() - next_log) >= 0) {                /* slow heartbeat on the LED */
            next_log = millis() + 1000U;
            if (!pin_get(PIN_OUT_EN)) pin_set(PIN_LED_ON, false);
        }
    }
}
