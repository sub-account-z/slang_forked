// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace mem_conflict {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    const Expression& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isMemorySymbol(const ValueSymbol& symbol) {
    return symbol.getType().getCanonicalType().isUnpackedArray();
}

struct BlockWriteCollector : ASTVisitor<BlockWriteCollector, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> writtenMemories;

    void handle(const AssignmentExpression& expr) {
        auto* symbol = getBaseValueSymbol(expr.left());
        if (symbol && isMemorySymbol(*symbol))
            writtenMemories.emplace(symbol);

        visitDefault(expr);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        BlockWriteCollector collector;
        symbol.getBody().visit(collector);

        for (auto* memory : collector.writtenMemories) {
            auto [it, inserted] = firstWriters.emplace(memory, &symbol);
            if (!inserted && reported.insert(memory).second)
                diags.add(diag::MemConflict, symbol.location);
        }
    }

    std::unordered_map<const ValueSymbol*, const ProceduralBlockSymbol*> firstWriters;
    std::unordered_set<const ValueSymbol*> reported;
};

} // namespace mem_conflict

using namespace mem_conflict;

class MemConflict : public TidyCheck {
public:
    [[maybe_unused]] explicit MemConflict(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::MemConflict; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Possible memory conflict (overwrite) detected";
    }
    std::string name() const override { return "MemConflict"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Possible memory conflict (overwrite) detected";
    }
};

REGISTER(MemConflict, MemConflict, TidyKind::Synthesis)
