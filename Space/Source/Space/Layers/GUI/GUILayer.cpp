#include "SP_pch.h"
#include "Space/Layers/GUI/GUILayer.h"

#include "Space/Core/Application.h"
#include "Space/Core/Core.h"

#include "Space/Rendering/Renderer.h"

#include <glad/glad.h>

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
        Log::Init();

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

        DrawMessages(Log::GetMessageHistory(), m_Layout);

        for (Widget* widget : widgets)
        {
            widget->EarlyUpdate(this, m_Renderer);

            m_Renderer->Submit(this, widget->GetShader(), widget->GetVertexArray(), widget->GetTransform(), widget->GetColor());

            widget->LateUpdate(this, m_Renderer);
        }
    }

    void GUILayer::DrawMessages(const std::deque<Message>& messageHistory, const LogLayout* layout)
    {
        if (layout->areaTop <= layout->areaBottom || layout->areaWidth <= 0.0f)
            return;

        // Clip everything to the message area, so partially visible lines don't leak out
        glEnable(GL_SCISSOR_TEST);
        glScissor((GLint)layout->areaLeft, (GLint)layout->areaBottom, (GLint)layout->areaWidth, (GLint)(layout->areaTop - layout->areaBottom));

        const float lineHeight = m_Renderer->GetTextRenderer()->GetLineHeight();
        float lineBottom = layout->areaBottom;      // bottom edge of the line currently being placed

        Rect messageArea(layout->innerPos + PADDING, layout->innerSize - PADDING);

        // Newest message at the bottom, older ones stack upwards
        for (int i = messageHistory.size() - 1; i >= 0 && lineBottom < layout->areaTop; i--)
        {
            std::vector<std::string> lines = m_Renderer->GetTextRenderer()->WrapText(FormatMessage(messageHistory[i]), layout->areaWidth);

            for (int j = (int)lines.size() - 1; j >= 0 && lineBottom < layout->areaTop; j--)
            {
                Color textColor = Color::UI_DARK_TEXT;
                switch (messageHistory[i].Type)
                {
                    case MessageType::INFO:  { textColor = Color::UI_DARK_TEXT_INFO; break; }
                    case MessageType::WARN:  { textColor = Color::UI_DARK_TEXT_WARN; break; }
                    case MessageType::ERROR: { textColor = Color::UI_DARK_TEXT_ERROR; break; }
                }

                float scrollY = Input::GetMouseScrollY();

                if (messageArea.IsInside(Input::GetMousePos()) && scrollY != 0)
                {
                    float add = scrollY > 0 ? 1 : -1;
                    m_LogYOffset += add;
                }

                float baseLine = lineBottom - m_Renderer->GetTextRenderer()->GetDescent();
                m_Renderer->SubmitText(this, lines[j], glm::vec2(layout->areaLeft, baseLine - m_LogYOffset), textColor);

                lineBottom += lineHeight;
            }
        }

        glDisable(GL_SCISSOR_TEST);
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
