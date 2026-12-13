#include "CommandThread.h"

#include "GameFacade.h"
#include "LogErrorReporter.h"

#include <exception>
#include <utility>

CommandThread::CommandThread(
    ThreadSafeQueue<std::string>& input_queue,
    ThreadSafeQueue<CommandRequest>& command_queue,
    GameFacade& facade,
    std::function<void()> notify_game_thread
)
    : input_queue(input_queue),
    command_queue(command_queue),
    facade(facade),
    notify_game_thread(std::move(notify_game_thread)),
    worker()
{
}

CommandThread::~CommandThread()
{
    stop();
}

void CommandThread::start()
{
    if (!worker.joinable())
    {
        worker = std::thread(&CommandThread::run, this);
    }
}

void CommandThread::join()
{
    if (worker.joinable())
    {
        worker.join();
    }
}

void CommandThread::stop()
{
    input_queue.close();
    join();
}

void CommandThread::run()
{
    try
    {
    std::string line;
    while (input_queue.wait_pop(line))
    {
        if (line.empty())
        {
            continue;
        }

        CommandRequest request;
        try
        {
            request = facade.prepare_command(line);
        }
        catch (const std::exception& error)
        {
            request.input_line = line;
            request.error_message = std::string("Could not parse command: ") + error.what();
        }
        catch (...)
        {
            request.input_line = line;
            request.error_message = "Could not parse command: unknown error.";
        }

        if (request.type == CommandRequestType::ignored)
        {
            continue;
        }

        const bool is_quit = request.type == CommandRequestType::quit;
        if (!command_queue.push(std::move(request)))
        {
            break;
        }
        if (notify_game_thread)
        {
            notify_game_thread();
        }
        if (is_quit)
        {
            input_queue.close();
            break;
        }
    }

    }
    catch (const std::exception& error)
    {
        report_log_error("CommandThread", error.what());
    }
    catch (...)
    {
        report_log_error("CommandThread", "unexpected command parser exception");
    }
    command_queue.close();
    if (notify_game_thread)
    {
        notify_game_thread();
    }
}
