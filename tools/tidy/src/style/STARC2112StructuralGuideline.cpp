// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/analysis/AnalysisManager.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc2112_structural_guideline {

static bool isFunctionReturnDiagnostic(DiagCode code) {
    auto name = toString(code);
    return name == "IncompleteReturn" || name == "MissingReturn";
}

} // namespace starc2112_structural_guideline

using namespace starc2112_structural_guideline;

class STARC2112StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC2112StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol&, const slang::analysis::AnalysisManager& analysisManager) override {
        auto analysisDiagnostics = const_cast<slang::analysis::AnalysisManager&>(analysisManager)
                                       .getDiagnostics();
        std::unordered_set<const Symbol*> reported;

        for (const auto& diagEntry : analysisDiagnostics) {
            if (!isFunctionReturnDiagnostic(diagEntry.code) || !diagEntry.symbol)
                continue;

            if (diagEntry.symbol->kind != SymbolKind::Subroutine)
                continue;

            auto& subroutine = diagEntry.symbol->as<SubroutineSymbol>();
            if (subroutine.subroutineKind != SubroutineKind::Function || !subroutine.returnValVar ||
                subroutine.name.empty()) {
                continue;
            }

            if (!reported.insert(diagEntry.symbol).second)
                continue;

            diagnostics.add(subroutine, diag::STARC2112StructuralGuideline, subroutine.location);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC2112StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Functions must assign return values on all control paths";
    }
    std::string name() const override { return "STARC2112StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Functions must assign return values on all control paths";
    }
};

REGISTER(STARC2112StructuralGuideline, STARC2112StructuralGuideline, TidyKind::Style)
