/*
 * Emscripten entropy driver.
 * Uses getentropy() which emscripten provides.
 */
#include <zephyr/kernel.h>
#include <zephyr/drivers/entropy.h>
#include <zephyr/init.h>
#include <unistd.h>

static int entropy_emscripten_get(const struct device *dev,
                                  uint8_t *buffer, uint16_t length)
{
    (void)dev;
#ifdef __EMSCRIPTEN__
    return getentropy(buffer, length) == 0 ? 0 : -EIO;
#else
    /* Fallback: not great but works for simulation */
    for (int i = 0; i < length; i++) {
        buffer[i] = (uint8_t)(i * 7 + 13);
    }
    return 0;
#endif
}

static const struct entropy_driver_api entropy_emscripten_api = {
    .get_entropy = entropy_emscripten_get,
};

/* This will be registered via constructor, not linker section */
