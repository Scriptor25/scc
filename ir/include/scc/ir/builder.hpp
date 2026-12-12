#pragma once

#include <scc/ir/block.hpp>
#include <scc/ir/instruction.hpp>
#include <scc/ir/ir.hpp>
#include <scc/ir/value.hpp>

#include <scc/assert.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace scc::ir
{
    class Builder
    {
    public:
        explicit Builder(Context &context);

        [[nodiscard]] Context &GetContext() const;

        [[nodiscard]] Variable *CreateString(
            Module &module,
            std::string_view value,
            std::string name = {}) const;

        [[nodiscard]] Block *CreateBlock(
            Function *function,
            const std::string &name) const;
        [[nodiscard]] Block *GetOrCreateBlock(
            Function *function,
            std::string name) const;

        void SetInsertBlock(Block *block);
        void SetInsertPoint(Instruction *instruction);
        void SetInsertPointAfterAllocations(Function *function);
        void ClearInsertBlock();

        [[nodiscard]] Block *GetInsertBlock() const;
        [[nodiscard]] Instruction *GetInsertPoint() const;
        [[nodiscard]] Function *GetInsertFunction() const;
        [[nodiscard]] const Type *GetInsertFunctionResult() const;

        Value *CreateEmpty(const Type *type, std::string name = {}) const;

        NotNullInstruction *CreateNotNull(Value *value, std::string name = {});

        PointerDifferenceInstruction *CreatePointerDifference(
            const Type *type,
            const Type *element_type,
            Value *left,
            Value *right,
            std::string name = {});

        IOperatorInstruction *CreateIOperator(
            IOperator operator_,
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});

        IOperatorInstruction *CreateIOperatorADD(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorSUB(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorMUL(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorSDIV(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorUDIV(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorSREM(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorUREM(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorAND(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorOR(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        IOperatorInstruction *CreateIOperatorXOR(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});

        FOperatorInstruction *CreateFOperator(
            FOperator operator_,
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});

        FOperatorInstruction *CreateFOperatorADD(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        FOperatorInstruction *CreateFOperatorSUB(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        FOperatorInstruction *CreateFOperatorMUL(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        FOperatorInstruction *CreateFOperatorDIV(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});
        FOperatorInstruction *CreateFOperatorREM(
            const Type *type,
            std::vector<Value *> operands,
            std::string name = {});

        ICompareInstruction *CreateICompare(
            ICompare comparator,
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});

        ICompareInstruction *CreateICompareSLT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareULT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareSGT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareUGT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareSLE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareULE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareSGE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareUGE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareEQU(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        ICompareInstruction *CreateICompareNEQ(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});

        FCompareInstruction *CreateFCompare(
            FCompare comparator,
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});

        FCompareInstruction *CreateFCompareOLT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareULT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareOGT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareUGT(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareOLE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareULE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareOGE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareUGE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareOEQ(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareUEQ(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareONE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});
        FCompareInstruction *CreateFCompareUNE(
            const Type *type,
            Value *lhs,
            Value *rhs,
            std::string name = {});

        DirectBranchInstruction *CreateBranch(Block *destination);
        BranchInstruction *CreateBranch(
            Value *condition,
            Block *then,
            Block *else_);

        ReturnInstruction *CreateReturn();
        ReturnInstruction *CreateReturn(Value *value);

        PhiInstruction *CreatePhi(
            const Type *type,
            std::vector<std::pair<Block *, Value *>> nodes,
            std::string name = {});

        AllocInstruction *CreateAlloc(
            const Type *element_type,
            uint64_t count = 1,
            std::string name = {});
        LoadInstruction *CreateLoad(
            const Type *type,
            Value *pointer,
            bool is_volatile,
            std::string name = {});
        StoreInstruction *CreateStore(
            Value *pointer,
            Value *element,
            bool is_volatile);

        ElementPointerInstruction *CreateElementPointer(
            const Type *element_type,
            Value *pointer,
            std::vector<Value *> indices,
            std::string name = {});

        ElementPointerInstruction *CreateConstantElementPointer(
            const Type *element_type,
            Value *pointer,
            const std::vector<int64_t> &indices,
            std::string name = {});

        CallInstruction *CreateCall(
            const FunctionType *function_type,
            Value *callee,
            std::vector<Value *> arguments,
            std::string name = {});

        CastInstruction *CreateCast(
            const Type *type,
            Value *value,
            std::string name = {});

        template<std::derived_from<Instruction> T, typename... Args>
        [[nodiscard]] T *Create(Args &&... args) const
        {
            Assert(m_InsertBlock, "insert block must not be null");

            auto instruction = std::make_unique < T > (std::forward<Args>(args)...);
            auto *ptr = instruction.get();

            if (m_InsertPoint)
                (void) m_InsertBlock->InsertBefore(std::move(instruction), m_InsertPoint);
            else
                (void) m_InsertBlock->Insert(std::move(instruction));

            return ptr;
        }

    private:
        Context &m_Context;
        Block *m_InsertBlock;
        Instruction *m_InsertPoint;
    };
}
