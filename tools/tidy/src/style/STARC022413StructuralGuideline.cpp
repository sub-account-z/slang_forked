// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"

using namespace slang;
using namespace slang::ast;

namespace starc022413_structural_guideline {

static std::optional<SourceLocation> findElseIfInLatch(const Statement& statement) {
    switch (statement.kind) {
        case StatementKind::Block:
            return findElseIfInLatch(statement.as<BlockStatement>().body);
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list) {
                if (auto location = findElseIfInLatch(*child))
                    return location;
            }
            return std::nullopt;
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            if (conditional.ifFalse && conditional.ifFalse->kind == StatementKind::Conditional)
                return conditional.sourceRange.start();

            if (auto location = findElseIfInLatch(conditional.ifTrue))
                return location;
            if (conditional.ifFalse)
                return findElseIfInLatch(*conditional.ifFalse);
            return std::nullopt;
        }
        default:
            return std::nullopt;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysLatch) {
            return;
        }

        if (auto location = findElseIfInLatch(symbol.getBody()))
            diags.add(diag::STARC022413StructuralGuideline, *location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022413_structural_guideline

using namespace starc022413_structural_guideline;

class STARC022413StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022413StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022413StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Avoid nested else-if structures in always_latch logic";
    }
    std::string name() const override { return "STARC022413StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects nested else-if chains in latch descriptions";
    }
};

REGISTER(STARC022413StructuralGuideline, STARC022413StructuralGuideline, TidyKind::Style)
