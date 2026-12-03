#pragma once
#include "Space/Core/Layer.h"
#include "Space/Core/Message.h"

#include "Space/UI/Widgets.h"

#include "Space/Events/Event.h"
#include "Space/Events/ApplicationEvent.h"

namespace Space
{
    struct LogLayout;
    class Renderer;

    class GUILayer : public Layer
    {
    public:
        GUILayer();
        ~GUILayer() = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;
        virtual void OnUpdate() override;
        virtual void OnEvent(Event& event) override;
    private:
        bool OnWindowResize(WindowResizeEvent& e);
    private:
        void OnLogMessage(Message& msg);

        void Layout(const glm::vec2& windowSize);
        void DrawMessages(const std::deque<Message>& messageHistory, const LogLayout* layout);
    private:
        std::unique_ptr<Panel> m_MainPanel, m_InnerPanel;
        std::unique_ptr<TextBox> m_TextBox;

        std::shared_ptr<Renderer> m_Renderer;
        LogLayout* m_Layout;

        float m_LogYOffset = 0;
    };
}
