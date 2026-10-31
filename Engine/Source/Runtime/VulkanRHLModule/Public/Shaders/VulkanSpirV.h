#pragma once

#include <vector>
#include <cstdint>

class VulkanSpirVView {
public:
    VulkanSpirVView() = default;
    VulkanSpirVView(const uint32_t* codePtr, uint32_t codeOffset, uint32_t codeSize);
    [[nodiscard]] const uint32_t* GetCode() const;
    [[nodiscard]] uint32_t GetCodeSize() const;
private:
    const uint32_t* m_codePtr = nullptr;
    uint32_t m_codeSize{};
};

class VulkanSpirV {
public:
    VulkanSpirV() = default;
    explicit VulkanSpirV(std::vector<char>&& code);
    [[nodiscard]] VulkanSpirVView GetDefaultView() const;
private:
    std::vector<char> m_code;
    VulkanSpirVView m_defaultView{};
};