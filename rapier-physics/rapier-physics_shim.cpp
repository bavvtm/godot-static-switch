#include <stdint.h>
#include <switch.h>

extern "C" {

__attribute__((weak)) void *dlsym(void *handle, const char *symbol) {
	(void)handle;
	(void)symbol;
	return nullptr;
}

__attribute__((weak)) int pause(void) {
	while (true) {
		svcSleepThread(1000000000ULL);
	}

	return -1;
}

} // extern "C"

namespace {

// horizon os leaves user-mode tpidr_el0 uninitialized (0x0) because libnx/newlib
// uses software -mtp=soft and tpidrro_el0. pre-built aarch64-unknown-linux-gnu
// rust std reads thread-local variables via `mrs x0, tpidr_el0`, so we point it to
// a valid zeroed buffer before any rust code executes.
alignas(64) uint8_t s_main_tls_block[4096] = { 0 };
__attribute__((constructor)) void init_rust_tls_block() {
	asm volatile("msr tpidr_el0, %0" ::"r"(s_main_tls_block));
}

} // namespace
