# ESP32-CLI

A small CLI for running on embedded systems. I built this for several ESP32 projects, and decided to publish it as a separate library.

## Features

- Customizable commands
- Integrated help/documentation system
- Command editing
- Tab completion
- Command history
- Interface independent (eg. Serial/telnet/ssh/websockets - theoretically, anything with a Stream interface)
- Supports multiple dynamic sessions

## Usage

### Basic Example

```C++
#include <Arduino>
#include <ESP32CLI.h>

void cmd_reboot(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    ESP.restart();
}

CLI cli;

void setup() {
    Serial.begin(115200);

    cli.registerHelpCommand();
    cli.registerCommand("reboot", "Reboot the microcontroller", "reboot", CLE_TYPE_COMMAND, cmd_reboot);

    cli.registerSession("default", Serial);
}

void loop() {
    cli.loop();
}

```

Check out test/firmware/main.cpp for more advanced examples.

## License

This project is licensed under the MIT License.
See [LICENSE](LICENSE) for details.