#include "SP_pch.h"
#include "Space/UI/Widget.h"

// Default to nullptr because neither glad nor AssetManager have been initialized yet
std::shared_ptr<Space::Shader> Space::Widget::s_QuadShader = nullptr;
std::shared_ptr<Space::VertexArray> Space::Widget::s_QuadVA = nullptr;
