// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace disallow_case_x {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.condition == CaseStatementCondition::WildcardXOrZ)
            diags.add(diag::DisallowCaseX, stmt.sourceRange.start());
    }
};

} // namespace disallow_case_x

using namespace disallow_case_x;

class DisallowCaseX : public TidyCheck {
public:
    [[maybe_unused]] explicit DisallowCaseX(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DisallowCaseX; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use casex constructs in the design";
    }
    std::string name() const override { return "DisallowCaseX"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use casex constructs in the design";
    }
};

REGISTER(DisallowCaseX, DisallowCaseX, TidyKind::Synthesis)
