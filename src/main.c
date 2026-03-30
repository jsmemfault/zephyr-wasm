/*
 * Copyright (c) 2024 wefault
 * SPDX-License-Identifier: Apache-2.0
 *
 * CFB-based terminal for native_sim / WASM
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/display/cfb.h>
#include <stdio.h>
#include <string.h>

#define TERM_MAX_COLS 80
#define TERM_MAX_ROWS 25

struct terminal {
	const struct device *display;
	uint16_t disp_width;
	uint16_t disp_height;
	uint8_t font_width;
	uint8_t font_height;
	uint16_t cols;
	uint16_t rows;
	uint16_t cursor_col;
	uint16_t cursor_row;
	char screen[TERM_MAX_ROWS][TERM_MAX_COLS];
};

static struct terminal term;

static int terminal_init(struct terminal *t)
{
	t->display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

#ifdef __EMSCRIPTEN__
	/* In WASM, linker-section-based device init is bypassed.
	 * Manually initialize the display device. */
	if (!device_is_ready(t->display)) {
		int init_rc = device_init(t->display);
		if (init_rc && init_rc != -EALREADY) {
			printf("Display device init failed: %d\n", init_rc);
			return init_rc;
		}
	}

	/* Initialize the timer if not already done */
	extern void emscripten_timer_init(void);
	emscripten_timer_init();
#endif

	if (!device_is_ready(t->display)) {
		printf("Display device not ready\n");
		return -ENODEV;
	}

	int fmt_rc = display_set_pixel_format(t->display, PIXEL_FORMAT_MONO10);
	printf("set_pixel_format(MONO10) = %d\n", fmt_rc);
	if (fmt_rc != 0) {
		fmt_rc = display_set_pixel_format(t->display, PIXEL_FORMAT_MONO01);
		printf("set_pixel_format(MONO01) = %d\n", fmt_rc);
		if (fmt_rc != 0) {
			printf("Failed to set pixel format\n");
			return -EIO;
		}
	}

	int cfb_rc = cfb_framebuffer_init(t->display);
	printf("cfb_framebuffer_init = %d\n", cfb_rc);
	if (cfb_rc) {
		printf("CFB framebuffer init failed\n");
		return cfb_rc;
	}

	cfb_framebuffer_clear(t->display, true);
	display_blanking_off(t->display);

	t->disp_width = cfb_get_display_parameter(t->display, CFB_DISPLAY_WIDTH);
	t->disp_height = cfb_get_display_parameter(t->display, CFB_DISPLAY_HEIGHT);

	/* Select the smallest available font for maximum terminal space */
	int best_font = -1;
	uint8_t best_w = 255, best_h = 255;

	for (int idx = 0; idx < 42; idx++) {
		uint8_t fw, fh;

		if (cfb_get_font_size(t->display, idx, &fw, &fh)) {
			break;
		}
		printf("Font %d: %dx%d\n", idx, fw, fh);
		if (fw <= best_w && fh <= best_h) {
			best_w = fw;
			best_h = fh;
			best_font = idx;
		}
	}

	if (best_font < 0) {
		printf("No fonts available\n");
		return -ENOENT;
	}

	cfb_framebuffer_set_font(t->display, best_font);
	t->font_width = best_w;
	t->font_height = best_h;

	t->cols = t->disp_width / t->font_width;
	t->rows = t->disp_height / t->font_height;
	if (t->cols > TERM_MAX_COLS) {
		t->cols = TERM_MAX_COLS;
	}
	if (t->rows > TERM_MAX_ROWS) {
		t->rows = TERM_MAX_ROWS;
	}

	t->cursor_col = 0;
	t->cursor_row = 0;
	memset(t->screen, ' ', sizeof(t->screen));

	printf("Terminal: %dx%d chars on %dx%d display (font %dx%d)\n",
	       t->cols, t->rows, t->disp_width, t->disp_height,
	       t->font_width, t->font_height);

	return 0;
}

static void terminal_scroll(struct terminal *t)
{
	/* Scroll all rows up by one */
	for (int r = 0; r < t->rows - 1; r++) {
		memcpy(t->screen[r], t->screen[r + 1], t->cols);
	}
	memset(t->screen[t->rows - 1], ' ', t->cols);
}

/* Non-static so shell_wasm.c can trigger redraws */
void terminal_redraw(struct terminal *t)
{
	char line_buf[TERM_MAX_COLS + 1];

	cfb_framebuffer_clear(t->display, false);

	for (int r = 0; r < t->rows; r++) {
		memcpy(line_buf, t->screen[r], t->cols);
		line_buf[t->cols] = '\0';
		cfb_print(t->display, line_buf, 0, r * t->font_height);
	}

	cfb_framebuffer_finalize(t->display);
}

/* ANSI escape code state machine */
static int esc_state; /* 0=normal, 1=got ESC, 2=got ESC[ */
static int esc_param; /* Numeric parameter for ESC[ sequences */

/* Non-static so shell_wasm.c can write characters */
void terminal_putchar(struct terminal *t, char c)
{
	/* Parse ANSI escape sequences */
	if (esc_state == 1) {
		if (c == '[') {
			esc_state = 2;
			esc_param = 0;
		} else {
			esc_state = 0;
		}
		return;
	}
	if (esc_state == 2) {
		/* Accumulate numeric parameter */
		if (c >= '0' && c <= '9') {
			esc_param = esc_param * 10 + (c - '0');
			return;
		}
		/* Handle final byte — interpret cursor movement */
		esc_state = 0;
		int n = esc_param > 0 ? esc_param : 1;
		switch (c) {
		case 'D': /* Cursor left */
			for (int i = 0; i < n && t->cursor_col > 0; i++)
				t->cursor_col--;
			return;
		case 'C': /* Cursor right */
			for (int i = 0; i < n && t->cursor_col < t->cols - 1; i++)
				t->cursor_col++;
			return;
		case 'K': /* Erase to end of line */
			for (int i = t->cursor_col; i < t->cols; i++)
				t->screen[t->cursor_row][i] = ' ';
			return;
		case 'J': /* Erase display (2J = clear all) */
			if (esc_param == 2) {
				memset(t->screen, ' ', sizeof(t->screen));
				t->cursor_col = 0;
				t->cursor_row = 0;
			}
			return;
		default:
			return; /* Ignore other sequences */
		}
	}
	if (c == '\033') {
		esc_state = 1;
		return;
	}

	if (c == '\n') {
		t->cursor_col = 0;
		t->cursor_row++;
	} else if (c == '\r') {
		t->cursor_col = 0;
	} else if (c == '\b') {
		if (t->cursor_col > 0) {
			t->cursor_col--;
			t->screen[t->cursor_row][t->cursor_col] = ' ';
		}
	} else {
		if (t->cursor_col >= t->cols) {
			t->cursor_col = 0;
			t->cursor_row++;
		}
		if (t->cursor_row >= t->rows) {
			terminal_scroll(t);
			t->cursor_row = t->rows - 1;
		}
		t->screen[t->cursor_row][t->cursor_col] = c;
		t->cursor_col++;
	}

	if (t->cursor_row >= t->rows) {
		terminal_scroll(t);
		t->cursor_row = t->rows - 1;
	}
}

static void terminal_puts(struct terminal *t, const char *str)
{
	while (*str) {
		terminal_putchar(t, *str++);
	}
}

int main(void)
{
	int ret;

	printf("wefault Zephyr WASM Terminal\n");

	ret = terminal_init(&term);
	if (ret) {
		printf("Terminal init failed: %d\n", ret);
		return 0;
	}

	cfb_framebuffer_invert(term.display);

	/* Display welcome message */
	terminal_puts(&term, "wefault Zephyr Terminal\n");
	terminal_puts(&term, "======================\n");
	terminal_puts(&term, "\n");
	terminal_puts(&term, "Running on native_sim\n");
	terminal_puts(&term, "Compiled for WASM via Emscripten\n");
	terminal_puts(&term, "\n");

	/* Show some system info */
	char buf[64];

	snprintf(buf, sizeof(buf), "Build: %s %s\n", __DATE__, __TIME__);
	terminal_puts(&term, buf);
	snprintf(buf, sizeof(buf), "Display: %dx%d\n", term.disp_width, term.disp_height);
	terminal_puts(&term, buf);
	snprintf(buf, sizeof(buf), "Font: %dx%d\n", term.font_width, term.font_height);
	terminal_puts(&term, buf);
	snprintf(buf, sizeof(buf), "Terminal: %dx%d\n", term.cols, term.rows);
	terminal_puts(&term, buf);
	terminal_puts(&term, "\n");
	terminal_puts(&term, "Ready.\n");

	terminal_redraw(&term);

#ifdef __EMSCRIPTEN__
	/* Initialize the Zephyr shell backend for WASM */
	extern void wasm_shell_backend_init(void);
	wasm_shell_backend_init();
	printf("Shell backend initialized\n");

	/* Initialize Memfault (bypassed SYS_INIT) */
	extern int memfault_platform_boot(void);
	int mflt_rc = memfault_platform_boot();
	printf("Memfault boot: %d\n", mflt_rc);
#endif

	/* The shell runs on its own thread — just keep the main thread alive */
	while (1) {
		k_sleep(K_FOREVER);
	}

	return 0;
}

/*
 * Global wrappers for the shell backend to write to our terminal.
 * These bridge the shell_wasm.c transport to our terminal state.
 */
void wasm_terminal_putchar(char c)
{
	terminal_putchar(&term, c);
}

void wasm_terminal_redraw(void)
{
	terminal_redraw(&term);
}
