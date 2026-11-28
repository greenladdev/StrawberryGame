#include <unity.h>
#include <string.h>
#include "game/version.h"

void setUp() {}
void tearDown() {}

void test_title() {
    TEST_ASSERT_EQUAL_STRING("Mia's Strawberry Adventure", mia::gameTitle());
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_title);
    return UNITY_END();
}
