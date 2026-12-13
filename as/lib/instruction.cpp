#include <scc/as/instruction.hpp>

#include <scc/platform.hpp>

#include <scc/assert.hpp>

#include <iostream>

scc::as::Instruction::Instruction(
    const Platform &platform,
    const Mnemonic mnemonic,
    std::vector<std::unique_ptr<Operand>> operands)
    : m_Platform(platform),
      m_Mnemonic(mnemonic),
      m_Operands(std::move(operands))
{
}

void scc::as::Instruction::SetMnemonic(const Mnemonic mnemonic)
{
    m_Mnemonic = mnemonic;
}

scc::Mnemonic scc::as::Instruction::GetMnemonic() const
{
    return m_Mnemonic;
}

std::size_t scc::as::Instruction::GetOperandCount() const
{
    return m_Operands.size();
}

scc::as::Operand &scc::as::Instruction::operator[](const std::size_t index)
{
    return *m_Operands[index];
}

const scc::as::Operand &scc::as::Instruction::operator[](const std::size_t index) const
{
    return *m_Operands[index];
}

scc::as::Instruction::iterator<false> scc::as::Instruction::begin()
{
    return
    {
        .index    = std::size_t(),
        .operands = m_Operands,
    };
}

scc::as::Instruction::iterator<false> scc::as::Instruction::end()
{
    return
    {
        .index    = ~std::size_t(),
        .operands = m_Operands,
    };
}

scc::as::Instruction::iterator<true> scc::as::Instruction::begin() const
{
    return
    {
        .index    = std::size_t(),
        .operands = m_Operands,
    };
}

scc::as::Instruction::iterator<true> scc::as::Instruction::end() const
{
    return
    {
        .index    = ~std::size_t(),
        .operands = m_Operands,
    };
}

std::ostream &scc::as::Instruction::Print(std::ostream &stream) const
{
    auto *mnemonic = m_Platform.ISA.FindMnemonic(m_Mnemonic);

    Assert(mnemonic, "mnemonic must not be null");

    if (m_Operands.empty())
        return stream << mnemonic->CanonicalName();

    stream << mnemonic->CanonicalName() << ' ';

    for (auto it = m_Operands.begin(); it != m_Operands.end(); ++it)
    {
        if (it != m_Operands.begin())
            stream << ", ";

        (*it)->Print(stream);
    }

    return stream;
}

void scc::as::Instruction::Encode(
    std::vector<std::uint8_t> &buffer,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    const auto *mnemonic = m_Platform.ISA.FindMnemonic(m_Mnemonic);
    Assert(mnemonic, "mnemonic must not be null");

    for (const auto &form : m_Platform.ISA.Forms)
    {
        if (form.Name != m_Mnemonic)
            continue;

        if (m_Operands.size() != form.Operands.size())
            continue;

        std::size_t i{};
        for (; i < m_Operands.size(); ++i)
            if (!m_Operands[i]->Matches(form.Operands[i]))
                break;

        if (i < m_Operands.size())
            continue;

        std::vector<encode::EncodingInput::Operand> operands(m_Operands.size());
        for (std::size_t j{}; j < m_Operands.size(); ++j)
            operands[j] = m_Operands[j]->Generate(
                this,
                buffer.size(),
                symbol_table,
                fixup_table);

        const encode::EncodingInput input
        {
            .Operands = std::move(operands),
        };

        form.Encoding.Evaluate(input, buffer);
        return;
    }

    Print(std::cerr << "TODO: encode ") << std::endl;
}

void scc::as::Instruction::Encode(
    std::vector<std::uint8_t> &buffer,
    SymbolTable &symbol_table,
    FixupTable &fixup_table,
    const std::size_t offset) const
{
    const auto *mnemonic = m_Platform.ISA.FindMnemonic(m_Mnemonic);
    Assert(mnemonic, "mnemonic must not be null");

    for (const auto &form : m_Platform.ISA.Forms)
    {
        if (form.Name != m_Mnemonic)
            continue;

        if (m_Operands.size() != form.Operands.size())
            continue;

        std::size_t i{};
        for (; i < m_Operands.size(); ++i)
            if (!m_Operands[i]->Matches(form.Operands[i]))
                break;

        if (i < m_Operands.size())
            continue;

        std::vector<encode::EncodingInput::Operand> operands(m_Operands.size());
        for (std::size_t j{}; j < m_Operands.size(); ++j)
            operands[j] = m_Operands[j]->Generate(
                this,
                buffer.size(),
                symbol_table,
                fixup_table);

        const encode::EncodingInput input
        {
            .Operands = std::move(operands),
        };

        form.Encoding.Evaluate(input, buffer, offset);
        return;
    }

    Print(std::cerr << "TODO: encode ") << " at " << offset << std::endl;
}
