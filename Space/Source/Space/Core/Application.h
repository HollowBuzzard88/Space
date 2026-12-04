#pragma once

#include "Space/Core/Window.h"
#include "Space/Core/LayerStack.h"

#include "Space/Layers/GUI/GUILayer.h"
#include "Space/Layers/Voxel/VoxelLayer.h"

#include "Space/Events/Event.h"
#include "Space/Events/ApplicationEvent.h"

namespace Space
{
    class Renderer;

    class Application
    {
    public:
        Application();
        ~Application();

        void Run();

        void OnEvent(Event &e);

        inline static Application& Get() { return *s_Instance; }
        inline Window& GetWindow() { return *m_Window; }
        inline std::shared_ptr<Renderer> GetRenderer() { return m_Renderer; }

        inline void Shutdown() { m_Running = false; }
    private:
        bool OnWindowClose(WindowCloseEvent& e);
        bool OnWindowResize(WindowResizeEvent& e);
    private:
        std::unique_ptr<Window> m_Window = nullptr;
        std::shared_ptr<Renderer> m_Renderer = nullptr;

        bool m_Running = true;

        LayerStack m_LayerStack;
        GUILayer* m_GUILayer;
        VoxelLayer* m_VoxelLayer;
    private:
        static Application* s_Instance;
    };
}
