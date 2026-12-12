#pragma once

#include <scc/as/as.hpp>
#include <scc/as/fragment.hpp>

#include <span>

namespace scc::as
{
    class Data : public Fragment
    {
    public:
        explicit Data(std::vector<std::uint8_t> data);
        explicit Data(std::span<const std::uint8_t> data);

        [[nodiscard]] std::span<const std::uint8_t> GetData() const;
        [[nodiscard]] std::size_t GetDataSize() const;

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
        std::vector<std::uint8_t> m_Data;
    };
}
