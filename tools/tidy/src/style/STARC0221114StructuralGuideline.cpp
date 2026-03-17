// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <ranges>

#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc0221114_structural_guideline {

static constexpr size_t kMaxStateCount = 40;

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto& type = symbol.getType().getCanonicalType();
        if (!EnumType::isKind(type.kind))
            return;

        auto& enumType = type.as<EnumType>();
        if (std::ranges::distance(enumType.values()) >
            static_cast<std::ranges::range_difference_t<decltype(enumType.values())>>(kMaxStateCount)) {
            diags.add(diag::STARC0221114StructuralGuideline, symbol.location);
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0221114_structural_guideline

using namespace starc0221114_structural_guideline;

class STARC0221114StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0221114StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0221114StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Finite state machines should not declare more than 40 enumerated states";
    }
    std::string name() const override { return "STARC0221114StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects enum-encoded FSM state variables with more than 40 states";
    }
};

REGISTER(STARC0221114StructuralGuideline, STARC0221114StructuralGuideline, TidyKind::Style)
