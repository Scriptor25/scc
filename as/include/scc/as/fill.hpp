#pragma once

#include <scc/as/as.hpp>
#include <scc/as/fragment.hpp>

namespace scc::as
{
    class Fill : public Fragment
    {
    public:
        explicit Fill(std::uint64_t count, std::uint8_t size, std::uint64_t value);

        [[nodiscard]] std::uint64_t GetCount() const;
        [[nodiscard]] std::uint8_t GetSize() const;
        [[nodiscard]] std::uint64_t GetValue() const;

        std::ostream &Print(std::ostream &stream) const override;
        void Encode(
            std::vector<std::uint8_t> &buffer,
            SymbolTable &symbol_table,
            FixupTable &fixup_table) const override;
        void Encode(
            std::vector<std::uint8_t> &buffer,
            SymbolTable &symbol_table,
            FixupTable &fixup_table,
            std::size_t offset) const override;

    private:
        std::uint64_t m_Count;
        std::uint8_t m_Size;
        std::uint64_t m_Value;
    };
}
