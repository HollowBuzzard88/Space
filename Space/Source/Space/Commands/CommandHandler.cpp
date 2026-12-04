#include "SP_pch.h"
#include "Space/Commands/CommandHandler.h"

#include "Space/Commands/CommandRegistry.h"

#include "Space/Core/Application.h"

#include <Windows.h>
#include <tlhelp32.h>

namespace Space
{
    void CommandHandler::Init()
    {
        CommandRegistry::Register(CommandID::Kill, [](const std::string* args)
        {
            if (args != nullptr)
            {
                if (!args->empty())
                {
                    SP_CORE_ERROR("Command: 'Kill' doesn't take any arguments!");
                    return;
                }
            }

            SP_CORE_TRACE("Shutting down Process...");

            Application::Get().Shutdown();
        });

        CommandRegistry::Register(CommandID::Vsync, [](const std::string* args)
        {
            if (args != nullptr)
            {
                if (args->empty())
                {
                    SP_CORE_ERROR("Command: 'Vsync' needs one argument: '[true|false] enabled'");
                    return;
                }
                else
                {
                    std::string arguments = *args;
                    arguments.erase(
                        std::remove_if(arguments.begin(), arguments.end(), [](unsigned char c) { return std::isspace(c); }),
                        arguments.end()
                    );


                    bool enabled;
                    if (arguments == "0" || arguments == "false")
                        enabled = false;
                    else if (arguments == "1" || arguments == "true")
                        enabled = true;
                    else
                    {
                        SP_CORE_ERROR("Command: 'Vsync' needs one argument: '[true|false] enabled'");
                        return;
                    }

                    const char* msg = enabled ? "Enabled" : "Disabled";
                    SP_CORE_TRACE("{0} Vsync", msg);

                    Application::Get().GetWindow().SetVSync(enabled);
                    return;
                }
            }

            SP_CORE_ERROR("Command: 'Vsync' needs one argument: '[true|false] enabled'");
        });
    }

    void CommandHandler::Execute(const std::string typedText)
    {
        std::istringstream stream(typedText.substr(0));
        std::string name;
        stream >> name; // the first word is used as the name

        std::vector<std::string> args;

        for (std::string arg; stream >> arg;) args.push_back(arg.c_str());

        CommandRegistry::Execute(name, args.data());
    }
}
