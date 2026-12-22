#pragma once
#include <stdint.h>

/* Every borrow of nn_media_app.h, with released data on pages that cannot be read any more. */
void test_media_lifetime(void);
/* Lets the simulated time pass. */
void test_advance(uint32_t ms);
