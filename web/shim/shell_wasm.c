/*
 * Shell backend for Emscripten/WASM.
 *
 * Routes shell output to the CFB terminal display and reads input
 * from the browser keyboard ring buffer.
 */
#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/init.h>
#include <string.h>
#include <stdio.h>

/* Import keyboard ring buffer API */
extern int keyboard_getchar(void);
extern bool keyboard_has_input(void);
extern void keyboard_set_notify(void (*fn)(void));

/* Forward declarations for terminal display output */
extern void wasm_terminal_putchar(char c);
extern void wasm_terminal_redraw(void);

struct shell_wasm_data {
	bool initialized;
	shell_transport_handler_t handler;
	void *context;
};

static struct shell_wasm_data wasm_shell_data;

static struct shell_transport shell_transport_wasm = {
	.api = NULL, /* Set below */
	.ctx = &wasm_shell_data,
};

/* Global reference to handler so the keyboard callback can signal it */
static shell_transport_handler_t global_shell_handler;
static void *global_shell_context;

static void keyboard_notify_shell(void)
{
	if (global_shell_handler) {
		global_shell_handler(SHELL_TRANSPORT_EVT_RX_RDY,
				     global_shell_context);
	}
}

static int wasm_shell_init(const struct shell_transport *transport,
			   const void *config,
			   shell_transport_handler_t evt_handler,
			   void *context)
{
	struct shell_wasm_data *data = (struct shell_wasm_data *)transport->ctx;

	data->handler = evt_handler;
	data->context = context;
	data->initialized = true;

	/* Register keyboard notification so keystrokes wake the shell */
	global_shell_handler = evt_handler;
	global_shell_context = context;
	keyboard_set_notify(keyboard_notify_shell);

	return 0;
}

static int wasm_shell_uninit(const struct shell_transport *transport)
{
	struct shell_wasm_data *data = (struct shell_wasm_data *)transport->ctx;

	data->initialized = false;
	return 0;
}

static int wasm_shell_enable(const struct shell_transport *transport,
			     bool blocking_tx)
{
	ARG_UNUSED(blocking_tx);
	return 0;
}

static int wasm_shell_write(const struct shell_transport *transport,
			    const void *buf, size_t length, size_t *cnt)
{
	const char *data = (const char *)buf;

	printf("[shell_write] %zu bytes: '", length);
	for (size_t i = 0; i < length && i < 40; i++) {
		if (data[i] >= 32 && data[i] < 127) {
			putchar(data[i]);
		} else {
			printf("\\x%02x", (unsigned char)data[i]);
		}
	}
	printf("'\n");

	for (size_t i = 0; i < length; i++) {
		wasm_terminal_putchar(data[i]);
	}
	wasm_terminal_redraw();

	*cnt = length;
	return 0;
}

static int wasm_shell_read(const struct shell_transport *transport,
			   void *buf, size_t length, size_t *cnt)
{
	uint8_t *dst = (uint8_t *)buf;
	size_t n = 0;

	while (n < length) {
		int c = keyboard_getchar();
		if (c < 0) {
			break;
		}
		dst[n++] = (uint8_t)c;
	}

	*cnt = n;

	if (n > 0) {
		/* Signal that we have data ready */
		struct shell_wasm_data *data =
			(struct shell_wasm_data *)transport->ctx;
		if (data->handler) {
			data->handler(SHELL_TRANSPORT_EVT_RX_RDY,
				      data->context);
		}
	}

	return 0;
}

static void wasm_shell_update(const struct shell_transport *transport)
{
	/* Check for pending keyboard input and notify the shell */
	if (keyboard_has_input()) {
		struct shell_wasm_data *data =
			(struct shell_wasm_data *)transport->ctx;
		if (data->handler) {
			data->handler(SHELL_TRANSPORT_EVT_RX_RDY,
				      data->context);
		}
	}

	/* Trigger a display refresh */
	wasm_terminal_redraw();
}

const struct shell_transport_api shell_wasm_transport_api = {
	.init = wasm_shell_init,
	.uninit = wasm_shell_uninit,
	.enable = wasm_shell_enable,
	.write = wasm_shell_write,
	.read = wasm_shell_read,
	.update = wasm_shell_update,
};

/* Set the API pointer */
static int shell_wasm_setup(void)
{
	shell_transport_wasm.api = &shell_wasm_transport_api;
	return 0;
}

SHELL_DEFINE(shell_wasm, "wasm:~$ ", &shell_transport_wasm, 256,
	     0, SHELL_FLAG_OLF_CRLF);

static int enable_shell_wasm(void)
{
	shell_wasm_setup();

	static const struct shell_backend_config_flags cfg_flags =
		SHELL_DEFAULT_BACKEND_CONFIG_FLAGS;

	shell_init(&shell_wasm, NULL, cfg_flags, false, 0);

	return 0;
}

/* We call this manually since SYS_INIT is bypassed */
void wasm_shell_backend_init(void)
{
	enable_shell_wasm();
}
