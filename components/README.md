# Components

Project components should live here when firmware work starts.

Suggested boundaries from the project policy:

- `app` or `domain`: device behavior and state decisions
- `protocol`: payloads, topics, schemas, and versioning
- `connectivity`: Wi-Fi, BLE/Blufi, MQTT/TLS, and reconnect lifecycle
- `storage`: NVS schemas, migrations, and configuration persistence
- `drivers`: hardware access and peripheral drivers
- `audio`: ESP-ADF pipeline, streams, codec, and board audio integration
- `platform`: ESP-IDF/ESP-ADF board-specific setup
