#include <assert.h>
#include <stdint.h>
#include <stdio.h>

void native_reset(void);
const char *native_record(const char *, uintptr_t, uintptr_t);
void native_forget(void *);
int native_bind(void *, uintptr_t, uintptr_t);
int native_active(void *);
double native_turn_rate(void *);
unsigned native_errors(void);

int main(void) {
    int first, second, third;
    const char *plain = "\r\nevent_end:";
    const char *left = " move=turn turn_rate=-2\n";
    const char *right = " turn_rate=3 move=turn\n";
    const char *bad = " move=turn turn_rate=bad\n";
    uintptr_t begin = 0x1000;
    native_reset();
    assert(native_record(plain, begin, begin) == plain);
    assert(*native_record(left, begin, begin + 0xd4) == '\n');
    assert(*native_record(right, begin, begin + 0x1a8) == '\n');
    assert(native_record(bad, begin, begin + 0x27c) == bad);
    assert(native_errors() == 1);
    assert(native_bind(&first, begin + 0xd4, begin) == 0);
    assert(native_bind(&second, begin + 0x1a8, begin) == 0);
    assert(native_bind(&third, begin, begin) == 0);
    assert(native_active(&first) && native_turn_rate(&first) == -2);
    assert(native_active(&second) && native_turn_rate(&second) == 3);
    assert(!native_active(&third));
    native_forget(&first);
    assert(!native_active(&first));
    assert(native_bind(&second, begin + 1, begin) == -1);
    assert(!native_active(&second));
    native_reset();
    assert(!native_active(&first) && native_errors() == 0);
    puts("Native payload integration tests passed.");
    return 0;
}
