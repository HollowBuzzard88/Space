#pragma once

#include "Space/Core/Layer.h"

namespace Space
{
    class LayerStack
    {
    public:
        LayerStack() = default;
        ~LayerStack();

        void PushLayer(Layer* layer);
        void PushOverlay(Layer* overlay);
        void PopLayer(Layer* layer);
        void PopOverlay(Layer* overlay);

        std::vector<Layer*>::iterator begin() { return m_Layers.begin(); }
        std::vector<Layer*>::iterator end() { return m_Layers.end(); }

        int operator[](const Layer* layer)
        {
            auto it = std::find(m_Layers.begin(), m_Layers.end(), layer);
            return (it != m_Layers.end()) ? static_cast<int>(std::distance(m_Layers.begin(), it)) : -1;
        }
        Layer* operator[](int index) { return m_Layers[index]; }
    private:
        std::vector<Layer*> m_Layers;
        unsigned int m_LayerInsertIndex = 0;
    };
}
