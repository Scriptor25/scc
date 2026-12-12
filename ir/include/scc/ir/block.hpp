#pragma once

#include <scc/ir/instruction.hpp>
#include <scc/ir/ir.hpp>
#include <scc/ir/value.hpp>

#include <iosfwd>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace scc::ir
{
    class Block : public Value
    {
    public:
        class const_iterator
        {
        public:
            const_iterator(std::vector<std::unique_ptr<Instruction>>::const_iterator base);

            bool operator==(const const_iterator &other) const;
            bool operator!=(const const_iterator &other) const;

            Instruction *operator*() const;
            Instruction *operator->() const;

            const_iterator &operator++();

        private:
            std::vector<std::unique_ptr<Instruction>>::const_iterator base;
        };

        explicit Block(std::string name, Function *function);

        void DropAll();

        void SetName(std::string name);
        [[nodiscard]] const std::string &GetName() const;

        std::ostream &Print(std::ostream &stream) const override;
        std::ostream &PrintOperand(std::ostream &stream, bool print_type) const override;

        std::ostream &PrintAssembly(std::ostream &stream, LoweringContext &context) const override;
        std::ostream &PrintOperandAssembly(std::ostream &stream, LoweringContext &context, bool address) const override;

        [[nodiscard]] Function *GetFunction() const;

        [[nodiscard]] std::size_t GetInstructionCount() const;
        [[nodiscard]] Instruction *GetInstruction(size_t index) const;

        Instruction *Insert(std::unique_ptr<Instruction> instruction);
        Instruction *InsertBefore(std::unique_ptr<Instruction> instruction, Instruction *before);
        Instruction *InsertBegin(std::unique_ptr<Instruction> instruction);

        void SubstituteNamed(Instruction *instruction) const;

        void Erase(const Instruction *instruction);

        Value *CreateEmpty(const Type *type, std::string name) const;

        [[nodiscard]] Value *FindValue(const std::string &name) const;

        [[nodiscard]] Instruction *GetTerminator() const;

        [[nodiscard]] std::unordered_set<Block *> GetPredecessors() const;
        [[nodiscard]] std::unordered_set<Block *> GetSuccessors() const;

        [[nodiscard]] std::string GenerateValueName() const;

        Instruction *GetAfterAllocations() const;

        void FindPromotableAllocInstructions(std::unordered_set<AllocInstruction *> &promotable) const;

        void NormalizeElementPointers();

        [[nodiscard]] const_iterator begin() const;
        [[nodiscard]] const_iterator end() const;

    private:
        std::string m_Name;
        Function *m_Function;

        std::vector<std::unique_ptr<Instruction>> m_Instructions;
    };
}
