// The engine keeps its statistics, 12 bytes, in a std::atomic. The processor has no single
// step for that size, so the compiler asks for these two functions of libatomic, which Kanso
// does not have. Only the engine calls them, a few times for each block of sound.

#include <atomic>
#include <cstddef>
#include <cstring>

static std::atomic_flag sBusy = ATOMIC_FLAG_INIT;

static void
Copy(void* to, const void* from, size_t size)
{
	while (sBusy.test_and_set(std::memory_order_acquire)) {
	}
	std::memcpy(to, from, size);
	sBusy.clear(std::memory_order_release);
}

extern "C" {

void AtomicLoad(size_t size, const void* from, void* to, int) __asm__("__atomic_load");
void AtomicStore(size_t size, void* to, const void* from, int) __asm__("__atomic_store");

void
AtomicLoad(size_t size, const void* from, void* to, int)
{
	Copy(to, from, size);
}

void
AtomicStore(size_t size, void* to, const void* from, int)
{
	Copy(to, from, size);
}

}
