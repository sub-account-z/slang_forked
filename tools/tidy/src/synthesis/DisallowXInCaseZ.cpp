// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace disallow_x_in_case_z {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const CaseStatement& cs) {
        if (cs.condition == CaseStatementCondition::WildcardJustZ)
            diags.add(diag::DisallowXInCaseZ, cs.sourceRange.start());
    }
};

} // namespace disallow_x_in_case_z

using namespace disallow_x_in_case_z;

class DisallowXInCaseZ : public TidyCheck {
public:
    [[maybe_unused]] explicit DisallowXInCaseZ(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DisallowXInCaseZ; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use \"x\" in casez statements";
    }
    std::string name() const override { return "DisallowXInCaseZ"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use \"x\" in casez statements";
    }
};

REGISTER(DisallowXInCaseZ, DisallowXInCaseZ, TidyKind::Synthesis)
