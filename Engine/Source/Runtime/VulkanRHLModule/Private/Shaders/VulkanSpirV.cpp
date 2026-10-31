#include "../../Public/Shaders/VulkanSpirV.h"

VulkanSpirV::VulkanSpirV(std::vector<char>&& code)
: m_code(std::move(code)) {
    m_defaultView = VulkanSpirVView(reinterpret_cast<const uint32_t*>(m_code.data()), 0, m_code.size() * sizeof(char));
}

VulkanSpirVView VulkanSpirV::GetDefaultView() const {
    return m_defaultView;
}

VulkanSpirVView::VulkanSpirVView(const uint32_t *codePtr, uint32_t codeOffset, uint32_t codeSize)
: m_codePtr(codePtr + codeOffset), m_codeSize(codeSize) { }

const uint32_t* VulkanSpirVView::GetCode() const {
    return m_codePtr;
}

uint32_t VulkanSpirVView::GetCodeSize() const {
    return m_codeSize;
}