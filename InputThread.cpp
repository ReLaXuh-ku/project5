#include "InputThread.h"

#include "LogErrorReporter.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
    class ConsoleModeRestorer
    {
    private:
        HANDLE handle;
        DWORD original_mode;
        bool active;

    public:
        ConsoleModeRestorer(HANDLE handle, DWORD original_mode, bool active)
            : handle(handle), original_mode(original_mode), active(active)
        {
        }

        ~ConsoleModeRestorer()
        {
            if (active)
            {
                SetConsoleMode(handle, original_mode);
            }
        }
    };
}

InputThread::InputThread(
    ThreadSafeQueue<std::string>& input_queue,
    std::mutex& output_mutex,
    std::vector<std::string> initial_lines
)
    : input_queue(input_queue),
    output_mutex(output_mutex),
    initial_lines(std::move(initial_lines)),
    stop_event(CreateEventW(nullptr, TRUE, FALSE, nullptr)),
    worker()
{
    if (stop_event == nullptr)
    {
        throw std::runtime_error("Could not create input stop event");
    }
}

InputThread::~InputThread()
{
    stop();
    if (stop_event != nullptr)
    {
        CloseHandle(stop_event);
    }
}

void InputThread::start()
{
    if (!worker.joinable())
    {
        worker = std::thread(&InputThread::run, this);
    }
}

void InputThread::stop()
{
    if (stop_event != nullptr)
    {
        SetEvent(stop_event);
    }
    if (worker.joinable())
    {
        CancelSynchronousIo(worker.native_handle());
        worker.join();
    }
    input_queue.close();
}

void InputThread::join()
{
    if (worker.joinable())
    {
        worker.join();
    }
}

void InputThread::run()
{
    try
    {
    for (std::string& line : initial_lines)
    {
        if (!input_queue.push(std::move(line)))
        {
            input_queue.close();
            return;
        }
    }

    HANDLE input_handle = GetStdHandle(STD_INPUT_HANDLE);
    DWORD original_mode = 0;
    const bool is_console = input_handle != INVALID_HANDLE_VALUE &&
        input_handle != nullptr && GetConsoleMode(input_handle, &original_mode);
    ConsoleModeRestorer mode_restorer(input_handle, original_mode, is_console);

    if (is_console)
    {
        const DWORD input_mode = original_mode &
            ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT);
        if (!SetConsoleMode(input_handle, input_mode))
        {
            report_log_error("InputThread", "could not configure console input");
            input_queue.close();
            return;
        }
    }

    std::string input_line;
    {
        std::lock_guard<std::mutex> lock(output_mutex);
        std::cout << "> " << std::flush;
    }

    bool finished = false;
    if (is_console)
    {
        HANDLE handles[] = { stop_event, input_handle };
        while (!finished)
        {
            const DWORD wait_result = WaitForMultipleObjects(
                2, handles, FALSE, INFINITE);
            if (wait_result == WAIT_OBJECT_0)
            {
                break;
            }
            if (wait_result != WAIT_OBJECT_0 + 1)
            {
                report_log_error("InputThread", "console input wait failed");
                break;
            }

            INPUT_RECORD record{};
            DWORD records_read = 0;
            if (!ReadConsoleInputW(input_handle, &record, 1, &records_read))
            {
                report_log_error("InputThread", "could not read console input");
                break;
            }
            if (records_read == 0 || record.EventType != KEY_EVENT ||
                !record.Event.KeyEvent.bKeyDown)
            {
                continue;
            }

            const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
            const wchar_t character = key.uChar.UnicodeChar;
            if (key.wVirtualKeyCode == VK_ESCAPE || character == 3 || character == 26)
            {
                if (!input_line.empty() && character == 26)
                {
                    input_queue.push(std::move(input_line));
                }
                finished = true;
                continue;
            }
            if (key.wVirtualKeyCode == VK_RETURN)
            {
                {
                    std::lock_guard<std::mutex> lock(output_mutex);
                    std::cout << "\r\n";
                }
                input_queue.push(std::move(input_line));
                input_line.clear();
                {
                    std::lock_guard<std::mutex> lock(output_mutex);
                    std::cout << "> " << std::flush;
                }
            }
            else if (key.wVirtualKeyCode == VK_BACK)
            {
                if (!input_line.empty())
                {
                    input_line.pop_back();
                    std::lock_guard<std::mutex> lock(output_mutex);
                    std::cout << "\b \b" << std::flush;
                }
            }
            else if (character >= 32 && character <= 126)
            {
                input_line.push_back(static_cast<char>(character));
                std::lock_guard<std::mutex> lock(output_mutex);
                std::cout << static_cast<char>(character) << std::flush;
            }
        }
    }
    else
    {
        // Redirected input (including an already-closed stdin) keeps normal EOF behavior.
        while (WaitForSingleObject(stop_event, 0) != WAIT_OBJECT_0)
        {
            std::string line;
            if (!std::getline(std::cin, line))
            {
                break;
            }
            if (!input_queue.push(std::move(line)))
            {
                break;
            }
        }
    }

    }
    catch (const std::exception& error)
    {
        report_log_error("InputThread", error.what());
    }
    catch (...)
    {
        report_log_error("InputThread", "unexpected input exception");
    }
    input_queue.close();
}
