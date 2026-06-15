# Unit Tests

These tests target the host-testable rules behind Spec 001: PG mapping, debounce,
playback state transitions, diagnostic mapping and audio asset policy.

Run them from the repository root:

```bash
cmake -S tests/unit -B tests/unit/build
cmake --build tests/unit/build
./tests/unit/build/dp_unit_tests
```
