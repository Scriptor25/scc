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

size_t scc::as::Instruction::GetOperandCount() const
{
    return m_Operands.size();
}

scc::as::Operand &scc::as::Instruction::operator[](const size_t index)
{
    return *m_Operands[index];
}

const scc::as::Operand &scc::as::Instruction::operator[](const size_t index) const
{
    return *m_Operands[index];
}

scc::as::Instruction::iterator<false> scc::as::Instruction::begin()
{
    return { size_t(), m_Operands };
}

scc::as::Instruction::iterator<false> scc::as::Instruction::end()
{
    return { ~size_t(), m_Operands };
}

scc::as::Instruction::iterator<true> scc::as::Instruction::begin() const
{
    return { size_t(), m_Operands };
}

scc::as::Instruction::iterator<true> scc::as::Instruction::end() const
{
    return { ~size_t(), m_Operands };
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
    std::vector<uint8_t> &buffer,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    auto *mnemonic = m_Platform.ISA.FindMnemonic(m_Mnemonic);

    Assert(mnemonic, "mnemonic must not be null");

    for (auto i = mnemonic->FormBegin; i < mnemonic->FormEnd; ++i)
    {
        auto &form = m_Platform.ISA.Forms[i];

        (void)form.Encoding;
        (void)form.EncodingIndex;
        (void)form.Name;
        (void)form.Operands;
        (void)form.RequiredFeatures;
    }

    Print(std::cerr << "TODO: ") << std::endl;
}
