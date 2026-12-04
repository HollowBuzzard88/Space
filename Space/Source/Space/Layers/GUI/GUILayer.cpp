#include "SP_pch.h"
#include "Space/Layers/GUI/GUILayer.h"

#include "Space/Core/Application.h"
#include "Space/Core/Core.h"
#include "Space/Core/Time.h"

#include "Space/Rendering/Renderer.h"

namespace Space
{
    struct LogLayout
    {
        float PADDING = 8.0f;

        glm::vec2 mainSize;
        glm::vec2 mainPos;

        glm::vec2 innerSize;
        glm::vec2 innerPos;

        glm::vec2 textBoxSize;
        glm::vec2 textBoxPos;

        float areaLeft;
        float areaWidth;
        float areaTop;
        float areaBottom;

        LogLayout() = default;
    };

    std::string FormatMessage(const Message& message)
    {
        std::chrono::sys_seconds timePoint{std::chrono::seconds{message.Time}};
        auto localTP = std::chrono::zoned_seconds{std::chrono::current_zone(), timePoint};
        std::string time = std::format("{:%H:%M:%S}", localTP);

        return std::format("[{} - {}] {}", time, message.Source == MessageSource::CLIENT ? "CLIENT" : "SERVER", message.Message);
    }
    
    void GUILayer::Layout(const glm::vec2& windowSize)
    {
        LogLayout* l = m_Layout;

        l->mainSize = windowSize * 0.35f;
        l->mainPos = glm::vec2(windowSize.x - l->mainSize.x, 0.0f);

        l->innerSize = l->mainSize - PADDING * 4;
        l->innerPos = l->mainPos + (l->mainSize - l->innerSize) * 0.5f;

        l->textBoxSize = glm::vec2(l->innerSize.x - 2.0f * PADDING, l->mainSize.y * 0.1f);
        l->textBoxPos = l->innerPos + glm::vec2(PADDING);

        l->areaLeft = l->innerPos.x + PADDING;
        l->areaWidth = l->innerSize.x - PADDING;
        l->areaBottom = l->textBoxPos.y + l->textBoxSize.y + PADDING;
        l->areaTop = l->textBoxPos.y + l->innerSize.y - PADDING;

        m_MainPanel->SetPosition(l->mainPos); m_MainPanel->SetSize(l->mainSize);
        m_InnerPanel->SetPosition(l->innerPos); m_InnerPanel->SetSize(l->innerSize);
        m_TextBox->SetPosition(l->textBoxPos); m_TextBox->SetSize(l->textBoxSize);
    }

    GUILayer::GUILayer()
        : Layer("GUI Layer")
    {
    }

    void GUILayer::OnAttach()
    {
        m_Renderer = Application::Get().GetRenderer();
        if (!m_Renderer)
        {
            SP_CORE_ERROR("Renderer was unable to initalize.");
            return;
        }

        m_MainPanel = std::make_unique<Panel>(glm::vec2(0), glm::vec2(1), Color::UI_DARK_MAIN);
        m_InnerPanel = std::make_unique<Panel>(glm::vec2(0), glm::vec2(1), Color::UI_DARK_SECONDARY);
        m_TextBox = std::make_unique<TextBox>(glm::vec2(0), glm::vec2(1), Color::UI_DARK_TERTIARY, Color::UI_DARK_QUATERNARY);

        auto& w = Application::Get().GetWindow();

        m_Layout = new LogLayout();
        Layout(glm::vec2(w.GetWidth(), w.GetHeight()));
    }

    void GUILayer::OnUpdate()
    {
        Widget* widgets[] = { m_MainPanel.get(), m_InnerPanel.get(), m_TextBox.get() };

        for (Widget* widget : widgets)
        {
            widget->EarlyUpdate(this, m_Renderer);

            m_Renderer->Submit(this, widget->GetShader(), widget->GetVertexArray(), widget->GetTransform(), widget->GetColor());

            widget->LateUpdate(this, m_Renderer);
        }

        DrawMessages(Log::GetMessageHistory(), m_Layout);

        glm::vec2 fpsPos = glm::vec2(15.0f, Application::Get().GetWindow().GetHeight() - m_Renderer->GetTextRenderer()->GetLineHeight());
        m_Renderer->SubmitText(this, "FPS: " + std::to_string(Time::GetFPS()), fpsPos, Color::UI_DARK_TEXT_INFO);
    }

    void GUILayer::DrawMessages(const std::deque<Message>& messageHistory, const LogLayout* layout)
    {
        if (layout->areaTop <= layout->areaBottom || layout->areaWidth <= 0.0f)
            return;
        
        auto text = m_Renderer->GetTextRenderer();
        const float lineHeight = text->GetLineHeight();
        const float descent = text->GetDescent();
        const float visibleHeight = layout->areaTop - layout->areaBottom;

        Rect messageArea(layout->innerPos + PADDING, layout->innerSize - PADDING);

        float scrollY = Input::GetMouseScrollY();
        if (scrollY != 0 && messageArea.IsInside(Input::GetMousePos()))
            m_LogYOffset = std::max(0.0f, m_LogYOffset + scrollY * lineHeight);

        // Clip everything to the message area, so messages don't go out of the message area
        glm::ivec4 messageMask = glm::ivec4(layout->areaLeft, layout->areaBottom, layout->areaWidth, layout->areaTop - layout->areaBottom);

        float lineBottom = layout->areaBottom;      // bottom edge of the line currently being placed

        // Newest message at the bottom, older ones stack upwards
        for (int i = messageHistory.size() - 1; i >= 0 && lineBottom < layout->areaTop; i--)
        {
            std::vector<std::string> lines = text->WrapText(FormatMessage(messageHistory[i]), layout->areaWidth);

            Color textColor = Color::UI_DARK_TEXT;
            switch (messageHistory[i].Type)
            {
                case MessageType::INFO:  { textColor = Color::UI_DARK_TEXT_INFO; break; }
                case MessageType::WARN:  { textColor = Color::UI_DARK_TEXT_WARN; break; }
                case MessageType::ERROR: { textColor = Color::UI_DARK_TEXT_ERROR; break; }
            }

            for (int j = (int)lines.size() - 1; j >= 0 && lineBottom < layout->areaTop; j--)
            {
                float y = lineBottom - m_LogYOffset;
                lineBottom += lineHeight;

                if (y >= layout->areaTop) return;                       // above the area: all older lines are too
                if (y + lineHeight <= layout->areaBottom) continue;     // scrolled below the area

                float baseLine = lineBottom - text->GetDescent();
                m_Renderer->SubmitText(this, lines[j], glm::vec2(layout->areaLeft, y - descent), textColor, messageMask);
            }
        }
    }

    void GUILayer::OnEvent(Event& e)
    {
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowResizeEvent>(SP_BIND_EVENT_FN(GUILayer::OnWindowResize));
    }

    bool GUILayer::OnWindowResize(WindowResizeEvent& e)
    {
        Layout(glm::vec2(e.GetWidth(), e.GetHeight()));
        return false;
    }

    void GUILayer::OnDetach()
    {
    }
}
