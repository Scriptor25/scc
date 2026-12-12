#include <scc/ir/instruction.hpp>
#include <scc/ir/type.hpp>

#include <scc/assert.hpp>

scc::ir::Instruction::Instruction(const Type *type, Block *block)
    : User(type),
      m_Block(block)
{
}

scc::ir::Instruction::Instruction(const Type *type, Block *block, std::string name)
    : User(type),
      m_Block(block),
      m_Name(std::move(name))
{
}

std::ostream &scc::ir::Instruction::PrintOperand(std::ostream &stream, const bool print_type) const
{
    Assert(!m_Name.empty(), "cannot use nameless value");

    if (print_type)
        m_Type->Print(stream) << ' ';

    return stream << '%' << m_Name;
}

scc::ir::Block *scc::ir::Instruction::GetBlock() const
{
    return m_Block;
}

void scc::ir::Instruction::SetName(std::string name)
{
    m_Name = std::move(name);
}

const std::string &scc::ir::Instruction::GetName() const
{
    return m_Name;
}

bool scc::ir::Instruction::IsTerminator() const
{
    return false;
}

size_t scc::ir::Instruction::GetSuccessorCount() const
{
    return 0;
}

scc::ir::Block *scc::ir::Instruction::GetSuccessor(const std::size_t index) const
{
    ErrorOutOfBounds(index, 0);
}
