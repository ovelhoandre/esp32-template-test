#include <stdio.h>

void test_pg_selection(void);
void test_playback_state(void);
void test_audio_asset_policy(void);
void test_diagnostics(void);
void test_safe_boot(void);
void test_app_controller_boot(void);

int main(void)
{
    test_pg_selection();
    test_playback_state();
    test_audio_asset_policy();
    test_diagnostics();
    test_safe_boot();
    test_app_controller_boot();
    puts("dp_unit_tests: PASS");
    return 0;
}
