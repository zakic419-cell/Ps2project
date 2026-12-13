#include <stdio.h>
#include <string.h>
#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <debug.h>

#define COLS 10
#define ROWS 4
#define MAXLEN 30
#define CSR (*(volatile u64 *)0x12001000)

static const char *keys[ROWS] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.,?!"};
static char padBuf[256] __attribute__((aligned(64)));
static char text[MAXLEN + 1], sent[MAXLEN + 1];
static int len, cx, cy;

static void vsync(void) { CSR = 8; while (!(CSR & 8)); }

static void draw(void)
{
    int x, y;
    scr_setXY(0, 2);
    scr_printf("   MY PS2 APP\n\n");
    scr_printf("   Text: %-31s\n\n", text);   /* padding erases old letters */
    for (y = 0; y < ROWS; y++) {
        scr_printf("   ");
        for (x = 0; x < COLS; x++) {
            if (x == cx && y == cy) scr_printf("[%c]", keys[y][x]);
            else                    scr_printf(" %c ", keys[y][x]);
        }
        scr_printf("\n\n");
    }
    scr_printf("   D-pad: move    X: type    Square: delete\n");
    scr_printf("   Triangle: space    Select: clear    Start: OK\n\n");
    scr_printf("   You sent: %-31s\n", sent);
}

static void add(char c)
{
    if (len < MAXLEN) { text[len++] = c; text[len] = 0; }
}

int main(void)
{
    struct padButtonStatus st;
    u32 old = 0, now, hit;
    int state;

    SifInitRpc(0);
    init_scr();

    if (SifLoadModule("rom0:SIO2MAN", 0, NULL) < 0 ||
        SifLoadModule("rom0:PADMAN", 0, NULL) < 0) {
        scr_printf("Cannot load controller driver\n");
        SleepThread();
    }
    padInit(0);
    if (!padPortOpen(0, 0, padBuf)) {
        scr_printf("Cannot open controller port 1\n");
        SleepThread();
    }
    draw();

    for (;;) {
        vsync();
        state = padGetState(0, 0);
        if (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1) continue;
        if (!padRead(0, 0, &st)) continue;

        now = 0xffff ^ st.btns;
        hit = now & ~old;          /* only buttons just pressed */
        old = now;
        if (!hit) continue;

        if (hit & PAD_LEFT)  cx = (cx + COLS - 1) % COLS;
        if (hit & PAD_RIGHT) cx = (cx + 1) % COLS;
        if (hit & PAD_UP)    cy = (cy + ROWS - 1) % ROWS;
        if (hit & PAD_DOWN)  cy = (cy + 1) % ROWS;
        if (hit & PAD_CROSS)    add(keys[cy][cx]);
        if (hit & PAD_TRIANGLE) add(' ');
        if ((hit & PAD_SQUARE) && len) text[--len] = 0;
        if (hit & PAD_SELECT) { len = 0; text[0] = 0; }
        if (hit & PAD_START)  strcpy(sent, text);
        draw();
    }
}
