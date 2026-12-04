#pragma once

#include "Space/Core/Application.h"
#include "Space/Core/AssetManager.h"
#include "Space/Core/Log.h"

int main(int argc, char const *argv[])
{
    Space::Log::Init();
    Space::AssetManager("C:/dev/Space/Resources/Assets/");
    SP_CORE_INFO("Initialized AssetManager");

    Space::Application* app = new Space::Application();
    SP_CORE_INFO("Initialized Application");
    
    app->Run();

    delete app;

    return 0;
}
