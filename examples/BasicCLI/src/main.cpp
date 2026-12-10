#include <Arduino.h>
#include "ESP32CLI.h"

CLI cli;

void cmd_dump_output(const CLISession& session, const CLI::CommandContext& ctx, const String& args);

std::vector<CLI::CommandListEntry> cliCommands = {
    { "dump", "Commands for outputting info to the console", "dump <subcommand>", CLE_TYPE_COMMAND, nullptr },
    { "dump/cmd", "Display info about the command invocation", "dump cmd", CLE_TYPE_COMMAND, cmd_dump_output },
};

void setup() {
    Serial.begin(115200);

    cli.registerHelpCommand();
    cli.registerCommands(cliCommands);

    cli.registerSession("default", Serial);
}

void loop() {
    cli.loop();
}

void cmd_dump_output(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("Command Debugger");
    session.println();
    session.println("Tokens:");
    for(int i = 0; i < ctx.tokens.size(); i++) {
        const CLI::CommandToken& token = ctx.tokens[i];
        session.print("  - [");
        session.print(i);
        session.print("]: token=");
        session.print(token.token);
        session.print("; type=");
        session.print(token.type);
        session.print("; value=");
        session.print(token.value);
        session.println();
    }
    session.println();
    session.println("Parameters:");
    for(int i = 0; i < ctx.params.size(); i++) {
        const String& param = ctx.params[i];
        session.print("  - [");
        session.print(i);
        session.print("]: ");
        session.print(param);
        session.println();
    }
    session.println();
    session.print("Remaining args: ");
    session.println(args);
    session.println();
}