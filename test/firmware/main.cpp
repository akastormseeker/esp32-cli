#include <Arduino.h>
#include "ESP32CLI.h"

CLI cli;

void cmd_status(const CLISession& session, const CLI::CommandContext& ctx, const String& args);
void cmd_reboot(const CLISession& session, const CLI::CommandContext& ctx, const String& args);

void cmd_root_info(const CLISession& session, const CLI::CommandContext& ctx, const String& args);
void cmd_root_channels(const CLISession& session, const CLI::CommandContext& ctx, const String& args);

void cmd_channel_list(const CLISession& session, const CLI::CommandContext& ctx, const String& args);
void cmd_channel_num_show(const CLISession& session, const CLI::CommandContext& ctx, const String& args);
void cmd_channel_num_set_brightness(const CLISession& session, const CLI::CommandContext& ctx, const String& args);
void cmd_channel_num_fadeto(const CLISession& session, const CLI::CommandContext& ctx, const String& args);

void cmd_dump_output(const CLISession& session, const CLI::CommandContext& ctx, const String& args);

std::vector<CLI::CommandListEntry> cliCommands = {
    { "status", "Display info about the device", "status", CLE_TYPE_COMMAND, cmd_status },
    { "reboot", "Reboot the ESP32 device", "reboot", CLE_TYPE_COMMAND, cmd_reboot },
    
    { "root", "Root command of a command tree. This does nothing on its own.", "root <subcommand>", CLE_TYPE_COMMAND, nullptr },
    { "root/info", "Info sub-command of root", "root info", CLE_TYPE_COMMAND, cmd_root_info },
    { "root/channels", "List channels in root", "root channels", CLE_TYPE_COMMAND, cmd_root_channels },
    
    { "channel", "Perform operations on channels", "channel <list|channel_num>", CLE_TYPE_COMMAND, cmd_channel_list },
    { "channel/list", "list channels", "channel list", CLE_TYPE_COMMAND, cmd_channel_list },
    { "channel/ch_num", "Perform operations on a channel", "channel <channel_num> <cmd>", CLE_TYPE_PARAMETER, nullptr },
    { "channel/ch_num/show", "Show settings on channel", "channel <channel_num> show", CLE_TYPE_COMMAND, cmd_channel_num_show },
    { "channel/ch_num/set", "Set a channel value", "channel <channel_num> set <property> <value>", CLE_TYPE_COMMAND, nullptr },
    { "channel/ch_num/set/brightness", "Set channel brightness", "channel <channel_num> set brightness <value>", CLE_TYPE_COMMAND, cmd_channel_num_set_brightness },
    { "channel/ch_num/set/color", "Set channel color", "channel <channel_num> set color <value>", CLE_TYPE_COMMAND, cmd_dump_output },
    { "channel/ch_num/fadeto", "Initiate a channel fade animation", "channel <channel_num> fadeto <value> <timeMs>", CLE_TYPE_COMMAND, cmd_channel_num_fadeto },
    //*/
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

void cmd_status(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("The status command worked wonderfully.");
    session.print("The remaining arg(s) were: ");
    session.println(args);
}

void cmd_reboot(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("Rebooting the device. Please wait...");
    delay(1000);

    ESP.restart();
}

void cmd_root_info(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("The 'root info' command was executed successfully.");
    session.print("The remaining arg(s) were: ");
    session.println(args);
}

void cmd_root_channels(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("root has the following channels:");
    for(int i = 1; i <= 4; i++) {
        session.print("  - Channel ");
        session.print(i);
        session.println(": It's a channel. It does stuff.");
    }
    session.println();
    session.print("Remaining arg(s): ");
    session.println(args);
}

void cmd_channel_list(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    session.println("Available channels:");
    for(int i = 1; i <= 4; i++) {
        session.print("  - Channel ");
        session.print(i);
        session.println(": It's a channel. It does stuff.");
    }
    session.println();
    session.print("The remaining arg(s) were: ");
    session.println(args);
}

void cmd_channel_num_show(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    const String& chanNum = ctx.params[0];
    session.print("Selected channel: ");
    session.println(chanNum);
    session.println("Channel might be on. Or of. I'm not really sure right now.");
    session.print("The remaining arg(s) were: ");
    session.println(args);
}

void cmd_channel_num_set_brightness(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    const String& chanNum = ctx.params[0];
    session.print("Setting brightness for channel ");
    session.print(chanNum);
    session.print(" to ");
    session.println(args);
}

void cmd_channel_num_fadeto(const CLISession& session, const CLI::CommandContext& ctx, const String& args) {
    const String& chanNum = ctx.params[0];
    session.print("Starting fade for channel ");
    session.print(chanNum);
    session.print(": ");
    session.println(args);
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