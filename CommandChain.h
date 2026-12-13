#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

class Command;
class Game;

class CommandHandler
{
public:
    using CommandFactory = std::function<std::unique_ptr<Command>(
        Game&,
        const std::vector<std::string>&
    )>;

private:
    std::string command_name;
    CommandFactory command_factory;
    std::unique_ptr<CommandHandler> next;

public:
    CommandHandler(std::string command_name, CommandFactory command_factory);

    void append(std::unique_ptr<CommandHandler> handler);

    std::unique_ptr<Command> handle(
        Game& game,
        const std::vector<std::string>& arguments
    ) const;
};

class CommandChain
{
private:
    std::unique_ptr<CommandHandler> first;

public:
    CommandChain();

    std::unique_ptr<Command> create_command(
        Game& game,
        const std::vector<std::string>& arguments
    ) const;
};
